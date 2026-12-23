#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <cstring>
#include <limits>
#include <chrono>
#include <stdexcept>

namespace dyst
{
Processor::Processor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::mono(), true)
                                     .withOutput("Output", juce::AudioChannelSet::mono(), true)),
      parameters(*this, nullptr, "DYSTORATOR_STATE", createParameterLayout())
{
    auto get = [this](const char* id) { auto* v=parameters.getRawParameterValue(id); jassert(v); return v; };
    p.inGain=get(ids::inGain); p.gateOn=get(ids::inGateOn); p.gateThresh=get(ids::inGateThresh); p.gateRelease=get(ids::inGateRelease);
    p.boostOn=get(ids::boostOn); p.boostDrive=get(ids::boostDrive); p.boostTone=get(ids::boostTone); p.boostLevel=get(ids::boostLevel);
    p.boostAttack=get(ids::boostAttack); p.boostModel=get(ids::boostModel);
    p.channel=get(ids::channel); p.bright=get(ids::ampBright); p.crunch=get(ids::ampCrunch); p.noise=get(ids::ampNoise); p.tubes=get(ids::tubeSet);
    p.gain=get(ids::ampGain); p.bass=get(ids::bass); p.mid=get(ids::mid); p.treble=get(ids::treble);
    p.presence=get(ids::presence); p.resonance=get(ids::resonance); p.master=get(ids::master); p.volume=get(ids::ampVolume);
    p.cabOn=get(ids::cabOn); p.outGain=get(ids::outGain);
}
Processor::~Processor() { releaseResources(); }
bool Processor::isBusesLayoutSupported(const BusesLayout& l) const
{
    const auto in=l.getMainInputChannelSet(), out=l.getMainOutputChannelSet();
    return (in==juce::AudioChannelSet::mono() && (out==juce::AudioChannelSet::mono() || out==juce::AudioChannelSet::stereo()))
        || (in==juce::AudioChannelSet::stereo() && out==juce::AudioChannelSet::stereo());
}

void Processor::Channel::prepare(double rate,int block,vamp::AmpQuality quality,int latency,bool ecoMode)
{
    amp.prepare(rate,block,quality,ecoMode);
    compensation.assign(static_cast<size_t>(std::max(0,latency-amp.getLatencySamples())),0.f);
    delayIndex=0;
    idle.prepare(rate); haveSettings=false;
    gate.prepare(rate);
    const juce::dsp::ProcessSpec spec{rate,static_cast<juce::uint32>(block),1};
    input.prepare(spec); output.prepare(spec);
    input.setRampDurationSeconds(.05); output.setRampDurationSeconds(.05);
}
void Processor::Channel::compensate(float* x,int n) noexcept
{
    if(compensation.empty()) return;
    for(int i=0;i<n;++i)
    {
        const float v=x[i]; x[i]=compensation[delayIndex]; compensation[delayIndex]=v;
        if(++delayIndex==compensation.size()) delayIndex=0;
    }
}
void Processor::Channel::pre(float* x,int n,float db,bool on,float threshold,float release)
{
    for(int i=0;i<n;++i)
    {
        // Preserve the last valid sample for broken upstream streams.
        // Bound exceptional host values before conversion to physical volts.
        if(std::isfinite(x[i])) lastInput=std::clamp(x[i],-1000.f,1000.f);
        x[i]=lastInput;
    }
    input.setGainDecibels(db);
    float* ptr[]={x};
    juce::dsp::AudioBlock<float> b(ptr,1,static_cast<size_t>(n));
    input.process(juce::dsp::ProcessContextReplacing<float>(b));
    if(on && !gateWasOn) gate.reset();
    gateWasOn=on;
    if(on) gate.process(x,n,threshold,release);
}
void Processor::Channel::post(float* x,int n,float db)
{
    output.setGainDecibels(db);
    float* ptr[]={x};
    juce::dsp::AudioBlock<float> b(ptr,1,static_cast<size_t>(n));
    output.process(juce::dsp::ProcessContextReplacing<float>(b));
    for(int i=0;i<n;++i) if(!std::isfinite(x[i])) x[i]=0.f;
}

