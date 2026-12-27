#pragma once
#include "PluginProcessor.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>
#include <array>

namespace dyst
{
class FaceplateLook final : public juce::LookAndFeel_V4
{
public:
    FaceplateLook();
    void drawRotarySlider(juce::Graphics&,int,int,int,int,float,float,float,juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&,juce::Button&,const juce::Colour&,bool,bool) override;
    void drawButtonText(juce::Graphics&,juce::TextButton&,bool,bool) override;
    void drawToggleButton(juce::Graphics&,juce::ToggleButton&,bool,bool) override;
    void drawComboBox(juce::Graphics&,int,int,bool,int,int,int,int,juce::ComboBox&) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    juce::Slider::SliderLayout getSliderLayout(juce::Slider&) override;
    juce::Label* createSliderTextBox(juce::Slider&) override;
    bool hasRenderedKnobs() const;
    void setStudio(bool);
    bool isStudio() const { return studio; }
private:
    std::array<juce::Image,121> knobFrames, studioFrames;
    bool studio=true;
};
class Editor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Editor(Processor&);
    ~Editor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    void setStudioStyle(bool, bool savePreference=false);
    bool isStudioStyle() const { return look.isStudio(); }
private:
    using State=juce::AudioProcessorValueTreeState;
    struct Dial
    {
        juce::Label label;
        juce::Slider slider;
        std::unique_ptr<State::SliderAttachment> attachment;
    };
    struct Toggle
    {
        juce::ToggleButton button;
        std::unique_ptr<State::ButtonAttachment> attachment;
    };
    struct Choice
    {
        juce::ComboBox box;
        std::unique_ptr<State::ComboBoxAttachment> attachment;
    };
    Processor& processor;
    FaceplateLook look;
    juce::Image chassis, studioChassis;
    juce::TextButton styleButton{"DYSTOPIA VIEW"};
    juce::TooltipWindow tooltip{this,600};
    std::vector<std::unique_ptr<Dial>> knobs;
    std::vector<std::unique_ptr<Toggle>> switches;
    std::vector<std::unique_ptr<Choice>> choices;
    juce::ComboBox quality;
    juce::TextButton clean{"CLEAN"},blue{"BLUE"},red{"RED"};
    juce::TextButton mono{"MONO"}, stereo{"STEREO"}, emulation{"EMULATION"}, eco{"ECO"};
    juce::Label qualityStatus, irLabel, errorLabel;
    juce::TextButton load{"LOAD IR"}, builtIn{"BUILT-IN"};
    std::unique_ptr<juce::FileChooser> chooser;
    float inputLevel=0.f, outputLevel=0.f;
    void addDial(const char*, const char*);
    void addSwitch(const char*, const char*);
    void addChoice(const char*, const juce::StringArray&);
    void placeDial(int,juce::Rectangle<int>);
    void timerCallback() override;
    void selectIR();
    void selectChannel(int);
    void meter(juce::Graphics&,juce::Rectangle<int>,float,const juce::String&);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Editor)
};
}
