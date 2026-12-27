#include "PluginEditor.h"
#include "DystoratorArtwork.h"

namespace dyst
{
namespace
{
constexpr int editorWidth=1000,editorHeight=668;
const juce::Colour black(0xff060708),edge(0xff626568),ivory(0xffeee9d9),muted(0xffada99f),redLight(0xffee301d);
juce::Font font(float size,bool bold=false)
{
    return juce::Font(juce::FontOptions("Arial Narrow",size,bold?juce::Font::bold:juce::Font::plain));
}
void labelStyle(juce::Label& l,juce::Colour c=ivory,float size=11.f)
{
    l.setColour(juce::Label::textColourId,c);l.setFont(font(size,true));
    l.setJustificationType(juce::Justification::centred);l.setBorderSize(juce::BorderSize<int>(0));
}
void jewel(juce::Graphics& g,juce::Point<float> c,bool on,bool enabled=true)
{
    g.setColour(juce::Colours::black);g.fillEllipse(c.x-5.f,c.y-5.f,10.f,10.f);
    g.setColour(edge.withAlpha(.65f));g.drawEllipse(c.x-5.f,c.y-5.f,10.f,10.f,.8f);
    if(on && enabled)
    {
        g.setColour(redLight.withAlpha(.18f));g.fillEllipse(c.x-8.f,c.y-8.f,16.f,16.f);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xffffb38c),c.x-1.f,c.y-1.6f,
                                              redLight.darker(.5f),c.x+4.f,c.y+4.f,true));
    }
    else g.setColour(juce::Colour(enabled?0xff3d1110:0xff201a19));
    g.fillEllipse(c.x-3.5f,c.y-3.5f,7.f,7.f);
    if(on && enabled){g.setColour(juce::Colour(0xffffe8be));g.fillEllipse(c.x-1.6f,c.y-2.2f,2.4f,2.4f);}
}
void buttonBody(juce::Graphics& g,juce::Rectangle<float> r,bool on,bool over,bool down)
{
    g.setColour(juce::Colours::black.withAlpha(.8f));g.fillRoundedRectangle(r.translated(0.f,1.f),2.f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(over?0xff343637:0xff222425),r.getX(),r.getY(),
                                          juce::Colour(down?0xff080909:0xff101112),r.getX(),r.getBottom(),false));
    g.fillRoundedRectangle(r,2.f);
    g.setColour(on?redLight.withAlpha(.72f):edge.withAlpha(over?.9f:.55f));
    g.drawRoundedRectangle(r.reduced(.5f),2.f,.8f);
    g.setColour(juce::Colours::white.withAlpha(down?.03f:.13f));
    g.drawHorizontalLine(juce::roundToInt(r.getY()+2.f),r.getX()+3.f,r.getRight()-3.f);
}
}