// Compare every tone-affecting field; never compare padded struct bytes.
static bool sameSettings(const vamp::AmpSim::Settings& a,const vamp::AmpSim::Settings& b) noexcept
{
    return a.channel==b.channel && a.bright==b.bright && a.crunch==b.crunch
        && a.noise==b.noise && a.tubeSet==b.tubeSet && a.gain==b.gain
        && a.bass==b.bass && a.mid==b.mid && a.treble==b.treble
        && a.presence==b.presence && a.resonance==b.resonance && a.master==b.master
        && a.volumeDb==b.volumeDb && a.boostOn==b.boostOn
        && a.boostDrive==b.boostDrive && a.boostBright==b.boostBright
        && a.boostLevel==b.boostLevel && a.boostAttack==b.boostAttack
        && a.boostModel==b.boostModel;
}
void Processor::Channel::processAmp(float* x,int n,const vamp::AmpSim::Settings& s)
{
    const bool changed=!haveSettings || !sameSettings(previous,s);
    previous=s; haveSettings=true;
    bool zero=true;
    for(int i=0;i<n;++i) if(x[i]!=0.f){zero=false;break;}
    if(idle.shouldSkip(zero,s.noise,changed,n))
    {
        // The entire nonlinear circuit remains in its settled state.
        // Cabinet/IR, input gate and gain ramps continue normally.
        std::fill(x,x+n,0.f);
        return;
    }
    amp.process(x,n,s);
    if(zero && !s.noise)
    {
        float peak=0.f;
        for(int i=0;i<n;++i)
        {
            if(!std::isfinite(x[i])) { peak=std::numeric_limits<float>::infinity(); break; }
            peak=std::max(peak,std::abs(x[i]));
        }
        idle.observe(peak,n);
    }
}

Processor::Cabinet::Cabinet(const IR& ir,double fs,int block,int ch)
{
    for(int c=0;c<ch;++c)
    {
        vamp::setupFallbackCab(builtIn[c],fs);
        if(!ir.samples.empty())
        {
            auto cv=std::make_unique<juce::dsp::Convolution>();
            juce::AudioBuffer<float> buf(1,static_cast<int>(ir.samples.size()));
            buf.copyFrom(0,0,ir.samples.data(),static_cast<int>(ir.samples.size()));
            // The IR is loaded before prepare, so the first process call uses it.
            cv->loadImpulseResponse(std::move(buf),ir.rate,juce::dsp::Convolution::Stereo::no,
                juce::dsp::Convolution::Trim::yes,juce::dsp::Convolution::Normalise::no);
            cv->prepare({fs,static_cast<juce::uint32>(block),1});
            convolution[c]=std::move(cv);
        }
    }
}
void Processor::Cabinet::process(int ch,float* x,int n)
{
    if(convolution[ch])
    {
        float* ptr[]={x};
        juce::dsp::AudioBlock<float> b(ptr,1,static_cast<size_t>(n));
        convolution[ch]->process(juce::dsp::ProcessContextReplacing<float>(b));
    }
    else
        for(int i=0;i<n;++i)
        {
            float v=x[i]; for(auto& f:builtIn[ch]) v=f.process(v); x[i]=v;
        }
}

