#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <memory>
#include <mutex>
#include <vector>
#include <thread>
#include <condition_variable>
#include <cstdint>
#include "Parameters.h"
#include "IdlePolicy.h"
#include "dsp/AmpSim.h"
#include "dsp/CabMatch.h"
#include "dsp/InputGate.h"

namespace dyst
{
class Processor final : public juce::AudioProcessor
{
public:
    Processor();
    ~Processor() override;
    const juce::String getName() const override { return "125A Dystorator"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return tailSeconds.load(); }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Default"; }
    void changeProgramName(int, const juce::String&) override {}
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void prepareToPlay(double, int) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;
    // Non-automatable request; settling happens on the preparation worker.
    void requestOversampling(int cap) noexcept;
    int requestedOversampling() const noexcept { return qualityCap.load(); }
    void requestEconomy(bool b) noexcept { requestOversampling(b?4:8); }
    bool requestedEconomy() const noexcept { return requestedOversampling()==4; }
    void requestEco(bool b) noexcept;
    bool requestedEco() const noexcept { return eco.load(); }
    bool ecoIsActive() const noexcept { return activeEco.load(); }
    bool ecoPending() const noexcept { return requestedEco()!=ecoIsActive(); }
    bool modelPending() const noexcept { return qualityPending()||stereoPending()||ecoPending(); }
    void requestStereo(bool b) noexcept;
    bool requestedStereo() const noexcept { return stereo.load(); }
    bool stereoIsActive() const noexcept { return channelCount.load()==2; }
    int activeAmpCount() const noexcept { return channelCount.load(); }
    bool stereoPending() const noexcept { return activeStereoRequest.load()!=stereo.load(); }
    int activeFactor() const noexcept { return factor.load(); }
    bool isAmpIdle() const noexcept { return ampIdle.load(); }
    bool qualityPending() const noexcept { return appliedCap.load()!=qualityCap.load(); }
    bool configurationFailed() const noexcept { return switchError.load(); }
    bool loadIR(const juce::File&, juce::String& error);
    void clearIR();
    juce::String irName() const;
    float takeInputPeak() noexcept { return inputPeak.exchange(0.f); }
    float takeOutputPeak() noexcept { return outputPeak.exchange(0.f); }

private:
    struct Params
    {
        std::atomic<float>* inGain{}, * gateOn{}, * gateThresh{}, * gateRelease{};
        std::atomic<float>* boostOn{}, * boostDrive{}, * boostTone{}, * boostLevel{}, * boostAttack{}, * boostModel{};
        std::atomic<float>* channel{}, * bright{}, * crunch{}, * noise{}, * tubes{}, * gain{}, * bass{}, * mid{}, * treble{}, * presence{}, * resonance{}, * master{}, * volume{};
        std::atomic<float>* cabOn{}, * outGain{};
    } p;
    struct Channel
    {
        vamp::AmpSim amp;
        vamp::InputGate gate;
        juce::dsp::Gain<float> input, output;
        IdlePolicy idle;
        vamp::AmpSim::Settings previous;
        bool haveSettings=false;
        bool gateWasOn = false;
        float lastInput = 0.f;
        std::vector<float> compensation;
        size_t delayIndex=0;
        void prepare(double, int, vamp::AmpQuality, int hostLatency, bool eco);
        void compensate(float*,int) noexcept;
        void pre(float*, int, float, bool, float, float);
        void post(float*, int, float);
        void processAmp(float*, int, const vamp::AmpSim::Settings&);
    };
    struct IR
    {
        juce::String name;
        double rate = 0.;
        std::vector<float> samples; // loudness-matched mono, original rate
    };
    struct Cabinet
    {
        explicit Cabinet(const IR&, double, int, int);
        void process(int channel, float*, int);
        std::array<std::unique_ptr<juce::dsp::Convolution>, 2> convolution;
        vamp::Biquad builtIn[2][5];
        Cabinet* next = nullptr;
        uint64_t revision=0;
    };
    struct Configuration
    {
        std::array<std::unique_ptr<Channel>,2> channels;
        std::unique_ptr<Cabinet> preparedCabinet;
        int cap=4, count=1, factor=0;
        bool wantStereo=false, wantEco=false;
        uint64_t epoch=0, irRev=0;
        Configuration* next=nullptr;
    };
    Configuration* current=nullptr;
    Configuration* staging=nullptr;
    std::atomic<Configuration*> readyConfig{nullptr}, retiredConfig{nullptr};
    std::atomic<uint64_t> requestEpoch{0}, irRevision{0};
    std::atomic<bool> stopWorker{false}, switchError{false};
    std::thread configWorker;
    std::mutex workerWaitMutex;
    std::condition_variable workerWake;
    enum class SwitchPhase { Stable, Out, In };
    SwitchPhase phase=SwitchPhase::Stable;
    int transitionSamples=1, transitionRemaining=0, hostLatency=0;
    void wakeConfigurationWorker() noexcept;
    void stopConfigurationWorker();
    void configurationLoop();
    std::unique_ptr<Configuration> makeConfiguration(double,int,int,int,bool,bool,int,const IR&,uint64_t,uint64_t);
    std::unique_ptr<Configuration> buildDesiredConfiguration();
    bool configurationMatches(const Configuration&) const noexcept;
    void retireConfiguration(Configuration*) noexcept;
    void collectRetiredConfigurations() noexcept;
    void cleanupConfigurations() noexcept;
    void applyConfiguration(Configuration*) noexcept;
    void maybeBeginTransition() noexcept;
    void finishTransitionChunk(int) noexcept;
    void activateOfflineRequest();
    std::atomic<bool> eco{false},activeEco{false};
    std::atomic<bool> stereo{false}, activeStereoRequest{false}, ampIdle{false};
    std::atomic<int> factor{0}, qualityCap{4}, appliedCap{4}, channelCount{0};
    std::atomic<double> tailSeconds{3.0};
    std::atomic<float> inputPeak{0.f}, outputPeak{0.f};
    // All IR decoding, FFT matching, construction, publication, and destruction
    // happen on control/host threads. The audio thread owns active/outgoing
    // and only exchanges pointers. There is no callback lock or allocation.
    mutable std::mutex control;
    IR desiredIR;
    double rate = 44100.;
    int blockLimit = 0, inputChannels = 0;
    Cabinet* active = nullptr;
    Cabinet* outgoing = nullptr;
    std::atomic<Cabinet*> pending{nullptr}, retired{nullptr};
    juce::AudioBuffer<float> cabScratch;
    int fadeSamples = 1, fadePos = 0;
    void retire(Cabinet*) noexcept;
    void collectRetired() noexcept;
    void cleanupCabinets() noexcept;
    void publishIR(IR);
    void beginCabinetChange() noexcept;
    static bool validIR(const IR&) noexcept;
    static void peak(std::atomic<float>&, const float*, int) noexcept;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Processor)
};
}
