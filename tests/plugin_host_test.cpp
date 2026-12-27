#include "plugin/PluginProcessor.h"
#include "plugin/PluginEditor.h"
#include <cstdio>
#include <limits>
#include <chrono>
#include <cmath>
#include <thread>
#include <vector>
#include <algorithm>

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
              &&p.isBusesLayoutSupported(layout(true,true))&&!p.isBusesLayoutSupported(layout(true,false)),"mono-to-mono, mono-to-stereo, stereo-to-stereo supported");
        check(p.requestedEconomy()&&!p.requestedStereo()&&!p.requestedEco(),"new instances default to economy 4x and mono");
        p.requestOversampling(1);check(p.requestedOversampling()==4,"rejected 1x is not selectable in processor");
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
        const int compensation=p.getLatencySamples()-original.getLatencySamples();
        check(p.activeFactor()==8&&p.activeAmpCount()==1&&compensation>=vamp::EcoRateBridge::latency(8)&&compensation<=8,"8x reference and fixed Eco-compatible latency");
        std::vector<float> delay(static_cast<size_t>(compensation),0.f);
        size_t delayPos=0;
        auto align=[&](juce::AudioBuffer<float>& r){if(delay.empty())return;for(int i=0;i<r.getNumSamples();++i){float x=r.getSample(0,i);r.setSample(0,i,delay[delayPos]);delay[delayPos]=x;if(++delayPos==delay.size())delayPos=0;}};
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
            refOutput.process(context);align(ref);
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
            refOutput.process(context);align(r);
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
            Processor skin;skin.prepareToPlay(fs,block);
            std::unique_ptr<juce::AudioProcessorEditor> editor(skin.createEditor());
            check(editor!=nullptr&&editor->getWidth()==1340&&editor->getHeight()==560,"dual-view GUI instantiated at fixed size");
            // Save a native preview before interaction checks as well, so a
            // failed binding can be diagnosed visually in the CI artifact.
            {
                auto preview=editor->createComponentSnapshot(editor->getLocalBounds());
                auto dest=juce::File(juce::String(argv[1]));auto stream=dest.createOutputStream();
                juce::PNGImageFormat png;check(stream&&png.writeImageToStream(preview,*stream),"default native GUI preview saved");
            }
            auto* renderedLook=dynamic_cast<dyst::FaceplateLook*>(&editor->getLookAndFeel());
            check(renderedLook&&renderedLook->hasRenderedKnobs(),"all 242 knob frames decoded with valid transparency");
            auto* dual=dynamic_cast<dyst::Editor*>(editor.get());
            check(dual!=nullptr,"dual-view editor exposed");
            juce::MemoryBlock appearanceBefore;skin.getStateInformation(appearanceBefore);
            for(bool studio:{true,false})
            {
            dual->setStudioStyle(studio);
            check(dual->isStudioStyle()==studio,"appearance switch applied without replacing editor");
            auto find=[&](const char* id){return editor->findChildWithID(id);};
            std::vector<juce::Component*> controls;
            const char* dialIds[]={ids::ampGain,ids::bass,ids::mid,ids::treble,ids::presence,ids::resonance,ids::master,ids::ampVolume,
                                  ids::inGain,ids::inGateThresh,ids::inGateRelease,ids::boostDrive,ids::boostTone,ids::boostAttack,ids::boostLevel,ids::outGain};
            bool bindings=true;
            for(const auto* id:dialIds)
            {
                auto* slider=dynamic_cast<juce::Slider*>(find(id));
                if(!slider){bindings=false;continue;}controls.push_back(slider);
                auto* param=skin.parameters.getParameter(id);
                const float original=skin.parameters.getRawParameterValue(id)->load();
                slider->setValue(param->convertFrom0to1(.7f),juce::sendNotificationSync);
                const float moved=skin.parameters.getRawParameterValue(id)->load();
                bindings &= std::abs(moved-float(slider->getValue()))<.001f;
                set(skin,id,original);
                bindings &= std::abs(slider->getValue()-original)<.001;
            }
            check(bindings&&controls.size()==16,"all 16 rotary controls retain bidirectional parameter bindings");
            const char* switchIds[]={ids::ampBright,ids::ampCrunch,ids::ampNoise,ids::inGateOn,ids::boostOn,ids::cabOn};
            bool toggleBindings=true;
            for(const auto* id:switchIds)
            {
                auto* button=dynamic_cast<juce::ToggleButton*>(find(id));
                if(!button){toggleBindings=false;continue;}controls.push_back(button);
                const bool original=skin.parameters.getRawParameterValue(id)->load()>.5f;
                button->setToggleState(!original,juce::sendNotificationSync);
                toggleBindings &= (skin.parameters.getRawParameterValue(id)->load()>.5f)==!original;
                set(skin,id,original?1.f:0.f);
                toggleBindings &= button->getToggleState()==original;
            }
            check(toggleBindings,"all six switches retain bidirectional parameter bindings");
            bool choiceBindings=true;
            for(const auto* id:{ids::tubeSet,ids::boostModel})
            {
                auto* combo=dynamic_cast<juce::ComboBox*>(find(id));
                if(!combo){choiceBindings=false;continue;}controls.push_back(combo);
                combo->setSelectedId(2,juce::sendNotificationSync);
                choiceBindings &= skin.parameters.getRawParameterValue(id)->load()==1.f;
                set(skin,id,0.f);choiceBindings &= combo->getSelectedId()==1;
            }
            check(choiceBindings,"tube and drive selectors retain bidirectional parameter bindings");
            bool channels=true;int channel=0;
            for(const auto* id:{"channelClean","channelBlue","channelRed"})
            {
                auto* button=dynamic_cast<juce::TextButton*>(find(id));
                if(!button){channels=false;continue;}controls.push_back(button);button->onClick();
                channels &= skin.parameters.getRawParameterValue(ids::channel)->load()==float(channel++) && button->getToggleState();
            }
            check(channels&&channel==3,"CLEAN BLUE RED buttons select and indicate their host parameter");
            for(const auto* id:{"modeMono","modeStereo","modelEmulation","modelEco","quality","loadIR","builtInCabinet","appearance"})
                if(auto* c=find(id))controls.push_back(c);
            bool bounds=controls.size()==35,nonoverlap=true;
            for(auto* c:controls)bounds &= c->isVisible() && editor->getLocalBounds().contains(c->getBounds()) && !c->getBounds().isEmpty();
            for(size_t a=0;a<controls.size();++a)for(size_t b=a+1;b<controls.size();++b)
                nonoverlap &= !controls[a]->getBounds().intersects(controls[b]->getBounds());
            check(bounds&&nonoverlap,"all 35 interactive controls visible, inside panel and non-overlapping");
            check(find(ids::inGain)->getBounds().getRight()<find(ids::inGateThresh)->getX()
                  &&find(ids::inGateRelease)->getBounds().getRight()<find(ids::boostDrive)->getX()
                  &&find(ids::boostLevel)->getBounds().getRight()<find(ids::ampGain)->getX()
                  &&find(ids::ampVolume)->getBounds().getRight()<find("loadIR")->getX()
                  &&find("builtInCabinet")->getBounds().getRight()<find(ids::outGain)->getX(),
                  "GUI follows actual input gate drive amp cabinet output order");
            auto image=editor->createComponentSnapshot(editor->getLocalBounds());
            const auto paperPixel=image.getPixelAt(800,100);
            check(image.isValid() && image.getWidth()==1340 && image.getHeight()==560
                  && (studio ? (paperPixel.getRed()>170 && paperPixel.getGreen()>170)
                             : (image.getPixelAt(850,136).getRed()>80 && image.getPixelAt(850,136).getRed()>image.getPixelAt(850,136).getGreen()+20)),
                  "selected studio frontplate or original amp artwork rendered");
            auto dest=juce::File(juce::String(argv[1]));
            if(!studio)dest=dest.getSiblingFile("GUI-Dystopia.png");
            auto stream=dest.createOutputStream();
            juce::PNGImageFormat png;check(stream&&png.writeImageToStream(image,*stream),"finished native GUI screenshot saved");
            }
            // Return every parameter touched by the control tests to its initial value.
            set(skin,ids::channel,2.f);
            juce::MemoryBlock appearanceAfter;skin.getStateInformation(appearanceAfter);
            check(appearanceBefore==appearanceAfter,"switching views and restoring controls leaves project state byte-identical");

        }
    }
    {
        Processor p;check(p.setBusesLayout(layout(false,true)),"mono-to-stereo layout accepted");
        p.requestEconomy(true);p.requestStereo(true);p.prepareToPlay(fs,block);
        check(p.activeAmpCount()==1&&!p.stereoIsActive()&&!p.stereoPending(),"stereo request on mono input still processes one amp");
        juce::AudioBuffer<float> b(2,block);
        bool duplicate=true;
        for(int i=0;i<16;++i)
        {input(b,i*block);p.processBlock(b,midi);for(int j=0;j<block;++j)duplicate &= b.getSample(0,j)==b.getSample(1,j);}
        check(duplicate&&finite(b),"one amp, identical mono-to-stereo output");
    }
    {
        Processor p;check(p.setBusesLayout(layout(true,true)),"stereo bus layout accepted");
        Processor mono;p.prepareToPlay(fs,block);mono.prepareToPlay(fs,block);
        check(p.activeFactor()==4&&p.activeAmpCount()==1&&!p.stereoIsActive(),"default stereo bus uses one economy mono amp");
        juce::AudioBuffer<float> b(2,block), m(1,block);
        bool duplicate=true; double downmixEnergy=0.;
        for(int i=0;i<64;++i)
        {
            input(b,i*block,true);
            for(int j=0;j<block;++j) m.setSample(0,j,.5f*b.getSample(0,j)+.5f*b.getSample(1,j));
            p.processBlock(b,midi);mono.processBlock(m,midi);
            for(int j=0;j<block;++j) {duplicate &= b.getSample(0,j)==m.getSample(0,j)&&b.getSample(1,j)==m.getSample(0,j); downmixEnergy+=double(m.getSample(0,j))*m.getSample(0,j);}
        }
        check(finite(b)&&duplicate&&downmixEnergy>1e-6,"mono mode averages both input channels and duplicates one amp result exactly");
        p.requestStereo(true);
        check(p.stereoPending()&&p.activeAmpCount()==1,"stereo request does not allocate or prepare in callback");
        p.releaseResources();p.prepareToPlay(fs,block);
        check(!p.stereoPending()&&p.activeAmpCount()==2&&p.stereoIsActive(),"reactivation applies true stereo");
        Processor l,r;l.prepareToPlay(fs,block);r.prepareToPlay(fs,block);
        juce::AudioBuffer<float> left(1,block), right(1,block);
        bool exact=true;double stereoTime=0.,monoTime=0.,difference=0.,leftSq=0.,rightSq=0.;
        // Both independently played lanes must match standalone mono amps.
        for(int i=0;i<128;++i)
        {
            if(i==32)for(auto* x:{&p,&l,&r}) {set(*x,ids::bass,7.f);set(*x,ids::boostOn,1);}
            if(i==80)for(auto* x:{&p,&l,&r}) set(*x,ids::channel,1);
            input(b,i*block,true);left.copyFrom(0,0,b,0,0,block);right.copyFrom(0,0,b,1,0,block);
            auto t=std::chrono::steady_clock::now();p.processBlock(b,midi);
            stereoTime+=std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count();
            t=std::chrono::steady_clock::now();l.processBlock(left,midi);
            monoTime+=std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count();
            r.processBlock(right,midi);
            for(int j=0;j<block;++j)
            {
                const float a=left.getSample(0,j),z=right.getSample(0,j);
                exact &= b.getSample(0,j)==a&&b.getSample(1,j)==z;
                difference+=double(a-z)*(a-z);leftSq+=double(a)*a;rightSq+=double(z)*z;
            }
        }
        std::printf("4x active CPU: stereo %.3f%%, mono %.3f%% one logical core\n",100*stereoTime/(128*block/fs),100*monoTime/(128*block/fs));
        check(finite(b)&&exact&&difference>1e-6&&leftSq>1e-6&&rightSq>1e-6,"true stereo sample-identical to two independent mono amps, including control changes");
        // Restore default amp controls before comparing idle/wake results.
        set(p,ids::bass,5.f);set(p,ids::boostOn,0);set(p,ids::channel,2);
        double idleTime=0;int idleBlocks=0;
        for(int off=0;off<4*fs;off+=block)
        {
            b.clear();auto t=std::chrono::steady_clock::now();p.processBlock(b,midi);
            if(off>3*fs){idleTime+=std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count();++idleBlocks;}
        }
        std::printf("4x stereo bus idle CPU %.5f%% one logical core\n",100*idleTime/(idleBlocks*block/fs));
        check(p.isAmpIdle()&&b.getMagnitude(0,0,block)<1e-5f&&b.getMagnitude(1,0,block)<1e-5f,"4x true stereo both lanes sleep after silent tail");
        check(idleTime/(idleBlocks*block)<(stereoTime/(128*block))*.25,"4x stereo idle markedly faster than active");
        // Only one lane wakes; the shared idle indicator must reflect ANY active lane.
        input(b,0,true);b.clear(1,0,block);p.processBlock(b,midi);
        check(!p.isAmpIdle()&&finite(b)&&b.getMagnitude(1,0,block)<1e-5f,"left-only input wakes left amp without false global idle");
        for(int off=0;off<3*fs;off+=block){b.clear();p.processBlock(b,midi);}
        check(p.isAmpIdle(),"both lanes return to idle after second silent tail");
        input(b,0,true);b.clear(0,0,block);p.processBlock(b,midi);
        check(!p.isAmpIdle()&&finite(b)&&b.getMagnitude(0,0,block)<1e-5f,"right-only input wakes right amp independently");
        for(int off=0;off<3*fs;off+=block){b.clear();p.processBlock(b,midi);}
        check(p.isAmpIdle(),"both lanes return to idle after right-only signal");
        set(p,ids::ampGain,5.f);b.clear();p.processBlock(b,midi);
        check(!p.isAmpIdle(),"tone automation wakes idle circuits");
        set(p,ids::ampNoise,1);b.clear();p.processBlock(b,midi);
        check(!p.isAmpIdle()&&finite(b),"requested circuit noise disables idle");
        p.requestStereo(false);check(p.stereoPending(),"mono request pending before processing");
        p.releaseResources();p.prepareToPlay(fs,block);
        check(!p.stereoPending()&&p.activeAmpCount()==1,"reactivation returns to one amp");
    }
    {
        // Check every selectable quality and both processing modes, plus persisted state.
        for(int cap:{2,4,8})
        {
            Processor p;check(p.setBusesLayout(layout(true,true)),"quality test stereo layout accepted");
            p.requestOversampling(cap);p.requestStereo(true);p.prepareToPlay(fs,block);
            check(p.activeFactor()==cap&&p.activeAmpCount()==2&&!p.qualityPending()&&!p.stereoPending(),"requested factor and stereo applied at 44.1 kHz");
            Processor l,r;for(auto* mono:{&l,&r}) {mono->requestOversampling(cap);mono->prepareToPlay(fs,block);}
            check(l.getLatencySamples()==p.getLatencySamples()&&r.getLatencySamples()==p.getLatencySamples(),"mono and stereo report equal latency at selected factor");
            juce::AudioBuffer<float> b(2,block),left(1,block),right(1,block);double cpu=0.,monoCpu=0.,energy=0.,diff=0.;bool good=true,exact=true;
            // Fixed RED, then Blue/Clean, boosts, large/exceptional input in both lanes.
            for(int i=0;i<96;++i)
            {
                if(i==32)for(auto* x:{&p,&l,&r}) set(*x,ids::channel,1);
                if(i==64)for(auto* x:{&p,&l,&r}){set(*x,ids::channel,0);set(*x,ids::boostOn,1);}
                input(b,i*block,true);
                if(i==48){b.setSample(0,0,std::numeric_limits<float>::quiet_NaN());b.setSample(1,0,std::numeric_limits<float>::infinity());}
                left.copyFrom(0,0,b,0,0,block);right.copyFrom(0,0,b,1,0,block);
                auto t=std::chrono::steady_clock::now();p.processBlock(b,midi);
                cpu+=std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count();
                t=std::chrono::steady_clock::now();l.processBlock(left,midi);
                monoCpu+=std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count();r.processBlock(right,midi);
                good &= finite(b)&&b.getMagnitude(0,block)<100.f;
                for(int j=0;j<block;++j){double a=b.getSample(0,j),z=b.getSample(1,j);energy+=a*a+z*z;diff+=(a-z)*(a-z);exact &= a==left.getSample(0,j)&&z==right.getSample(0,j);}
            }
            check(good&&energy>1e-6&&diff>1e-6&&exact,"quality renders finite, bounded true stereo bit-identical to two mono amps");
            std::printf("%dx workload CPU: stereo %.3f%%, mono %.3f%% one logical core\n",cap,100*cpu/(96*block/fs),100*monoCpu/(96*block/fs));
            juce::MemoryBlock state;p.getStateInformation(state);Processor restored;restored.setStateInformation(state.getData(),int(state.getSize()));
            check(restored.requestedStereo()&&restored.requestedOversampling()==cap,"mode and oversampling cap recall");
            p.requestOversampling(cap==8?2:8);check(p.qualityPending()&&p.activeFactor()==cap,"quality request pending before processing");
        }
    }
    {
        const auto wav=testWav();juce::String err;
        Processor a;a.requestEconomy(true);a.requestStereo(true);check(a.setBusesLayout(layout(true,true)),"external IR test uses stereo bus");
        check(a.loadIR(wav,err),"valid external cabinet loads");
        juce::MemoryBlock state;a.getStateInformation(state);
        check(wav.deleteFile(),"original IR file removed");
        Processor b;check(b.setBusesLayout(layout(true,true)),"restored external IR stereo layout");b.setStateInformation(state.getData(),static_cast<int>(state.getSize()));
        check(a.irName()==b.irName()&&b.irName()!="Built-in 4x12","embedded IR restores without original file");
        a.prepareToPlay(fs,block);b.prepareToPlay(fs,block);
        juce::AudioBuffer<float> x(2,block),y(2,block);
        bool same=true;
        for(int i=0;i<64;++i){input(x,i*block,true);y.copyFrom(0,0,x,0,0,block);y.copyFrom(1,0,x,1,0,block);a.processBlock(x,midi);b.processBlock(y,midi);same&=equal(x,y);}
        check(same&&finite(x)&&x.getMagnitude(0,block)>0.f,"restored stereo IR audio bit-identical");
        a.clearIR();
        bool okay=true;
        for(int i=0;i<24;++i){input(x,i*block,true);a.processBlock(x,midi);okay &= finite(x);}
        check(okay&&a.irName()=="Built-in 4x12","live cabinet switch with crossfade");
        check(!a.loadIR(wav,err)&&a.irName()=="Built-in 4x12","invalid IR leaves cabinet unchanged");
    }
    {
        Processor p,q;
        p.requestOversampling(4);p.requestEco(true);p.requestStereo(true);
        check(p.setBusesLayout(layout(true,true)),"Eco stereo bus accepted");
        p.prepareToPlay(fs,block);
        check(p.ecoIsActive()&&p.activeAmpCount()==2&&p.activeFactor()==4,"Eco stereo starts in requested configuration");
        juce::AudioBuffer<float> b(2,block);
        Processor l,r;
        for(auto* mono:{&l,&r}) { mono->requestOversampling(4);mono->requestEco(true);mono->prepareToPlay(fs,block); }
        juce::AudioBuffer<float> lb(1,block),rb(1,block);bool lanes=true;double diff=0.;
        for(int i=0;i<32;++i){
            input(b,i*block,true);lb.copyFrom(0,0,b,0,0,block);rb.copyFrom(0,0,b,1,0,block);
            p.processBlock(b,midi);l.processBlock(lb,midi);r.processBlock(rb,midi);
            for(int j=0;j<block;++j) {
                lanes &= b.getSample(0,j)==lb.getSample(0,j)&&b.getSample(1,j)==rb.getSample(0,j);
                diff+=std::abs(b.getSample(0,j)-b.getSample(1,j));
            }
        }
        check(finite(b)&&lanes&&diff>1e-5,"4x Eco multirate stereo matches independent mono instances");
        juce::MemoryBlock saved;p.getStateInformation(saved);q.setStateInformation(saved.getData(),int(saved.getSize()));
        check(q.requestedEco()&&q.requestedStereo()&&q.requestedOversampling()==4,"Eco state recall");
        p.requestEco(false);
        check(p.ecoPending(),"Emulation request pending");
        p.setNonRealtime(true);input(b,block,true);p.processBlock(b,midi);
        check(!p.ecoPending()&&!p.ecoIsActive()&&finite(b),"offline Emulation activates before rendering");
        p.setNonRealtime(false);p.requestEco(true);
        auto start=std::chrono::steady_clock::now();
        for(int off=2*block;p.ecoPending()&&std::chrono::steady_clock::now()-start<std::chrono::seconds(30);off+=block)
        {
            input(b,off,true);p.processBlock(b,midi);
            if(!finite(b))check(false,"live Eco switch finite");
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
        check(p.ecoIsActive()&&!p.ecoPending(),"live Eco switch applied without reactivation");
    }
    {
        Processor p;check(p.setBusesLayout(layout(true,true)),"live switch stereo bus accepted");
        p.prepareToPlay(fs,block);
        const int latency=p.getLatencySamples();
        juce::AudioBuffer<float> b(2,block);
        int off=0;bool okay=true;
        const auto step=[&]{
            input(b,off,true);off+=block;
            p.processBlock(b,midi);
            okay &= finite(b)&&b.getMagnitude(0,block)<100.f&&p.getLatencySamples()==latency;
        };
        using Clock=std::chrono::steady_clock;
        auto waitFor=[&](int factor,bool stereo){
            const auto deadline=Clock::now()+std::chrono::seconds(15);
            auto next=Clock::now();
            std::vector<double> times;
            while((p.qualityPending()||p.stereoPending())&&Clock::now()<deadline)
            {
                auto t=Clock::now();step();
                times.push_back(std::chrono::duration<double,std::milli>(Clock::now()-t).count());
                next+=std::chrono::microseconds(1451);
                std::this_thread::sleep_until(next);
            }
            if(!times.empty()){
                std::sort(times.begin(),times.end());
                int misses=0;for(auto v:times)misses+=v>1000.*block/fs;
                std::printf("LIVE transition -> %dx %s: callbacks %zu, p99 %.3f ms max %.3f ms misses %d\n",
                    factor,stereo?"S":"M",times.size(),times[(times.size()-1)*99/100],times.back(),misses);
            }
            for(int i=0;i<80;++i) step();
            return !p.configurationFailed()&&!p.qualityPending()&&!p.stereoPending()&&
                p.activeFactor()==factor&&p.stereoIsActive()==stereo&&okay;
        };
        for(int i=0;i<80;++i)step();
        p.requestOversampling(2);p.requestStereo(true);
        check(waitFor(2,true),"live 4x mono -> 2x stereo without reactivation; constant latency");
        double diff=0.;for(int i=0;i<block;++i)diff+=std::abs(b.getSample(0,i)-b.getSample(1,i));
        check(diff>1e-5,"live stereo retains independent input signals");
        p.requestOversampling(8);
        check(waitFor(8,true),"live stereo -> 8x reference without reactivation");
        p.requestStereo(false);p.requestOversampling(2);p.requestOversampling(8);p.requestOversampling(4);
        const auto wav=testWav();juce::String err;
        check(p.loadIR(wav,err),"IR change while mode changes pending");wav.deleteFile();
        check(waitFor(4,false),"superseded mode requests settle to latest selection");
        bool dup=true;for(int i=0;i<block;++i)dup &= b.getSample(0,i)==b.getSample(1,i);
        check(dup&&p.irName()!="Built-in 4x12","live mono duplicates output and retains latest IR");
        p.requestOversampling(8);p.requestStereo(true);
        p.setNonRealtime(true);step();
        check(!p.qualityPending()&&!p.stereoPending()&&p.activeFactor()==8&&p.stereoIsActive()&&okay,
            "offline render applies latest quality and stereo before first block");
        p.setNonRealtime(false);
        p.requestOversampling(2);p.requestStereo(false);
        check(waitFor(2,false),"live switch after offline render");
    }
    {
        // Wall-clock callback measurement, not a hard-realtime guarantee.
        using Clock=std::chrono::steady_clock;
        for(bool eco:{false,true})for(int cap:{2,4,8})for(bool stereo:{false,true})
        {
            Processor p;check(p.setBusesLayout(layout(true,true)),"deadline test stereo layout");
            p.requestEco(eco);
            p.requestOversampling(cap);p.requestStereo(stereo);p.prepareToPlay(fs,512);
            bool okay=true;
            for(int n:{64,128,256,512})
            {
                juce::AudioBuffer<float> b(2,n);std::vector<double> times;
                const int blocks=static_cast<int>(fs*.75/n);
                const double deadline=1000.*n/fs;
                int off=0;
                for(int i=0;i<16;++i){input(b,off,true);off+=n;p.processBlock(b,midi);}
                for(int i=0;i<blocks;++i)
                {
                    input(b,off,true);off+=n;auto t=Clock::now();p.processBlock(b,midi);
                    times.push_back(std::chrono::duration<double,std::milli>(Clock::now()-t).count());
                    okay &= finite(b);
                }
                std::sort(times.begin(),times.end());
                double total=0.;int misses=0;for(auto v:times){total+=v;misses+=v>deadline;}
                std::printf("DEADLINE %s %dx %s N=%d period=%.3f ms avg=%.3f p99=%.3f max=%.3f misses=%d/%d\n",
                    eco?"Eco":"Emulation",cap,stereo?"stereo":"mono",n,deadline,total/times.size(),times[(times.size()-1)*99/100],times.back(),misses,blocks);
                std::fflush(stdout);
            }
            check(okay,"deadline measurement output finite");
        }
    }
    std::printf("Integration: %d PASS\n",passed);
    return 0;
}
