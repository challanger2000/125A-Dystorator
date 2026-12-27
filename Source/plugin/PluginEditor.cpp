#include "PluginEditor.h"
#include "DystoratorArtwork.h"

namespace dyst
{
namespace
{
constexpr int editorWidth=1340,editorHeight=560;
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
juce::Image makeBackplate(const juce::Image& source)
{
    juce::Image image(juce::Image::RGB,editorWidth,editorHeight,true);juce::Graphics g(image);
    g.fillAll(black);
    auto panel=[&](juce::Rectangle<int> r)
    {
        g.setOpacity(1.f);
        g.drawImage(source,r.getX(),r.getY(),r.getWidth(),r.getHeight(),350,804,850,142);
        g.setColour(black.withAlpha(.25f));g.fillRoundedRectangle(r.toFloat(),4.f);
        g.setColour(edge.withAlpha(.65f));g.drawRoundedRectangle(r.toFloat().reduced(.5f),4.f,1.f);
        g.setColour(juce::Colours::white.withAlpha(.15f));g.drawHorizontalLine(r.getY()+2,float(r.getX()+5),float(r.getRight()-5));
        g.setOpacity(1.f);
        for(int x:{r.getX()+8,r.getRight()-20})for(int y:{r.getY()+8,r.getBottom()-20})
            g.drawImage(source,x,y,12,12,75,465,40,40);
    };
    panel({12,22,84,480});panel({104,22,104,480});panel({216,22,142,480});
    panel({1074,22,150,480});panel({1232,22,96,480});panel({12,514,1316,34});
    // Preserve the photographed grille/snake proportions. The control face
    // is taller to accommodate native controls and readable printed scales.
    g.setOpacity(1.f);
    g.drawImage(source,366,22,700,205,0,0,1536,450);
    g.drawImage(source,366,227,700,170,0,450,1536,270);
    g.drawImage(source,366,397,700,32,0,720,1536,70);
    panel({366,435,700,67});
    return image;
}

}

FaceplateLook::FaceplateLook()
{
    const void* data[]={dystart::Chickenhead0_png,dystart::Chickenhead1_png,dystart::Chickenhead2_png,dystart::Chickenhead3_png};
    const int sizes[]={dystart::Chickenhead0_pngSize,dystart::Chickenhead1_pngSize,dystart::Chickenhead2_pngSize,dystart::Chickenhead3_pngSize};
    for(int bank=0;bank<4;++bank)
    {
        const auto atlas=juce::ImageCache::getFromMemory(data[bank],sizes[bank]);
        const int count=bank==3?25:32;
        for(int k=0;k<count;++k)knobFrames[size_t(bank*32+k)]=atlas.getClippedImage({0,k*128,128,128});
    }
    jassert(hasRenderedKnobs());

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
    const bool small=w<75,enabled=slider.isEnabled();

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
    const int frame=juce::jlimit(0,120,juce::roundToInt(pos*120.f));
    if(knobFrames[size_t(frame)].isValid())
    {
        juce::Graphics::ScopedSaveState save(g);
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.setOpacity(enabled?1.f:.35f);
        const float side=outer*2.08f;
        g.drawImage(knobFrames[size_t(frame)],juce::Rectangle<float>(side,side).withCentre(c),juce::RectanglePlacement::stretchToFit);
    }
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
    return juce::LookAndFeel_V4::getSliderLayout(slider);
}
juce::Label* FaceplateLook::createSliderTextBox(juce::Slider& slider)
{
    auto* label=juce::LookAndFeel_V4::createSliderTextBox(slider);
    label->setColour(juce::Label::outlineColourId,juce::Colours::transparentBlack);
    label->setColour(juce::Label::backgroundColourId,juce::Colours::transparentBlack);
    label->setFont(font(11.f));
    return label;
}
bool FaceplateLook::hasRenderedKnobs() const
{
    return std::all_of(knobFrames.begin(),knobFrames.end(),[](const juce::Image& im){return im.isValid() && im.getWidth()==128 && im.getHeight()==128 && im.getPixelAt(0,0).getAlpha()==0 && im.getPixelAt(64,64).getAlpha()>200;});
}

Editor::Editor(Processor& p):AudioProcessorEditor(p),processor(p)
{
    setOpaque(true);setLookAndFeel(&look);
    const auto source=juce::ImageCache::getFromMemory(dystart::DystopiaChassis_jpg,dystart::DystopiaChassis_jpgSize);
    jassert(source.isValid());chassis=makeBackplate(source);
    addDial(ids::ampGain,"GAIN");addDial(ids::bass,"BASS");addDial(ids::mid,"MID");addDial(ids::treble,"TREBLE");
    addDial(ids::presence,"PRESENCE");addDial(ids::resonance,"RESONANCE");addDial(ids::master,"MASTER");addDial(ids::ampVolume,"LEVEL");
    addDial(ids::inGain,"GAIN");addDial(ids::inGateThresh,"THRESH");addDial(ids::inGateRelease,"RELEASE");
    addDial(ids::boostDrive,"DRIVE");addDial(ids::boostTone,"TONE");addDial(ids::boostAttack,"ATTACK");addDial(ids::boostLevel,"LEVEL");
    addDial(ids::outGain,"LEVEL");
    addSwitch(ids::ampBright,"BRIGHT");addSwitch(ids::ampCrunch,"CRUNCH");addSwitch(ids::ampNoise,"TUBE NOISE");
    addSwitch(ids::inGateOn,"GATE");addSwitch(ids::boostOn,"DRIVE");addSwitch(ids::cabOn,"CABINET");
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
    d->slider.setLookAndFeel(&look);d->slider.setComponentID(id);d->slider.setTitle(name);d->slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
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
    // Left-to-right signal flow: Input, Gate, Drive, Amp, Cabinet, Output.
    placeDial(8,{15,105,78,115});
    switches[3]->button.setBounds(113,46,86,26);
    placeDial(9,{112,112,88,122});placeDial(10,{112,288,88,122});
    switches[4]->button.setBounds(226,46,122,26);choices[1]->box.setBounds(226,84,122,27);
    placeDial(11,{219,136,68,122});placeDial(12,{287,136,68,122});
    placeDial(13,{219,290,68,122});placeDial(14,{287,290,68,122});
    clean.setBounds(397,239,66,23);blue.setBounds(467,239,66,23);red.setBounds(537,239,66,23);
    switches[0]->button.setBounds(743,239,86,23);switches[1]->button.setBounds(833,239,86,23);
    switches[2]->button.setBounds(923,239,118,23);
    for(int k=0;k<8;++k)placeDial(k,{382+k*84,272,81,120});
    choices[0]->box.setBounds(448,452,180,27);qualityStatus.setBounds(643,447,401,36);
    switches[5]->button.setBounds(1084,46,130,26);
    irLabel.setBounds(1084,116,130,50);load.setBounds(1084,188,130,31);builtIn.setBounds(1084,231,130,31);
    errorLabel.setBounds(1084,280,130,110);placeDial(15,{1238,105,84,115});
    mono.setBounds(295,519,82,24);stereo.setBounds(381,519,85,24);
    emulation.setBounds(514,519,109,24);eco.setBounds(627,519,70,24);quality.setBounds(752,519,156,24);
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
    g.setFont(font(13.f,true));g.setColour(ivory);
    g.drawText("INPUT",18,44,72,25,juce::Justification::centred);
    g.drawText("OUTPUT",1238,44,84,25,juce::Justification::centred);
    g.setFont(font(10.f,true));g.setColour(muted);g.drawText("TUBE SET",384,452,60,27,juce::Justification::centred);
    meter(g,{45,270,18,180},inputLevel,"IN");meter(g,{1270,270,18,180},outputLevel,"OUT");
    g.setColour(muted);g.setFont(font(9.f));g.drawText("v0.1.10",31,520,65,21,juce::Justification::centredLeft);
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
    irLabel.setText(processor.irName(),juce::dontSendNotification);irLabel.setTooltip(processor.irName());
    // Static illustration; invalidate only meter areas when their value changes.
    if(inputLevel!=oldIn)repaint(33,266,42,188);if(outputLevel!=oldOut)repaint(1258,266,42,188);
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
                self->errorLabel.setText(error,juce::dontSendNotification);self->errorLabel.setTooltip(error);self->timerCallback();
            }
        });
}
}
