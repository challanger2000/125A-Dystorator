#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <memory>
#include <mutex>
#include <vector>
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
    // User choice, NOT an automatable parameter. Applying takes place on the
    // next host activation so settling and latency changes stay off audio.
    void requestOversampling(int cap) noexcept { if(cap==1||cap==2||cap==4||cap==8) qualityCap.store(cap); }
    int requestedOversampling() const noexcept { return qualityCap.load(); }
    void requestEconomy(bool b) noexcept { requestOversampling(b?4:8); }
    bool requestedEconomy() const noexcept { return requestedOversampling()==4; }
    void requestStereo(bool b) noexcept { stereo.store(b); }
    bool requestedStereo() const noexcept { return stereo.load(); }
    bool stereoIsActive() const noexcept { return channelCount.load()==2; }
    int activeAmpCount() const noexcept { return channelCount.load(); }
    bool stereoPending() const noexcept { return activeStereoRequest.load()!=stereo.load(); }
    int activeFactor() const noexcept { return factor.load(); }
    bool isAmpIdle() const noexcept { return ampIdle.load(); }
    bool qualityPending() const noexcept { return appliedCap.load()!=qualityCap.load(); }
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
        void prepare(double, int, vamp::AmpQuality);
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
    };
    std::array<std::unique_ptr<Channel>,2> channels;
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
    int blockLimit = 0, nChannels = 0, inputChannels = 0;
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