FaceplateLook::FaceplateLook()
{
    setColour(juce::Slider::textBoxTextColourId,ivory);
    setColour(juce::Slider::textBoxBackgroundColourId,juce::Colours::transparentBlack);
    setColour(juce::Slider::textBoxOutlineColourId,juce::Colours::transparentBlack);
    setColour(juce::Slider::textBoxHighlightColourId,redLight.withAlpha(.35f));
    setColour(juce::ComboBox::backgroundColourId,black);setColour(juce::ComboBox::textColourId,ivory);
    setColour(juce::ComboBox::outlineColourId,edge);setColour(juce::ComboBox::arrowColourId,muted);
    setColour(juce::PopupMenu::backgroundColourId,juce::Colour(0xff101112));
    setColour(juce::PopupMenu::textColourId,ivory);
    setColour(juce::PopupMenu::highlightedBackgroundColourId,juce::Colour(0xff45120f));
    setColour(juce::PopupMenu::highlightedTextColourId,ivory);
    setColour(juce::ToggleButton::textColourId,ivory);
    setColour(juce::TextButton::textColourOffId,ivory);setColour(juce::TextButton::textColourOnId,ivory);
    setColour(juce::TooltipWindow::backgroundColourId,juce::Colour(0xff151617));
    setColour(juce::TooltipWindow::textColourId,ivory);setColour(juce::TooltipWindow::outlineColourId,edge);
}
void FaceplateLook::drawRotarySlider(juce::Graphics& g,int x,int y,int w,int h,
                                    float pos,float lo,float hi,juce::Slider& slider)
{
    const auto c=juce::Point<float>(x+w*.5f,y+h*.5f);
    const float outer=std::min(w,h)*.5f-6.f;
    if(outer<12.f)return;
    const bool small=w<90,enabled=slider.isEnabled();
    const float radius=outer*.81f,angle=lo+pos*(hi-lo);
    const auto print=enabled?ivory:muted.withAlpha(.35f);
    g.setFont(font(small?8.f:9.f,true));
    for(int k=0;k<=10;++k)
    {
        if(small && (k==0 || k==10))continue;
        const float a=lo+(hi-lo)*(float(k)*.1f);
        const bool major=k%5==0;
        const auto p1=c.getPointOnCircumference(outer*.80f,a),p2=c.getPointOnCircumference(outer*.89f,a);
        g.setColour(print.withMultipliedAlpha(major?1.f:.65f));g.drawLine({p1,p2},major?1.1f:.7f);
        if(!small || major)
        {
            const auto t=c.getPointOnCircumference(outer*1.04f,a);
            juce::String value(k);
            if(slider.getMinimum()!=0.0 || slider.getMaximum()!=10.0)
            {
                if(!major)continue;
                value=juce::String(juce::roundToInt(slider.proportionOfLengthToValue(k*.1)));
            }
            g.drawText(value,juce::Rectangle<float>(22.f,11.f).withCentre(t),juce::Justification::centred,false);
        }
    }
    const auto skirt=juce::Rectangle<float>(radius*1.78f,radius*1.78f).withCentre(c);
    g.setColour(juce::Colours::black.withAlpha(.9f));g.fillEllipse(skirt.expanded(2.f).translated(0.f,2.f));
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff434546),skirt.getX(),skirt.getY(),
                                          black,skirt.getRight(),skirt.getBottom(),false));
    g.fillEllipse(skirt);g.setColour(edge.withAlpha(.6f));g.drawEllipse(skirt,.8f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff1d1e1e),c.x-radius*.5f,c.y-radius*.5f,
                                          juce::Colour(0xff080909),c.x+radius*.5f,c.y+radius*.5f,false));
    g.fillEllipse(skirt.reduced(2.f));
    // Native chickenhead geometry: actual parameter position, no baked-in knobs.
    juce::Path handle;handle.startNewSubPath(0.f,-radius);
    handle.cubicTo(radius*.11f,-radius*.99f,radius*.20f,-radius*.66f,radius*.29f,-radius*.40f);
    handle.cubicTo(radius*.58f,-radius*.08f,radius*.60f,radius*.30f,radius*.40f,radius*.59f);
    handle.cubicTo(radius*.26f,radius*.76f,-radius*.26f,radius*.76f,-radius*.40f,radius*.59f);
    handle.cubicTo(-radius*.60f,radius*.30f,-radius*.58f,-radius*.08f,-radius*.29f,-radius*.40f);
    handle.cubicTo(-radius*.20f,-radius*.66f,-radius*.11f,-radius*.99f,0.f,-radius);
    handle.closeSubPath();
    const auto rotation=juce::AffineTransform::rotation(angle).translated(c.x,c.y);
    auto shadow=handle;shadow.applyTransform(rotation.translated(1.3f,2.4f));
    g.setColour(juce::Colours::black.withAlpha(.9f));g.fillPath(shadow);handle.applyTransform(rotation);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff484a49),c.x-radius,c.y-radius,
                                          juce::Colour(0xff080909),c.x+radius*.5f,c.y+radius,false));
    g.fillPath(handle);g.setColour(juce::Colour(0xff747570).withAlpha(enabled?.75f:.3f));
    g.strokePath(handle,juce::PathStrokeType(.8f));
    juce::Path inset;inset.startNewSubPath(-radius*.07f,-radius*.72f);
    inset.lineTo(-radius*.32f,radius*.51f);inset.quadraticTo(0.f,radius*.67f,radius*.30f,radius*.48f);
    inset.lineTo(radius*.04f,-radius*.75f);inset.closeSubPath();inset.applyTransform(rotation);
    g.setColour(juce::Colours::black.withAlpha(.32f));g.fillPath(inset);
    const auto a=c.getPointOnCircumference(radius*.27f,angle),b=c.getPointOnCircumference(radius*.90f,angle);
    g.setColour(print);g.drawLine({a,b},small?1.6f:2.1f);
}
void FaceplateLook::drawButtonBackground(juce::Graphics& g,juce::Button& b,const juce::Colour&,bool over,bool down)
{
    buttonBody(g,b.getLocalBounds().toFloat().reduced(1.f),b.getToggleState(),over,down);
}
void FaceplateLook::drawButtonText(juce::Graphics& g,juce::TextButton& b,bool,bool)
{
    auto r=b.getLocalBounds().reduced(4,0);
    if(bool(b.getProperties().getWithDefault("jewel",false)))
    {
        jewel(g,{float(r.getX()+9),float(r.getCentreY())},b.getToggleState(),b.isEnabled());r.removeFromLeft(22);
    }
    g.setColour(b.isEnabled()?ivory:muted.withAlpha(.4f));g.setFont(font(11.f,true));
    g.drawFittedText(b.getButtonText(),r,juce::Justification::centred,1);
}
void FaceplateLook::drawToggleButton(juce::Graphics& g,juce::ToggleButton& b,bool over,bool down)
{
    buttonBody(g,b.getLocalBounds().toFloat().reduced(1.f),b.getToggleState(),over,down);
    jewel(g,{13.f,b.getHeight()*.5f},b.getToggleState(),b.isEnabled());
    g.setColour(b.isEnabled()?ivory:muted.withAlpha(.4f));g.setFont(font(10.5f,true));
    g.drawFittedText(b.getButtonText(),b.getLocalBounds().withTrimmedLeft(25).withTrimmedRight(5),
                    juce::Justification::centred,1);
}
void FaceplateLook::drawComboBox(juce::Graphics& g,int w,int h,bool down,int,int,int,int,juce::ComboBox& b)
{
    buttonBody(g,juce::Rectangle<float>(float(w),float(h)).reduced(1.f),false,b.isMouseOver(),down);
    const float cx=w-12.f,cy=h*.5f;
    juce::Path p;p.startNewSubPath(cx-3.f,cy-2.f);p.lineTo(cx+3.f,cy-2.f);p.lineTo(cx,cy+2.f);p.closeSubPath();
    g.setColour(b.isEnabled()?ivory:muted.withAlpha(.4f));g.fillPath(p);
}
juce::Font FaceplateLook::getComboBoxFont(juce::ComboBox&){return font(11.5f,true);}
juce::Font FaceplateLook::getPopupMenuFont(){return font(13.f);}
juce::Slider::SliderLayout FaceplateLook::getSliderLayout(juce::Slider& slider)
{
    auto layout=juce::LookAndFeel_V4::getSliderLayout(slider);
    // The bottom of a 270-degree dial has room for the editable readout.
    // Compact utility knobs use that space instead of a second full row.
    if(slider.getWidth()<90)layout.sliderBounds=slider.getLocalBounds().withTrimmedBottom(3);
    return layout;
}