void Processor::retire(Cabinet* c) noexcept
{
    if(!c) return;
    auto* head=retired.load(std::memory_order_relaxed);
    do { c->next=head; } while(!retired.compare_exchange_weak(head,c,std::memory_order_release,std::memory_order_relaxed));
}
void Processor::collectRetired() noexcept
{
    auto* c=retired.exchange(nullptr,std::memory_order_acquire);
    while(c) { auto* next=c->next; delete c; c=next; }
}
void Processor::cleanupCabinets() noexcept
{
    delete pending.exchange(nullptr);
    delete active; active=nullptr;
    delete outgoing; outgoing=nullptr;
    collectRetired();
}
void Processor::publishIR(IR ir)
{
    const std::lock_guard<std::mutex> guard(control);
    std::unique_ptr<Cabinet> replacement;
    if(blockLimit>0) replacement=std::make_unique<Cabinet>(ir,rate,blockLimit,inputChannels);
    tailSeconds.store(ir.samples.empty()?3.0:std::max(3.0,static_cast<double>(ir.samples.size())/ir.rate+3.0));
    desiredIR=std::move(ir);
    const auto revision=irRevision.fetch_add(1)+1;
    if(replacement)
    {
        replacement->revision=revision;
        delete pending.exchange(replacement.release(),std::memory_order_acq_rel);
    }
    wakeConfigurationWorker();
    collectRetired();
}
void Processor::beginCabinetChange() noexcept
{
    if(outgoing) return;
    if(auto* next=pending.exchange(nullptr,std::memory_order_acq_rel))
    {
        if(active && next->revision<=active->revision) { retire(next); return; }
        outgoing=active; active=next; fadePos=0;
    }
}

