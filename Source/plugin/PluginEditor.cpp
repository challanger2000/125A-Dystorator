#include "PluginEditor.h"

namespace dyst
{
namespace
{
const juce::Colour ink=juce::Colour(0xff17191b), steel=juce::Colour(0xff272b2e),
    mesh=juce::Colour(0xff1f2224), trim=juce::Colour(0xff41484d), text=juce::Colour(0xffe6e8e8),
    muted=juce::Colour(0xffa4adb1), copper=juce::Colour(0xffed8454);
juce::Font font(float size,bool bold=false) { return juce::Font(juce::FontOptions(size,bold?juce::Font::bold:juce::Font::plain)); }
void labelStyle(juce::Label& l,juce::Colour c=muted,float size=12.f)
{
    l.setColour(juce::Label::textColourId,c); l.setFont(font(size,true));
    l.setJustificationType(juce::Justification::centred);
}
}
FaceplateLook::FaceplateLook()
{
    setColour(juce::Slider::textBoxTextColourId,text);
    setColour(juce::Slider::textBoxBackgroundColourId,ink);
    setColour(juce::Slider::textBoxOutlineColourId,trim);
    setColour(juce::Slider::textBoxHighlightColourId,copper.withAlpha(.4f));
    setColour(juce::ComboBox::backgroundColourId,juce::Colour(0xff141719));
    setColour(juce::ComboBox::textColourId,text); setColour(juce::ComboBox::outlineColourId,trim);
    setColour(juce::ComboBox::arrowColourId,copper);
    setColour(juce::PopupMenu::backgroundColourId,steel); setColour(juce::PopupMenu::textColourId,text);
    setColour(juce::PopupMenu::highlightedBackgroundColourId,juce::Colour(0xff5d3828));
    setColour(juce::ToggleButton::textColourId,text); setColour(juce::ToggleButton::tickColourId,copper);
    setColour(juce::TextButton::buttonColourId,juce::Colour(0xff3a4247));
    setColour(juce::TextButton::buttonOnColourId,copper.darker(.5f));
    setColour(juce::TextButton::textColourOffId,text);setColour(juce::TextButton::textColourOnId,text);
}
void FaceplateLook::drawRotarySlider(juce::Graphics& g,int x,int y,int w,int h,float pos,float lo,float hi,juce::Slider&)
{
    auto r=juce::Rectangle<float>(static_cast<float>(x),static_cast<float>(y),static_cast<float>(w),static_cast<float>(h)).reduced(5.f);
    auto centre=r.getCentre(); const float radius=std::min(r.getWidth(),r.getHeight())*.5f;
    if(radius<6.f)return;
    const float a=lo+pos*(hi-lo);
    juce::Path arc; arc.addCentredArc(centre.x,centre.y,radius-1.f,radius-1.f,0.f,lo,hi,true);
    g.setColour(trim);g.strokePath(arc,juce::PathStrokeType(2.5f,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
    if(pos>0.f)
    {
        juce::Path active;active.addCentredArc(centre.x,centre.y,radius-1.f,radius-1.f,0.f,lo,a,true);
        g.setColour(copper);g.strokePath(active,juce::PathStrokeType(2.5f,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
    }
    const float knobR=radius-7.f;
    if(knobR<=0.f)return;
    auto body=juce::Rectangle<float>(knobR*2,knobR*2).withCentre(centre);
    g.setColour(juce::Colours::black.withAlpha(.6f));g.fillEllipse(body.translated(0.f,2.f));
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff5b6266),body.getX(),body.getY(),juce::Colour(0xff222629),body.getRight(),body.getBottom(),false));
    g.fillEllipse(body);g.setColour(juce::Colour(0xff798084));g.drawEllipse(body,1.f);
    auto inner=body.reduced(3.5f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff33393d),inner.getX(),inner.getY(),juce::Colour(0xff16191b),inner.getRight(),inner.getBottom(),false));
    g.fillEllipse(inner);
    const auto p1=centre.getPointOnCircumference(knobR*.38f,a),p2=centre.getPointOnCircumference(knobR*.83f,a);
    g.setColour(text);g.drawLine({p1,p2},2.4f);
}
Editor::Editor(Processor& p):AudioProcessorEditor(p),processor(p)
{
    setLookAndFeel(&look);
    // Amp strip: 0..7; input 8..10; pedal 11..14; output 15.
    addDial(ids::ampGain,"GAIN"); addDial(ids::bass,"BASS"); addDial(ids::mid,"MID"); addDial(ids::treble,"TREBLE");
    addDial(ids::presence,"PRESENCE"); addDial(ids::resonance,"RESONANCE");addDial(ids::master,"MASTER");addDial(ids::ampVolume,"LEVEL");
    addDial(ids::inGain,"INPUT");addDial(ids::inGateThresh,"THRESHOLD");addDial(ids::inGateRelease,"RELEASE");
    addDial(ids::boostDrive,"DRIVE");addDial(ids::boostTone,"TONE");addDial(ids::boostAttack,"ATTACK");addDial(ids::boostLevel,"LEVEL");
    addDial(ids::outGain,"OUTPUT");
    addSwitch(ids::ampBright,"Bright");addSwitch(ids::ampCrunch,"Crunch");addSwitch(ids::ampNoise,"Tube noise");
    addSwitch(ids::inGateOn,"Gate");addSwitch(ids::boostOn,"Boost");addSwitch(ids::cabOn,"Cabinet");
    addChoice(ids::channel,{"Clean","Blue","Red"});
    addChoice(ids::tubeSet,{"Stock tubes","Tube set A","Tube set B","Tube set C","Tube set D","Tube set E"});
    addChoice(ids::boostModel,{"Precision Drive","TS9"});
    quality.addItem("Draft 2x",2);quality.addItem("Standard 4x",4);quality.addItem("Reference 8x",8);
    quality.setSelectedId(processor.requestedOversampling(),juce::dontSendNotification);
    quality.onChange=[this]{processor.requestOversampling(quality.getSelectedId());timerCallback();};
    quality.setTooltip("Maximum oversampling. Low settings are for drafting; Reference preserves the original rate. Switches during playback after background preparation.");
    addAndMakeVisible(mono);addAndMakeVisible(stereo);
    addAndMakeVisible(emulation);addAndMakeVisible(eco);
    emulation.onClick=[this]{processor.requestEco(false);timerCallback();};
    eco.onClick=[this]{processor.requestEco(true);timerCallback();};
    emulation.setTooltip("Original fully detailed circuit computations.");
    eco.setTooltip("Faster approximated circuit computations; same components and controls.");
    mono.onClick=[this]{processor.requestStereo(false);timerCallback();};
    stereo.onClick=[this]{processor.requestStereo(true);timerCallback();};
    mono.setTooltip("One amp; averages L/R on a stereo input bus. Switches during playback.");
    stereo.setTooltip("Independent left/right amps on a stereo input bus. Switches during playback.");
    addAndMakeVisible(quality);
    for(auto* l:{&qualityStatus,&irLabel,&errorLabel}) {labelStyle(*l,text);addAndMakeVisible(*l);}
    irLabel.setJustificationType(juce::Justification::centredLeft);
    errorLabel.setColour(juce::Label::textColourId,copper);
    errorLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(load);addAndMakeVisible(builtIn);
    load.onClick=[this]{selectIR();};builtIn.onClick=[this]{processor.clearIR();errorLabel.setText({},juce::dontSendNotification);timerCallback();};
    setSize(950,490);
    setResizable(false,false);
    timerCallback();
    startTimerHz(25);
}
Editor::~Editor(){stopTimer();chooser.reset();setLookAndFeel(nullptr);}
void Editor::addDial(const char* id,const char* name)
{
    auto d=std::make_unique<Dial>();
    d->label.setText(name,juce::dontSendNotification);labelStyle(d->label);
    d->slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    d->slider.setRotaryParameters(juce::MathConstants<float>::pi*1.25f,juce::MathConstants<float>::pi*2.75f,true);
    d->slider.setTextBoxStyle(juce::Slider::TextBoxBelow,false,64,19);
    d->slider.setTitle(name);
    if(auto* param=processor.parameters.getParameter(id))
    {
        // APVTS maps both the original nonlinear control range and display units.
        d->attachment=std::make_unique<State::SliderAttachment>(processor.parameters,id,d->slider);
        d->slider.setDoubleClickReturnValue(true,param->convertFrom0to1(param->getDefaultValue()));
    }
    addAndMakeVisible(d->label);addAndMakeVisible(d->slider);knobs.push_back(std::move(d));
}
void Editor::addSwitch(const char* id,const char* name)
{
    auto t=std::make_unique<Toggle>(); t->button.setButtonText(name);addAndMakeVisible(t->button);
    t->attachment=std::make_unique<State::ButtonAttachment>(processor.parameters,id,t->button);switches.push_back(std::move(t));
}
void Editor::addChoice(const char* id,const juce::StringArray& names)
{
    auto c=std::make_unique<Choice>(); c->box.addItemList(names,1);addAndMakeVisible(c->box);
    c->attachment=std::make_unique<State::ComboBoxAttachment>(processor.parameters,id,c->box);choices.push_back(std::move(c));
}
void Editor::placeDial(int k,juce::Rectangle<int> r)
{
    knobs[k]->label.setBounds(r.removeFromTop(19));knobs[k]->slider.setBounds(r.reduced(1,0));
}
void Editor::resized()
{
    mono.setBounds(451,19,76,30);stereo.setBounds(531,19,76,30);
    emulation.setBounds(451,52,98,20);eco.setBounds(553,52,54,20);
    quality.setBounds(698,19,126,30);qualityStatus.setBounds(827,8,107,56);
    choices[0]->box.setBounds(34,107,116,29);choices[1]->box.setBounds(160,107,128,29);
    switches[0]->button.setBounds(306,107,88,29);switches[1]->button.setBounds(397,107,94,29);
    switches[2]->button.setBounds(494,107,116,29);
    for(int k=0;k<8;++k) placeDial(k,{27+k*112,151,108,119});
    switches[3]->button.setBounds(32,311,108,25);
    for(int k=0;k<3;++k) placeDial(8+k,{24+k*80,339,79,115});
    switches[4]->button.setBounds(274,311,83,25);choices[2]->box.setBounds(365,310,175,27);
    for(int k=0;k<4;++k) placeDial(11+k,{265+k*79,339,79,115});
    switches[5]->button.setBounds(596,311,102,25);
    irLabel.setBounds(592,341,216,25);load.setBounds(595,374,103,30);builtIn.setBounds(703,374,102,30);
    errorLabel.setBounds(592,407,216,39);
    placeDial(15,{836,322,92,118});
}
void Editor::meter(juce::Graphics& g,juce::Rectangle<int> r,float gain,const juce::String& name)
{
    const float db=juce::Decibels::gainToDecibels(gain,-72.f);
    g.setFont(font(10.f,true));g.setColour(muted);g.drawText(name,r.removeFromLeft(27),juce::Justification::centredLeft);
    auto m=r.removeFromLeft(r.getWidth()-46).reduced(1,4);
    g.setColour(ink);g.fillRoundedRectangle(m.toFloat(),3.f);
    const float norm=juce::jlimit(0.f,1.f,(db+60.f)/60.f);
    auto fill=m.toFloat().withWidth(m.getWidth()*norm);
    g.setColour(db>-.2f?juce::Colour(0xfff15e50):copper);g.fillRoundedRectangle(fill,3.f);
    g.setColour(muted);g.drawText(db<=-72.f?"-inf":juce::String(db,1)+" dB",r,juce::Justification::centredRight);
}
void Editor::paint(juce::Graphics& g)
{
    g.fillAll(ink);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff303538),0.f,0.f,ink,0.f,490.f,false));
    g.fillRect(getLocalBounds());
    g.setColour(copper);g.fillRect(0,0,950,3);
    g.setColour(text);g.setFont(font(28.f,true));g.drawText("125A  DYSTORATOR",22,13,440,40,juce::Justification::centredLeft);
    g.setColour(muted);g.setFont(font(12.f,true));g.drawText("HIGH GAIN AMPLIFIER",24,49,330,18,juce::Justification::centredLeft);
    g.setFont(font(11.f,true));g.drawText("QUALITY",630,18,64,31,juce::Justification::centredRight);
    auto panel=[&](juce::Rectangle<int> r,const juce::String& title)
    {
        g.setColour(mesh);g.fillRoundedRectangle(r.toFloat(),5.f);
        g.setColour(trim);g.drawRoundedRectangle(r.toFloat().reduced(.5f),5.f,1.f);
        g.setColour(copper);g.fillRect(r.getX()+13,r.getY()+12,3,13);
        g.setFont(font(13.f,true));g.setColour(text);g.drawText(title,r.getX()+24,r.getY()+7,r.getWidth()-33,22,juce::Justification::centredLeft);
    };
    panel({18,76,914,203},"AMPLIFIER");
    g.setColour(trim);g.drawHorizontalLine(143,31.f,918.f);
    panel({18,290,244,170},"INPUT / GATE");panel({267,290,317,170},"OVERDRIVE");panel({589,290,343,170},"CABINET / OUTPUT");
    g.setColour(trim);g.drawVerticalLine(822,319.f,447.f);
    meter(g,{24,463,230,21},inputLevel,"IN");meter(g,{696,463,230,21},outputLevel,"OUT");
    g.setColour(muted);g.setFont(font(11.f));g.drawText("v0.1.6  |  Development build",320,464,310,20,juce::Justification::centred);
}
void Editor::timerCallback()
{
    inputLevel=std::max(processor.takeInputPeak(),inputLevel*.83f);
    outputLevel=std::max(processor.takeOutputPeak(),outputLevel*.83f);
    const auto desired=processor.requestedOversampling();
    mono.setToggleState(!processor.requestedStereo(),juce::dontSendNotification);
    stereo.setToggleState(processor.requestedStereo(),juce::dontSendNotification);
    if(quality.getSelectedId()!=desired)quality.setSelectedId(desired,juce::dontSendNotification);
    const int applied=processor.activeFactor();
    auto status=applied>0?"Active "+juce::String(applied)+"x":juce::String("Inactive");
    emulation.setToggleState(!processor.requestedEco(),juce::dontSendNotification);
    eco.setToggleState(processor.requestedEco(),juce::dontSendNotification);
    const bool pending=processor.modelPending();
    if(applied>0) { status+=processor.stereoIsActive()?" S":" M";status+=processor.ecoIsActive()?"\nEco":"\nEmulation"; }
    if(processor.configurationFailed())status+="\nSwitch failed";
    else if(pending)status+="\nSwitching";
    else if(processor.isAmpIdle())status+="\nIdle";
    else if(applied>0 && processor.requestedStereo()&&!processor.stereoIsActive())status+="\nMono bus";
    qualityStatus.setText(status,juce::dontSendNotification);
    qualityStatus.setColour(juce::Label::textColourId,pending?copper:muted);
    irLabel.setText(processor.irName(),juce::dontSendNotification);
    repaint();
}
void Editor::selectIR()
{
    chooser=std::make_unique<juce::FileChooser>("Choose cabinet impulse response",juce::File{},"*.wav;*.aif;*.aiff");
    auto safe=juce::Component::SafePointer<Editor>(this);
    chooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,
        [safe](const juce::FileChooser& f)
        {
            if(auto* self=safe.getComponent())
            {
                if(f.getResult().existsAsFile())
                {
                    juce::String error; self->processor.loadIR(f.getResult(),error);
                    self->errorLabel.setText(error,juce::dontSendNotification);self->timerCallback();
                }
            }
        });
}
}