Editor::Editor(Processor& p):AudioProcessorEditor(p),processor(p)
{
    setOpaque(true);setLookAndFeel(&look);
    const auto source=juce::ImageCache::getFromMemory(dystart::DystopiaChassis_jpg,dystart::DystopiaChassis_jpgSize);
    jassert(source.isValid());chassis=source.rescaled(editorWidth,editorHeight,juce::Graphics::highResamplingQuality);
    addDial(ids::ampGain,"GAIN");addDial(ids::bass,"BASS");addDial(ids::mid,"MID");addDial(ids::treble,"TREBLE");
    addDial(ids::presence,"PRESENCE");addDial(ids::resonance,"RESONANCE");addDial(ids::master,"MASTER");addDial(ids::ampVolume,"LEVEL");
    addDial(ids::inGain,"INPUT");addDial(ids::inGateThresh,"THRESH");addDial(ids::inGateRelease,"RELEASE");
    addDial(ids::boostDrive,"DRIVE");addDial(ids::boostTone,"TONE");addDial(ids::boostAttack,"ATTACK");addDial(ids::boostLevel,"LEVEL");
    addDial(ids::outGain,"OUTPUT");
    addSwitch(ids::ampBright,"BRIGHT");addSwitch(ids::ampCrunch,"CRUNCH");addSwitch(ids::ampNoise,"TUBE NOISE");
    addSwitch(ids::inGateOn,"GATE");addSwitch(ids::boostOn,"BOOST");addSwitch(ids::cabOn,"CABINET");
    addChoice(ids::tubeSet,{"Stock tubes","Tube set A","Tube set B","Tube set C","Tube set D","Tube set E"});
    addChoice(ids::boostModel,{"Precision Drive","TS9"});
    for(auto* b:{&clean,&blue,&red,&mono,&stereo,&emulation,&eco})
    {addAndMakeVisible(*b);b->getProperties().set("jewel",true);}
    clean.setComponentID("channelClean");blue.setComponentID("channelBlue");red.setComponentID("channelRed");
    clean.onClick=[this]{selectChannel(0);};blue.onClick=[this]{selectChannel(1);};red.onClick=[this]{selectChannel(2);};
    mono.setComponentID("modeMono");stereo.setComponentID("modeStereo");
    emulation.setComponentID("modelEmulation");eco.setComponentID("modelEco");
    mono.onClick=[this]{processor.requestStereo(false);timerCallback();};
    stereo.onClick=[this]{processor.requestStereo(true);timerCallback();};
    emulation.onClick=[this]{processor.requestEco(false);timerCallback();};
    eco.onClick=[this]{processor.requestEco(true);timerCallback();};
    mono.setTooltip("One amp. Stereo input is averaged to mono. Applies after background preparation.");
    stereo.setTooltip("Independent left and right circuits on a stereo input bus. A mono input still uses one amp.");
    emulation.setTooltip("Original component-level amp calculation.");
    eco.setTooltip("Lower-cost circuit approximations. Independent of oversampling.");
    quality.setComponentID("quality");quality.addItem("Draft 2x",2);quality.addItem("Standard 4x",4);quality.addItem("Reference 8x",8);
    quality.setSelectedId(processor.requestedOversampling(),juce::dontSendNotification);
    quality.onChange=[this]{processor.requestOversampling(quality.getSelectedId());timerCallback();};
    quality.setTooltip("Maximum oversampling. 2x: Draft. 4x: Standard. 8x: Reference. Applies after background preparation.");
    addAndMakeVisible(quality);
    for(auto* l:{&qualityStatus,&irLabel,&errorLabel}){labelStyle(*l,muted,10.5f);addAndMakeVisible(*l);}
    qualityStatus.setJustificationType(juce::Justification::centredLeft);
    irLabel.setJustificationType(juce::Justification::centred);
    irLabel.setTooltip("Cabinet impulse response embedded in the project; built-in cabinet when no IR is loaded.");
    errorLabel.setColour(juce::Label::textColourId,redLight);errorLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(load);addAndMakeVisible(builtIn);load.setComponentID("loadIR");builtIn.setComponentID("builtInCabinet");
    load.onClick=[this]{selectIR();};
    builtIn.onClick=[this]{processor.clearIR();errorLabel.setText({},juce::dontSendNotification);timerCallback();};
    setSize(editorWidth,editorHeight);setResizable(false,false);timerCallback();startTimerHz(25);
}
Editor::~Editor(){stopTimer();chooser.reset();tooltip.setLookAndFeel(nullptr);setLookAndFeel(nullptr);}
void Editor::addDial(const char* id,const char* name)
{
    auto d=std::make_unique<Dial>();d->label.setText(name,juce::dontSendNotification);labelStyle(d->label,ivory,11.5f);
    d->slider.setComponentID(id);d->slider.setTitle(name);d->slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    d->slider.setRotaryParameters(juce::MathConstants<float>::pi*1.25f,juce::MathConstants<float>::pi*2.75f,true);
    d->slider.setTextBoxStyle(juce::Slider::TextBoxBelow,false,70,17);
    if(auto* param=processor.parameters.getParameter(id))
    {
        d->attachment=std::make_unique<State::SliderAttachment>(processor.parameters,id,d->slider);
        d->slider.setDoubleClickReturnValue(true,param->convertFrom0to1(param->getDefaultValue()));
        d->slider.setTooltip(param->getName(80)+". Drag or edit the value; double-click restores the default.");
    }
    addAndMakeVisible(d->label);addAndMakeVisible(d->slider);knobs.push_back(std::move(d));
}
void Editor::addSwitch(const char* id,const char* name)
{
    auto t=std::make_unique<Toggle>();t->button.setComponentID(id);t->button.setButtonText(name);addAndMakeVisible(t->button);
    t->attachment=std::make_unique<State::ButtonAttachment>(processor.parameters,id,t->button);switches.push_back(std::move(t));
}
void Editor::addChoice(const char* id,const juce::StringArray& names)
{
    auto c=std::make_unique<Choice>();c->box.setComponentID(id);c->box.addItemList(names,1);addAndMakeVisible(c->box);
    c->attachment=std::make_unique<State::ComboBoxAttachment>(processor.parameters,id,c->box);choices.push_back(std::move(c));
}
void Editor::placeDial(int k,juce::Rectangle<int> r)
{
    knobs[k]->label.setBounds(r.removeFromBottom(17));knobs[k]->slider.setBounds(r);
}
void Editor::selectChannel(int channel)
{
    if(auto* param=processor.parameters.getParameter(ids::channel))
    {param->beginChangeGesture();param->setValueNotifyingHost(param->convertTo0to1(float(channel)));param->endChangeGesture();}
    timerCallback();
}
void Editor::resized()
{
    clean.setBounds(96,308,73,27);blue.setBounds(174,308,73,27);red.setBounds(252,308,73,27);
    choices[0]->box.setBounds(386,308,182,27);
    switches[0]->button.setBounds(653,308,89,27);switches[1]->button.setBounds(746,308,89,27);
    switches[2]->button.setBounds(839,308,108,27);
    for(int k=0;k<8;++k)placeDial(k,{72+k*110,344,104,121});
    placeDial(8,{38,537,67,81});switches[3]->button.setBounds(191,518,100,23);
    placeDial(9,{164,541,72,77});placeDial(10,{239,541,72,77});
    switches[4]->button.setBounds(332,518,87,23);choices[1]->box.setBounds(428,518,157,23);
    for(int k=0;k<4;++k)placeDial(11+k,{346+k*81,541,75,77});
    switches[5]->button.setBounds(719,518,139,23);
    irLabel.setBounds(718,546,141,19);load.setBounds(718,574,69,25);builtIn.setBounds(790,574,69,25);
    errorLabel.setBounds(713,600,151,19);placeDial(15,{882,537,70,81});
    mono.setBounds(95,637,82,24);stereo.setBounds(181,637,85,24);
    emulation.setBounds(308,637,109,24);eco.setBounds(421,637,70,24);
    quality.setBounds(532,637,136,24);qualityStatus.setBounds(684,634,269,29);
}
void Editor::meter(juce::Graphics& g,juce::Rectangle<int> r,float gain,const juce::String& name)
{
    const float db=juce::Decibels::gainToDecibels(gain,-72.f);
    auto body=r.removeFromTop(r.getHeight()-20).toFloat();
    g.setColour(juce::Colours::black);g.fillRoundedRectangle(body.expanded(2.f),2.f);
    g.setColour(edge.withAlpha(.6f));g.drawRoundedRectangle(body.expanded(2.f),2.f,.7f);
    const float norm=juce::jlimit(0.f,1.f,(db+60.f)/60.f);
    constexpr int steps=15;
    for(int k=0;k<steps;++k)
    {
        auto slot=juce::Rectangle<float>(body.getX(),body.getBottom()-(k+1)*body.getHeight()/steps,
                                        body.getWidth(),body.getHeight()/steps-1.3f);
        const bool on=norm>(k+.5f)/steps;
        const auto colour=k>=13?redLight:(k>=10?juce::Colour(0xfff39a4a):juce::Colour(0xffd64b2c));
        g.setColour(on?colour:juce::Colour(0xff281614));g.fillRect(slot);
    }
    const auto caption=juce::Rectangle<int>(34,10).withCentre({juce::roundToInt(body.getCentreX()),r.getY()+5});
    g.setFont(font(7.5f,true));g.setColour(muted);g.drawText(name,caption,juce::Justification::centred,false);
    g.setFont(font(8.f));g.drawText(db<=-72.f?"-inf":juce::String(db,1),caption.translated(0,10),juce::Justification::centred,false);
}
void Editor::paint(juce::Graphics& g)
{
    g.fillAll(black);if(chassis.isValid())g.drawImageAt(chassis,0,0);
    g.setFont(font(10.f,true));g.setColour(muted);g.drawText("TUBE SET",329,310,54,23,juce::Justification::centred);
    g.setColour(edge.withAlpha(.6f));g.drawLine(154.f,524.f,154.f,610.f,.7f);
    g.drawLine(321.f,524.f,321.f,610.f,.7f);g.drawLine(704.f,524.f,704.f,610.f,.7f);g.drawLine(871.f,524.f,871.f,610.f,.7f);
    meter(g,{117,544,10,65},inputLevel,"IN");meter(g,{961,544,10,65},outputLevel,"OUT");
    g.setColour(muted);g.setFont(font(8.5f));g.drawText("v0.1.9",35,639,48,20,juce::Justification::centred);
}
void Editor::timerCallback()
{
    const float oldIn=inputLevel,oldOut=outputLevel;
    inputLevel=std::max(processor.takeInputPeak(),inputLevel*.83f);outputLevel=std::max(processor.takeOutputPeak(),outputLevel*.83f);
    if(inputLevel<1e-4f)inputLevel=0.f;if(outputLevel<1e-4f)outputLevel=0.f;
    const int channel=juce::roundToInt(processor.parameters.getRawParameterValue(ids::channel)->load());
    clean.setToggleState(channel==0,juce::dontSendNotification);blue.setToggleState(channel==1,juce::dontSendNotification);red.setToggleState(channel==2,juce::dontSendNotification);
    mono.setToggleState(!processor.requestedStereo(),juce::dontSendNotification);stereo.setToggleState(processor.requestedStereo(),juce::dontSendNotification);
    emulation.setToggleState(!processor.requestedEco(),juce::dontSendNotification);eco.setToggleState(processor.requestedEco(),juce::dontSendNotification);
    const auto desired=processor.requestedOversampling();if(quality.getSelectedId()!=desired)quality.setSelectedId(desired,juce::dontSendNotification);
    const int applied=processor.activeFactor();auto status=applied>0?"Active "+juce::String(applied)+"x":juce::String("Inactive");
    if(applied>0){status+=processor.stereoIsActive()?" S / ":" M / ";status+=processor.ecoIsActive()?"Eco":"Emulation";}
    if(processor.configurationFailed())status+=" - Switch failed";
    else if(processor.modelPending())status+=" - Switching";
    else if(processor.isAmpIdle())status+=" - Idle";
    else if(applied>0 && processor.requestedStereo()&&!processor.stereoIsActive())status+=" - Mono bus";
    qualityStatus.setText(status,juce::dontSendNotification);qualityStatus.setColour(juce::Label::textColourId,processor.configurationFailed()?redLight:muted);
    irLabel.setText(processor.irName(),juce::dontSendNotification);
    // Static illustration; invalidate only meter areas when their value changes.
    if(inputLevel!=oldIn)repaint(103,540,38,73);if(outputLevel!=oldOut)repaint(947,540,38,73);
}
void Editor::selectIR()
{
    chooser=std::make_unique<juce::FileChooser>("Choose cabinet impulse response",juce::File{},"*.wav;*.aif;*.aiff");
    auto safe=juce::Component::SafePointer<Editor>(this);
    chooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,
        [safe](const juce::FileChooser& f)
        {
            if(auto* self=safe.getComponent())if(f.getResult().existsAsFile())
            {
                juce::String error;self->processor.loadIR(f.getResult(),error);
                self->errorLabel.setText(error,juce::dontSendNotification);self->timerCallback();
            }
        });
}
}
