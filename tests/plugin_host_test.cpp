#include "plugin/PluginProcessor.h"
#include "plugin/PluginEditor.h"
#include <cstdio>
#include <limits>
#include <chrono>
#include <cmath>

using dyst::Processor;
namespace
{
constexpr int block=64;
constexpr double fs=44100.0;
int passed=0;
void check(bool pass,const char* msg)
{
    std::printf("%s %s\n",pass?"PASS":"FAIL",msg);std::fflush(stdout);
    if(!pass) std::exit(1); ++passed;
}
void set(Processor& p,const char* id,float value)
{
    auto* param=p.parameters.getParameter(id);
    param->setValueNotifyingHost(param->convertTo0to1(value));
}
void input(juce::AudioBuffer<float>& b,int offset,bool stereo=false)
{
    for(int i=0;i<b.getNumSamples();++i)
    {
        const double t=double(offset+i)/fs;
        const double x=.23*std::sin(2*vamp::kPi*83*t)+.06*std::sin(2*vamp::kPi*249*t);
        b.setSample(0,i,static_cast<float>(x));
        if(b.getNumChannels()>1)b.setSample(1,i,stereo?static_cast<float>(.21*std::sin(2*vamp::kPi*157*t)):0.f);
    }
}
bool finite(const juce::AudioBuffer<float>& b)
{
    for(int c=0;c<b.getNumChannels();++c)for(int i=0;i<b.getNumSamples();++i) if(!std::isfinite(b.getSample(c,i)))return false;
    return true;
}
bool equal(const juce::AudioBuffer<float>& a,const juce::AudioBuffer<float>& b)
{
    if(a.getNumChannels()!=b.getNumChannels()||a.getNumSamples()!=b.getNumSamples())return false;
    for(int c=0;c<a.getNumChannels();++c)for(int i=0;i<a.getNumSamples();++i)if(a.getSample(c,i)!=b.getSample(c,i))return false;
    return true;
}
juce::AudioProcessor::BusesLayout layout(bool stereoIn,bool stereoOut)
{
    juce::AudioProcessor::BusesLayout l;
    l.inputBuses.add(stereoIn?juce::AudioChannelSet::stereo():juce::AudioChannelSet::mono());
    l.outputBuses.add(stereoOut?juce::AudioChannelSet::stereo():juce::AudioChannelSet::mono());
    return l;
}
juce::File testWav()
{
    auto path=juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("Dystorator-host-"+juce::Uuid().toString()+".wav");
    juce::MemoryOutputStream s;
    constexpr int n=512;
    s.write("RIFF",4);s.writeInt(36+n*2);s.write("WAVEfmt ",8);s.writeInt(16);s.writeShort(1);s.writeShort(1);
    s.writeInt(44100);s.writeInt(88200);s.writeShort(2);s.writeShort(16);s.write("data",4);s.writeInt(n*2);
    for(int i=0;i<n;++i)s.writeShort(static_cast<short>(i==0?16000:(i==21?8000:(i==80?-4000:0))));
    check(path.replaceWithData(s.getData(),s.getDataSize()),"temporary test IR file created");
    return path;
}
}
int main(int argc,char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::MidiBuffer midi;
    {
        Processor p;
        check(p.getParameters().size()==25,"exactly 25 retained host parameters");
        check(p.isBusesLayoutSupported(layout(false,false))&&p.isBusesLayoutSupported(layout(false,true))
              &&p.isBusesLayoutSupported(layout(true,true))&&!p.isBusesLayoutSupported(layout(true,false)),"bus policy mono amp on mono or stereo bus");
        check(p.requestedEconomy(),"new instances default to economy");
        p.requestEconomy(false);
        p.prepareToPlay(fs,block);
        vamp::AmpSim original; original.prepare(fs,block);
        vamp::AmpSim::Settings s; s.gain=6.9f*.1f; s.master=4.6f*.1f; s.treble=6.f*.1f;
        vamp::Biquad cab[5];vamp::setupFallbackCab(cab,fs);
        // Match the original host wrapper's two 50 ms gain ramps, including
        // JUCE's initial linear SmoothedValue of zero at stream start.
        juce::dsp::Gain<float> refInput, refOutput;
        refInput.prepare({fs,block,1});refOutput.prepare({fs,block,1});
        refInput.setRampDurationSeconds(.05);refOutput.setRampDurationSeconds(.05);
        check(p.activeFactor()==8&&p.getLatencySamples()==original.getLatencySamples(),"8x reference and reported amp latency");
        juce::AudioBuffer<float> b(1,block), ref(1,block);
        double square=0, signal=0, time=0;
        for(int off=0;off<8192;off+=block)
        {
            input(b,off);ref.copyFrom(0,0,b,0,0,block);
            refInput.setGainDecibels(0.f);refOutput.setGainDecibels(0.f);
            auto audioBlock=juce::dsp::AudioBlock<float>(ref);
            auto context=juce::dsp::ProcessContextReplacing<float>(audioBlock);
            refInput.process(context);
            original.process(ref.getWritePointer(0),block,s);
            for(int i=0;i<block;++i){float x=ref.getSample(0,i);for(auto& f:cab)x=f.process(x);ref.setSample(0,i,x);}
            refOutput.process(context);
            const auto t=std::chrono::steady_clock::now();p.processBlock(b,midi);
            time+=std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count();
            for(int i=0;i<block;++i){double a=b.getSample(0,i),r=ref.getSample(0,i);square+=(a-r)*(a-r);signal+=r*r;}
        }
        // Compare the entire unchanged chain including identical input/output ramps.
        std::printf("reference residual %.6g, CPU %.3f%% one logical core\n",std::sqrt(square/std::max(signal,1e-30)),100*time/(8192/fs));
        check(signal>1e-6&&square/std::max(signal,1e-30)<1e-10,"active 8x mono matches direct reference amp + built-in cabinet (-100 dB gate)");
        // Reference continues to simulate the physical mains ripple. The
        // optimized instance enters idle only after a long, inaudible tail.
        const auto runReference=[&](juce::AudioBuffer<float>& r)
        {
            auto audioBlock=juce::dsp::AudioBlock<float>(r);
            auto context=juce::dsp::ProcessContextReplacing<float>(audioBlock);
            refInput.process(context);original.process(r.getWritePointer(0),block,s);
            for(int i=0;i<block;++i){float x=r.getSample(0,i);for(auto& f:cab)x=f.process(x);r.setSample(0,i,x);}
            refOutput.process(context);
        };
        double idleTime=0.; int idleBlocks=0; bool idleQuiet=true;
        for(int off=0;off<4*fs;off+=block)
        {
            b.clear();ref.clear();
            runReference(ref);
            const auto t=std::chrono::steady_clock::now();p.processBlock(b,midi);
            if(off>3*fs)
            {
                idleTime+=std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count();++idleBlocks;
                idleQuiet &= p.isAmpIdle()&&b.getMagnitude(0,block)<1e-5f;
            }
        }
        check(p.isAmpIdle()&&idleQuiet,"8x amp enters idle on a silent DAW stream, output inaudible");
        std::printf("8x idle CPU %.5f%% one logical core\n",100*idleTime/(idleBlocks*block/fs));
        check(idleTime/(idleBlocks*block)<(time/8192)*.25,"idle CPU time per sample <25% of active reference");
        square=signal=0;double maxDiff=0;
        for(int off=0;off<8192;off+=block)
        {
            input(b,off);ref.copyFrom(0,0,b,0,0,block);runReference(ref);p.processBlock(b,midi);
            for(int i=0;i<block;++i){double a=b.getSample(0,i),r=ref.getSample(0,i);double d=a-r;square+=d*d;signal+=r*r;maxDiff=std::max(maxDiff,std::abs(d));}
        }
        std::printf("resume from idle: relative RMS %.2f dB; max difference %.8f FS\n",10*std::log10(std::max(square,1e-300)/std::max(signal,1e-300)),maxDiff);
        check(!p.isAmpIdle()&&signal>1e-6&&square/std::max(signal,1e-30)<1e-5&&maxDiff<.003,"idle wake preserves reference guitar response (-50 dB relative gate)");
        p.requestEconomy(true);check(p.activeFactor()==8&&p.qualityPending(),"quality request never re-prepares in audio callback");
        p.releaseResources(); p.prepareToPlay(fs,block);
        check(p.activeFactor()==4&&!p.qualityPending(),"economy active after re-prepare");
        juce::AudioBuffer<float> huge(1,513);input(huge,0);huge.setSample(0,23,std::numeric_limits<float>::quiet_NaN());
        huge.setSample(0,45,std::numeric_limits<float>::infinity());
        p.processBlock(huge,midi);check(finite(huge),"oversized callback, NaN and Inf recovery");
        juce::AudioBuffer<float> empty(1,0);p.processBlock(empty,midi);
        // All controls exercised, including model and channel switches.
        set(p,ids::inGateOn,1);set(p,ids::boostOn,1);set(p,ids::boostModel,1);set(p,ids::channel,1);
        set(p,ids::ampGain,8.5f);set(p,ids::tubeSet,2);set(p,ids::master,6.f);
        for(int i=0;i<16;++i){input(b,i*block);p.processBlock(b,midi);}
        check(finite(b),"parameter and channel/drive/tube switches finite");
        juce::MemoryBlock state;p.getStateInformation(state);
        Processor q;q.setStateInformation(state.getData(),static_cast<int>(state.getSize()));
        check(q.requestedEconomy()&&std::abs(q.parameters.getRawParameterValue(ids::ampGain)->load()-8.5f)<.001f
           &&q.parameters.getRawParameterValue(ids::boostModel)->load()==1.f,"quality and automation state recall");
        if(argc>1)
        {
            std::unique_ptr<juce::AudioProcessorEditor> editor(p.createEditor());
            check(editor!=nullptr&&editor->getWidth()==950&&editor->getHeight()==490,"custom GUI instantiated");
            auto image=editor->createComponentSnapshot(editor->getLocalBounds());
            auto dest=juce::File(juce::String(argv[1]));auto stream=dest.createOutputStream();
            juce::PNGImageFormat png;
            check(stream&&png.writeImageToStream(image,*stream),"GUI screenshot saved");
        }
    }
    {
        Processor p;check(p.setBusesLayout(layout(false,true)),"mono-to-stereo layout accepted");
        p.requestEconomy(true);p.prepareToPlay(fs,block);
        juce::AudioBuffer<float> b(2,block);
        bool duplicate=true;
        for(int i=0;i<16;++i)
        {input(b,i*block);p.processBlock(b,midi);for(int j=0;j<block;++j)duplicate &= b.getSample(0,j)==b.getSample(1,j);}
        check(duplicate&&finite(b),"one amp, identical mono-to-stereo output");
    }
    {
        Processor p;check(p.setBusesLayout(layout(true,true)),"stereo-to-stereo layout accepted");
        Processor mono;p.prepareToPlay(fs,block);mono.prepareToPlay(fs,block);
        check(p.activeFactor()==4&&mono.activeFactor()==4,"economy is active by default, both layouts");
        juce::AudioBuffer<float> b(2,block), m(1,block);
        bool duplicate=true;double stereoTime=0.,monoTime=0.;
        for(int i=0;i<128;++i)
        {
            input(b,i*block,true);m.copyFrom(0,0,b,0,0,block);
            auto t=std::chrono::steady_clock::now();p.processBlock(b,midi);
            stereoTime+=std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count();
            t=std::chrono::steady_clock::now();mono.processBlock(m,midi);
            monoTime+=std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count();
            for(int j=0;j<block;++j)duplicate &= b.getSample(0,j)==m.getSample(0,j)&&b.getSample(1,j)==m.getSample(0,j);
        }
        std::printf("4x active CPU: stereo bus %.3f%%, mono bus %.3f%% one logical core\n",
            100*stereoTime/(128*block/fs),100*monoTime/(128*block/fs));
        check(finite(b)&&duplicate,"stereo host bus uses one amp, exactly matches mono (left input)");
        double idleTime=0;int idleBlocks=0;
        for(int off=0;off<4*fs;off+=block)
        {
            b.clear();auto t=std::chrono::steady_clock::now();p.processBlock(b,midi);
            if(off>3*fs){idleTime+=std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count();++idleBlocks;}
        }
        std::printf("4x stereo bus idle CPU %.5f%% one logical core\n",100*idleTime/(idleBlocks*block/fs));
        const float leftPeak=b.getMagnitude(0,0,block),rightPeak=b.getMagnitude(1,0,block);
        std::printf("4x idle state %d, output peaks %.9g %.9g FS\n",int(p.isAmpIdle()),leftPeak,rightPeak);
        check(p.isAmpIdle()&&leftPeak<1e-5f&&rightPeak<1e-5f,"4x stereo bus sleeps after silent tail");
        check(idleTime/(idleBlocks*block)<(stereoTime/(128*block))*.25,"4x idle markedly faster than active");
        input(b,0,true);p.processBlock(b,midi);
        check(!p.isAmpIdle()&&finite(b),"nonzero input wakes immediately");
        for(int off=0;off<3*fs;off+=block){b.clear();p.processBlock(b,midi);}
        check(p.isAmpIdle(),"returns to idle after second silent tail");
        set(p,ids::ampGain,5.f);b.clear();p.processBlock(b,midi);
        check(!p.isAmpIdle(),"tone automation wakes idle circuit");
        set(p,ids::ampNoise,1);b.clear();p.processBlock(b,midi);
        check(!p.isAmpIdle()&&finite(b),"requested circuit noise disables idle");

    }
    {
        const auto wav=testWav();juce::String err;
        Processor a;a.requestEconomy(true);
        check(a.loadIR(wav,err),"valid external cabinet loads");
        juce::MemoryBlock state;a.getStateInformation(state);
        check(wav.deleteFile(),"original IR file removed");
        Processor b;b.setStateInformation(state.getData(),static_cast<int>(state.getSize()));
        check(a.irName()==b.irName()&&b.irName()!="Built-in 4x12","embedded IR restores without original file");
        a.prepareToPlay(fs,block);b.prepareToPlay(fs,block);
        juce::AudioBuffer<float> x(1,block),y(1,block);
        bool same=true;
        for(int i=0;i<64;++i){input(x,i*block);y.copyFrom(0,0,x,0,0,block);a.processBlock(x,midi);b.processBlock(y,midi);same&=equal(x,y);}
        check(same&&finite(x)&&x.getMagnitude(0,block)>0.f,"restored IR audio bit-identical");
        a.clearIR();
        bool okay=true;
        for(int i=0;i<24;++i){input(x,i*block);a.processBlock(x,midi);okay &= finite(x);}
        check(okay&&a.irName()=="Built-in 4x12","live cabinet switch with crossfade");
        check(!a.loadIR(wav,err)&&a.irName()=="Built-in 4x12","invalid IR leaves cabinet unchanged");
    }
    std::printf("Integration: %d PASS\n",passed);
    return 0;
}