void Processor::wakeConfigurationWorker() noexcept
{
    switchError.store(false);
    requestEpoch.fetch_add(1);
    workerWake.notify_one();
}
void Processor::requestOversampling(int cap) noexcept
{
    if((cap==2||cap==4||cap==8) && qualityCap.exchange(cap)!=cap) wakeConfigurationWorker();
}
void Processor::requestStereo(bool b) noexcept
{
    if(stereo.exchange(b)!=b) wakeConfigurationWorker();
}
void Processor::requestEco(bool b) noexcept
{
    if(eco.exchange(b)!=b) wakeConfigurationWorker();
}
std::unique_ptr<Processor::Configuration> Processor::makeConfiguration(
    double fs,int block,int inputs,int latency,bool wantStereo,bool wantEco,int cap,const IR& ir,uint64_t epoch,uint64_t rev)
{
    auto cfg=std::make_unique<Configuration>();
    cfg->cap=cap; cfg->wantStereo=wantStereo;cfg->wantEco=wantEco;cfg->count=wantStereo&&inputs==2?2:1;
    cfg->epoch=epoch;cfg->irRev=rev;
    for(int i=0;i<cfg->count;++i)
    {
        cfg->channels[i]=std::make_unique<Channel>();
        cfg->channels[i]->prepare(fs,block,static_cast<vamp::AmpQuality>(cap),latency,wantEco);
    }
    cfg->factor=cfg->channels[0]->amp.getOversamplingFactor();
    cfg->preparedCabinet=std::make_unique<Cabinet>(ir,fs,block,inputs);
    cfg->preparedCabinet->revision=rev;
    return cfg;
}
std::unique_ptr<Processor::Configuration> Processor::buildDesiredConfiguration()
{
    double fs;int block,inputs,latency,cap;bool want,wantEco;uint64_t epoch,rev;IR ir;
    {
        const std::lock_guard<std::mutex> guard(control);
        fs=rate;block=blockLimit;inputs=inputChannels;latency=hostLatency;
        epoch=requestEpoch.load();cap=qualityCap.load();want=stereo.load();wantEco=eco.load();rev=irRevision.load();ir=desiredIR;
    }
    if(block<=0) return {};
    return makeConfiguration(fs,block,inputs,latency,want,wantEco,cap,ir,epoch,rev);
}
bool Processor::configurationMatches(const Configuration& c) const noexcept
{
    return c.epoch==requestEpoch.load() && c.cap==qualityCap.load() &&
           c.wantStereo==stereo.load() && c.wantEco==eco.load() && c.irRev==irRevision.load();
}
void Processor::retireConfiguration(Configuration* c) noexcept
{
    if(!c) return;
    auto* head=retiredConfig.load(std::memory_order_relaxed);
    do { c->next=head; } while(!retiredConfig.compare_exchange_weak(head,c,std::memory_order_release,std::memory_order_relaxed));
}
void Processor::collectRetiredConfigurations() noexcept
{
    auto* c=retiredConfig.exchange(nullptr,std::memory_order_acquire);
    while(c) { auto* next=c->next;delete c;c=next; }
}
void Processor::cleanupConfigurations() noexcept
{
    delete readyConfig.exchange(nullptr);
    delete current;current=nullptr;
    delete staging;staging=nullptr;
    collectRetiredConfigurations();
}
void Processor::stopConfigurationWorker()
{
    stopWorker.store(true);workerWake.notify_one();
    if(configWorker.joinable()) configWorker.join();
}
void Processor::configurationLoop()
{
    uint64_t attempted=std::numeric_limits<uint64_t>::max();
    while(!stopWorker.load())
    {
        collectRetiredConfigurations();collectRetired();
        const auto epoch=requestEpoch.load();
        if(epoch!=attempted && (modelPending()))
        {
            attempted=epoch;
            try
            {
                auto cfg=buildDesiredConfiguration();
                if(cfg && !stopWorker.load() && configurationMatches(*cfg))
                {
                    attempted=cfg->epoch;
                    delete readyConfig.exchange(cfg.release(),std::memory_order_acq_rel);
                }
            }
            catch(...) { if(epoch==requestEpoch.load()) switchError.store(true); }
        }
        // No notification or interaction with the worker from processBlock.
        std::unique_lock<std::mutex> lock(workerWaitMutex);
        workerWake.wait_for(lock,std::chrono::milliseconds(12));
    }
    collectRetiredConfigurations();collectRetired();
}
void Processor::applyConfiguration(Configuration* cfg) noexcept
{
    retireConfiguration(current);current=cfg;
    retire(active);retire(outgoing);outgoing=nullptr;
    active=current->preparedCabinet.release();fadePos=0;
    appliedCap.store(cfg->cap);activeStereoRequest.store(cfg->wantStereo);activeEco.store(cfg->wantEco);
    channelCount.store(cfg->count);factor.store(cfg->factor);ampIdle.store(false);
}
void Processor::maybeBeginTransition() noexcept
{
    if(phase!=SwitchPhase::Stable) return;
    auto* cfg=readyConfig.exchange(nullptr,std::memory_order_acq_rel);
    if(!cfg) return;
    if(!configurationMatches(*cfg) || (!modelPending()))
    { retireConfiguration(cfg);return; }
    staging=cfg;phase=SwitchPhase::Out;transitionRemaining=transitionSamples;
}
void Processor::finishTransitionChunk(int n) noexcept
{
    if(phase==SwitchPhase::Stable) return;
    transitionRemaining-=n;
    if(transitionRemaining>0) return;
    if(phase==SwitchPhase::Out)
    {
        if(configurationMatches(*staging)) applyConfiguration(staging);
        else retireConfiguration(staging);
        staging=nullptr;phase=SwitchPhase::In;transitionRemaining=transitionSamples;
    }
    else phase=SwitchPhase::Stable;
}
void Processor::activateOfflineRequest()
{
    if(!modelPending()&&phase==SwitchPhase::Stable) return;
    auto* cfg=readyConfig.exchange(nullptr,std::memory_order_acq_rel);
    if(cfg&&!configurationMatches(*cfg)) { retireConfiguration(cfg);cfg=nullptr; }
    if(!cfg && staging && configurationMatches(*staging)) { cfg=staging;staging=nullptr; }
    retireConfiguration(staging);staging=nullptr;
    phase=SwitchPhase::Stable;transitionRemaining=0;
    if(!modelPending()) { retireConfiguration(cfg);return; }
    try
    {
        if(!cfg) cfg=buildDesiredConfiguration().release();
        if(cfg && configurationMatches(*cfg)) { applyConfiguration(cfg);switchError.store(false); }
        else { retireConfiguration(cfg);switchError.store(true); }
    }
    catch(...) { retireConfiguration(cfg);switchError.store(true); }
}
void Processor::prepareToPlay(double fs,int maxBlock)
{
    stopConfigurationWorker();
    const std::lock_guard<std::mutex> guard(control);
    cleanupConfigurations();cleanupCabinets();
    rate=fs;blockLimit=std::max(1,maxBlock);
    inputChannels=std::clamp(getMainBusNumInputChannels(),1,2);
    // Use the same JUCE filter topology and rounding as AmpSim. Keeping
    // reported latency constant avoids host PDC changes while playing.
    hostLatency=0;
    for(int cap:{2,4,8})
    {
        const int stages=vamp::ampOversamplingStages(fs,static_cast<vamp::AmpQuality>(cap));
        juce::dsp::Oversampling<float> os(1,static_cast<size_t>(stages),
            juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR,true,false);
        os.initProcessing(static_cast<size_t>(blockLimit));
        hostLatency=std::max(hostLatency,juce::roundToInt(os.getLatencyInSamples())+vamp::EcoRateBridge::latency(1<<stages));
    }
    auto cfg=makeConfiguration(fs,blockLimit,inputChannels,hostLatency,stereo.load(),eco.load(),qualityCap.load(),
                               desiredIR,requestEpoch.load(),irRevision.load());
    applyConfiguration(cfg.release());
    cabScratch.setSize(inputChannels,blockLimit);
    fadeSamples=std::max(1,juce::roundToInt(.015*rate));fadePos=0;
    transitionSamples=std::max(1,juce::roundToInt(.006*rate));
    phase=SwitchPhase::Stable;transitionRemaining=0;
    setLatencySamples(hostLatency);
    inputPeak=0.f;outputPeak=0.f;
    switchError.store(false);stopWorker.store(false);
    configWorker=std::thread([this]{configurationLoop();});
}
void Processor::releaseResources()
{
    stopConfigurationWorker();
    const std::lock_guard<std::mutex> guard(control);
    blockLimit=0;factor.store(0);channelCount.store(0);ampIdle.store(false);
    cleanupConfigurations();cleanupCabinets();
    cabScratch.setSize(0,0);
}
void Processor::peak(std::atomic<float>& dst,const float* x,int n) noexcept
{
    float p=0; for(int i=0;i<n;++i) p=std::max(p,std::abs(x[i]));
    float old=dst.load(std::memory_order_relaxed);
    while(p>old&&!dst.compare_exchange_weak(old,p,std::memory_order_relaxed)) {}
}
void Processor::processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    midi.clear();
    if(blockLimit<=0 || !active) { b.clear(); return; }
    const int length=b.getNumSamples(), outs=std::min(b.getNumChannels(),getTotalNumOutputChannels());
    if(!current || outs<1 || b.getNumChannels()<inputChannels) { b.clear(); return; }
    const bool offline=isNonRealtime();
    if(offline)
    {
        // Explicit offline processing is allowed to wait for preparation.
        // Never silently render the previous requested mode if preparation failed.
        activateOfflineRequest();
        if(modelPending()) { b.clear();return; }
    }
    auto v=[](std::atomic<float>* f){return f->load(std::memory_order_relaxed);};
    vamp::AmpSim::Settings s;
    s.channel=juce::roundToInt(v(p.channel)); s.bright=v(p.bright)>.5f; s.crunch=v(p.crunch)>.5f; s.noise=v(p.noise)>.5f;
    s.tubeSet=juce::roundToInt(v(p.tubes)); s.gain=v(p.gain)*.1f; s.bass=v(p.bass)*.1f; s.mid=v(p.mid)*.1f; s.treble=v(p.treble)*.1f;
    s.presence=v(p.presence)*.1f; s.resonance=v(p.resonance)*.1f; s.master=v(p.master)*.1f; s.volumeDb=v(p.volume);
    s.boostOn=v(p.boostOn)>.5f; s.boostDrive=v(p.boostDrive)*.1f; s.boostBright=v(p.boostTone)*.1f;
    s.boostLevel=v(p.boostLevel)*.1f; s.boostAttack=juce::roundToInt(v(p.boostAttack))-1; s.boostModel=juce::roundToInt(v(p.boostModel));
    const auto inDb=v(p.inGain), outDb=v(p.outGain), threshold=v(p.gateThresh), release=v(p.gateRelease);
    const bool gateOn=v(p.gateOn)>.5f, cabOn=v(p.cabOn)>.5f;
    for(int start=0;start<length;)
    {
        if(!offline) maybeBeginTransition();
        beginCabinetChange();
        if(!cabOn && outgoing) { retire(outgoing); outgoing=nullptr; }
        const int ins=current->count;
        const int n=std::min(std::min(blockLimit,length-start),
            phase==SwitchPhase::Stable?blockLimit:transitionRemaining);
        if(ins==1 && inputChannels==2)
        {
            // Averaging preserves the level of identical L/R and lets both
            // input channels contribute to the mono circuit. A bad sample on
            // either lane must not poison the valid lane.
            auto* l=b.getWritePointer(0,start); const auto* r=b.getReadPointer(1,start);
            for(int i=0;i<n;++i)
            {
                const float a=std::isfinite(l[i])?std::clamp(l[i],-1000.f,1000.f):0.f;
                const float z=std::isfinite(r[i])?std::clamp(r[i],-1000.f,1000.f):0.f;
                l[i]=.5f*a+.5f*z;
            }
        }
        bool allSleeping=true;
        for(int c=0;c<ins;++c)
        {
            auto* x=b.getWritePointer(c,start); auto& chain=*current->channels[c];
            chain.pre(x,n,inDb,gateOn,threshold,release);
            peak(inputPeak,x,n);
            chain.processAmp(x,n,s);
            allSleeping &= chain.idle.isSleeping();
            if(cabOn)
            {
                if(outgoing)
                {
                    float* old=cabScratch.getWritePointer(c);
                    std::copy(x,x+n,old);
                    outgoing->process(c,old,n);
                    active->process(c,x,n);
                    for(int i=0;i<n;++i)
                    {
                        const float a=std::min(1.f,static_cast<float>(fadePos+i+1)/static_cast<float>(fadeSamples));
                        x[i]=old[i]*(1.f-a)+x[i]*a;
                    }
                }
                else active->process(c,x,n);
            }
            chain.post(x,n,outDb);
            chain.compensate(x,n);
            if(phase!=SwitchPhase::Stable)
                for(int i=0;i<n;++i)
                {
                    const float a=static_cast<float>(std::max(0,transitionRemaining-i-1))/transitionSamples;
                    x[i]*=phase==SwitchPhase::Out?a:1.f-a;
                }
            peak(outputPeak,x,n);
        }
        ampIdle.store(allSleeping,std::memory_order_relaxed);
        if(outgoing && (fadePos+=n)>=fadeSamples) { retire(outgoing); outgoing=nullptr; }
        if(ins==1 && outs==2) b.copyFrom(1,start,b,0,start,n);
        for(int c=outs;c<b.getNumChannels();++c) b.clear(c,start,n);
        finishTransitionChunk(n);
        start+=n;
    }
}
bool Processor::validIR(const IR& ir) noexcept
{
    if(ir.samples.empty()) return true;
    if(!std::isfinite(ir.rate)||ir.rate<8000.||ir.rate>384000.||ir.samples.size()>2000000
       ||ir.samples.size()>static_cast<size_t>(ir.rate*10.0)) return false;
    bool nonzero=false;
    for(float x:ir.samples) { if(!std::isfinite(x)||std::abs(x)>1e6f) return false; nonzero|=x!=0.f; }
    return nonzero;
}
bool Processor::loadIR(const juce::File& file,juce::String& error)
{
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(fm.createReaderFor(file));
    if(!reader || reader->lengthInSamples<=0 || !std::isfinite(reader->sampleRate)
        ||reader->sampleRate<8000.||reader->sampleRate>384000.)
    { error="Invalid or unsupported IR file."; return false; }
    const int n=static_cast<int>(std::min<juce::int64>(reader->lengthInSamples,
        std::min<juce::int64>(2000000,static_cast<juce::int64>(reader->sampleRate*10.))));
    juce::AudioBuffer<float> mono(1,n);
    if(!reader->read(&mono,0,n,0,true,false)) { error="IR could not be decoded."; return false; }
    IR ir; ir.name=file.getFileName(); ir.rate=reader->sampleRate;
    ir.samples.assign(mono.getReadPointer(0),mono.getReadPointer(0)+n);
    if(!validIR(ir)) { error="IR is silent, non-finite, or invalid."; return false; }
    const double g=vamp::cabMatchGain(ir.samples.data(),n,ir.rate);
    if(!std::isfinite(g)||g<=0||g>1e6) { error="IR matching gain out of range."; return false; }
    for(auto& x:ir.samples) x*=static_cast<float>(g);
    if(!validIR(ir)) { error="Invalid matched IR."; return false; }
    publishIR(std::move(ir)); return true;
}
void Processor::clearIR() { publishIR({}); }
juce::String Processor::irName() const
{
    const std::lock_guard<std::mutex> guard(control);
    return desiredIR.name.isEmpty()?"Built-in 4x12":desiredIR.name;
}
void Processor::getStateInformation(juce::MemoryBlock& dst)
{
    auto tree=parameters.copyState();
    tree.setProperty("oversamplingCap",qualityCap.load(),nullptr);
    tree.setProperty("stereo",stereo.load(),nullptr);
    tree.setProperty("ecoModel",eco.load(),nullptr);
    tree.setProperty("economy",qualityCap.load()!=8,nullptr); // old-build compatibility
    {
        const std::lock_guard<std::mutex> guard(control);
        tree.setProperty("irName",desiredIR.name,nullptr);
        tree.setProperty("irRate",desiredIR.rate,nullptr);
        juce::String encoded;
        if(!desiredIR.samples.empty())
        {
            juce::MemoryBlock mb(desiredIR.samples.data(),desiredIR.samples.size()*sizeof(float));
            encoded=mb.toBase64Encoding();
        }
        tree.setProperty("irData",encoded,nullptr);
    }
    if(auto xml=tree.createXml()) copyXmlToBinary(*xml,dst);
}
void Processor::setStateInformation(const void* data,int bytes)
{
    if(!data || bytes<=0 || bytes>16000000) return;
    auto xml=getXmlFromBinary(data,bytes);
    if(!xml || !xml->hasTagName(parameters.state.getType().toString())) return;
    auto tree=juce::ValueTree::fromXml(*xml);
    IR ir;
    ir.name=tree.getProperty("irName").toString().substring(0,256);
    ir.rate=static_cast<double>(tree.getProperty("irRate",0.));
    const auto raw=tree.getProperty("irData").toString();
    if(raw.isNotEmpty())
    {
        juce::MemoryBlock mb;
        if(!mb.fromBase64Encoding(raw)||mb.getSize()%sizeof(float)!=0||mb.getSize()>2000000*sizeof(float)) return;
        ir.samples.resize(mb.getSize()/sizeof(float));
        if(!ir.samples.empty())std::memcpy(ir.samples.data(),mb.getData(),mb.getSize());
        if(!validIR(ir)) return;
        if(ir.samples.empty())ir={};
        else if(ir.name.isEmpty())ir.name="Embedded IR";
    }
    else ir={};
    const int oldCap=static_cast<bool>(tree.getProperty("economy",true))?4:8;
    const int cap=static_cast<int>(tree.getProperty("oversamplingCap",oldCap));
    requestOversampling(cap==1?2:(cap==2||cap==4||cap==8?cap:oldCap)); // migrate rejected 1x experimental choice
    requestStereo(static_cast<bool>(tree.getProperty("stereo",false)));
    requestEco(static_cast<bool>(tree.getProperty("ecoModel",false)));
    tree.removeProperty("irName",nullptr);
    tree.removeProperty("irRate",nullptr);
    tree.removeProperty("irData",nullptr);
    tree.removeProperty("economy",nullptr);
    tree.removeProperty("oversamplingCap",nullptr);
    tree.removeProperty("stereo",nullptr);
    tree.removeProperty("ecoModel",nullptr);
    parameters.replaceState(tree);
    publishIR(std::move(ir));
}
juce::AudioProcessorEditor* Processor::createEditor(){return new Editor(*this);}
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new dyst::Processor();}
