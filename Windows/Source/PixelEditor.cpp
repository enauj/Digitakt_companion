#include "PixelEditor.h"
#include "WindowSizePreference.h"
#include "PixelFont.h"
#include "SettingsStyle.h"
#include "HostedEditorWindow.h"
#include "TransportSettings.h"
#include "RecorderSettings.h"
#include "EnvelopeGraphic.h"
#include "FilterGraphic.h"
#include "ControlGraphics.h"

namespace
{
const juce::Colour yellow(companion::display::yellow),dim(0xff7b6a0b),previewInk(0xffb8a31d);
juce::File commonPlugins(const juce::String& format)
{
#if JUCE_MAC
    return juce::File("/Library/Audio/Plug-Ins").getChildFile(format);
#else
    return juce::File(juce::SystemStats::getEnvironmentVariable("CommonProgramFiles","C:/Program Files/Common Files")).getChildFile(format);
#endif
}
juce::File userPlugins(const juce::String& format)
{
#if JUCE_MAC
    return juce::File("~/Library/Audio/Plug-Ins").getChildFile(format);
#else
    return juce::File(juce::SystemStats::getEnvironmentVariable("LOCALAPPDATA",juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getFullPathName())).getChildFile("Programs/Common").getChildFile(format);
#endif
}
juce::File packageFolder()
{
    const auto executable=juce::File::getSpecialLocation(juce::File::currentExecutableFile);
#if JUCE_MAC
    return executable.getParentDirectory().getParentDirectory().getParentDirectory().getParentDirectory();
#else
    return executable.getParentDirectory();
#endif
}
const char* synthPages[]={"OSC","FILT","AMP","FX","VOICE"};
const char* hostPages[]={"CHAIN","PARAM","MIX"};
const char* hardwarePages[]={"DELAY","REVERB","DLY SEND","REV SEND"};
const char* modPages[]={"CURVE","CURVE","ASSIGN","ASSIGN","LFO","LFO","MIDI","LFO","LFO"};
const char* mixerPages[]={"COMP MIX","DT MIX","REC","RETURN FX"};
juce::Rectangle<int> returnFxButton(){return {280,39,66,17};}
const juce::Rectangle<int> curveGridButton{365,231,102,22};
juce::Rectangle<int> recorderButton(int i)
{
    if(i==0)return {15,53,172,40};
    constexpr int x[]={0,335,404,197,266};
    return {x[i],61,62,24};
}
juce::Rectangle<int> chainSlot(int slot){return {15,75+slot*38,450,32};}
juce::Rectangle<int> fxRow(int row){return {10,40+row*114,460,17};}
juce::Rectangle<int> slotPower(int rowY,int height){return {395,rowY,42,height};}
void drawSlotPower(juce::Graphics& g,juce::Rectangle<int> bounds,bool on)
{
    g.setColour(on?yellow:dim);
    if(on)g.fillRect(bounds);else g.drawRect(bounds);
    if(on)g.setColour(juce::Colours::black);
    pixels::centred(g,on?"ON":"OFF",bounds.getCentreX(),bounds.getCentreY()-3);
}
const char* modTabs[]={"CURVE","ASSIGN","LFO","MIDI"};
const char* compactLabels[5][8]={
    {"SHAPE 1","SHAPE 2","TUNE 2","OSC MIX","XMOD","FOLD","DETUNE","SYNC"},
    {"TUNE","MODEL","FOLD","SWEEP","METAL","FEEDBACK","COLOR","TRANSIENT"},
    {"ALGO","RATIO A","RATIO B","FM INDEX","BODY DECAY","FEEDBACK","SHIFT","BRIGHT"},
    {"ATTACK","DECAY","SUSTAIN","RELEASE","CUTOFF","RESON","LP-BP-HP","ENV AMT"},
    {"ATTACK","DECAY","SUSTAIN","RELEASE","LEVEL","PAN","VELO","DRIVE"}};
class MidiSettings final:public juce::Component
{
public:
    explicit MidiSettings(CompanionProcessor& p):processor(p)
    {
        message.setText("FIXED CCs: parameter locks keep their meaning on every page.\nSynth OSC 16-23 / Metal OSC 24-31 / FM OSC 40-47\nFilter 48-55 / Amp 56-63 / FX 72-79 / 102-109\nCurve editors have separate channels and CC banks.\nRight click tracks 1-8 to change their input channels.",juce::dontSendNotification);addAndMakeVisible(message);
        for(int t=0;t<8;++t){labels[(size_t)t].setText("Track "+juce::String(t+1)+" MIDI CH",juce::dontSendNotification);addAndMakeVisible(labels[(size_t)t]);auto& box=values[(size_t)t];box.setSliderStyle(juce::Slider::IncDecButtons);box.setRange(1,16,1);box.setTextBoxStyle(juce::Slider::TextBoxLeft,false,50,28);int ch=t<4?p.channel(t):t==4?p.modulation.channel.load():t==5?p.modulation2.channel.load():t==6?p.hardware.inputChannel.load():p.mixerChannel.load();box.setValue(ch);box.onValueChange=[this,t]{processor.setControlChannel(t,(int)values[(size_t)t].getValue());};addAndMakeVisible(box);}setSize(620,380);
    }
    void resized() override{message.setBounds(20,15,580,125);for(int t=0;t<8;++t){int x=20+(t%2)*300,y=160+(t/2)*48;labels[(size_t)t].setBounds(x,y,130,28);values[(size_t)t].setBounds(x+135,y,140,28);}}
private:CompanionProcessor& processor;juce::Label message;std::array<juce::Label,8> labels;std::array<juce::Slider,8> values;
};
juce::File recordingFolderPreference()
{
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("DigitaktCompanion").getChildFile("recording-folder.txt");
}

juce::File savedRecordingFolder()
{
    const auto path=recordingFolderPreference().loadFileAsString();
    return juce::File::isAbsolutePath(path)?juce::File(path):juce::File();
}

juce::File defaultRecordingFolder()
{
    return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("DTX Recordings");
}

void transportIcon(juce::Graphics& g,int x,int y,bool running,bool enabled,float beat=0)
{
    g.setColour(enabled?yellow:dim);
    if(running)g.fillRect(x,y+2,9,9);
    else for(int row=0;row<13;++row)g.fillRect(x,y+row,juce::jmax(1,7-std::abs(6-row)),1);
    g.setColour(dim.interpolatedWith(yellow,beat));g.fillRect(463,y+5,3,3);
    g.setColour(yellow);
}
void drawOscWave(juce::Graphics& g,int cx,int cy,float base,float effective,float flash)
{
    // The icons show the source shape over one period, before band-limiting,
    // oscillator interaction or filtering. Morph order and triangle phase match AudioDSP.c.
    auto trace=[&](float morph,juce::Colour ink)
    {
        const float position=juce::jlimit(0.f,1.f,morph)*3.f;
        const int shape=juce::jmin(2,(int)position);
        const float blend=position-shape;
        int previous=cy;
        g.setColour(ink);
        for(int i=0;i<=52;++i)
        {
            const float phase=i/52.f;
            const float waves[]={std::sin(juce::MathConstants<float>::twoPi*phase),
                2.f*std::abs(2.f*phase-1.f)-1.f,2.f*phase-1.f,phase<.5f?1.f:-1.f};
            const int y=cy-juce::roundToInt(15.f*(waves[shape]+blend*(waves[shape+1]-waves[shape])));
            if(i>0)pixels::line(g,cx-27+i,previous,cx-26+i,y);
            previous=y;
        }
    };
    g.setColour(dim);g.fillRect(cx-28,cy,57,1);
    const bool modulated=std::abs(effective-base)>.001f;
    if(modulated)trace(base,dim);
    trace(effective,yellow.interpolatedWith(companion::display::highlight,flash));
}

void drawFmRouting(juce::Graphics& g,int cx,int cy,int algorithm,float flash)
{
    // AudioDSP.c uses the same 4 -> 3 -> 2 -> 1 phase-modulation chain
    // for all eight choices. Each adjacent pair shares an output mix.
    constexpr int outputMasks[]={0x1,0x5,0x3,0xf};
    constexpr const char* mixes[]={"1","65/35","60/40","25 EACH"};
    const int pair=juce::jlimit(0,7,algorithm)/2;
    const auto ink=yellow.interpolatedWith(companion::display::highlight,flash);
    const int x=cx-39;
    for(int i=0;i<4;++i)
    {
        const int op=4-i, left=x+18*i;
        const bool output=(outputMasks[pair]&(1<<(op-1)))!=0;
        const juce::Rectangle<int> box(left,cy-13,11,11);
        g.setColour(ink);
        if(output)g.fillRect(box);else g.drawRect(box);
        g.setColour(output?juce::Colours::black:ink);
        pixels::centred(g,juce::String(op),left+5,cy-11);
        g.setColour(ink);
        if(i<3)
        {
            g.fillRect(left+11,cy-8,6,1);
            g.fillRect(left+15,cy-9,1,3);
        }
        if(output)g.fillRect(left+5,cy-2,1,10);
    }
    // Operator 4 feeds its own phase through the smoothed feedback path.
    g.fillRect(x+4,cy-22,15,1);
    g.fillRect(x+18,cy-22,1,7);
    g.fillRect(x+4,cy-22,1,8);
    g.fillRect(x+3,cy-16,3,1);
    constexpr int firstTap[]={3,1,2,0};
    const int first=firstTap[pair];
    g.fillRect(x+first*18+5,cy+7,(3-first)*18+12,1);
    pixels::text(g,">",cx+28,cy+4);
    g.setColour(dim);
    pixels::centred(g,juce::String("OUT ")+mixes[pair],cx,cy+15);
}

void valueInk(juce::Graphics& g,const juce::String& text,int x,int y,float flash,bool enabled=true)
{
    int scale=text.length()<=9?2:1;auto pale=companion::display::highlight;g.setColour((enabled?yellow:dim).interpolatedWith(pale,enabled?flash:0));pixels::centred(g,text,x,y,scale,18);g.setColour(yellow);
}
}
void PixelEditor::InterfaceButton::paintButton(juce::Graphics& g,bool hover,bool down)
{
    const bool lit=hover||down||hasKeyboardFocus(false);
    g.fillAll(lit?yellow:juce::Colours::black);
    g.setColour(lit?juce::Colours::black:yellow);
    float scale=juce::jmin(getWidth()/20.f,getHeight()/16.f);
    g.addTransform(juce::AffineTransform::scale(scale).translated(getWidth()*.5f-10*scale,getHeight()*.5f-8*scale));
    auto ink=lit?juce::Colours::black:yellow;
    g.setColour(ink);
    g.fillRect(3,3,6,2);g.fillRect(3,3,2,11);g.fillRect(3,12,12,2);g.fillRect(13,9,2,5);
    pixels::line(g,8,8,14,2);g.fillRect(11,2,6,2);g.fillRect(15,2,2,6);
}
void PixelEditor::knob(juce::Graphics& g,int cx,int cy,float value,bool enabled,const juce::String& name,const juce::String& text,int radius,float flash)
{
    // Midpoint circle with a 90-degree opening. Each step is on the LCD grid.
    const int r=radius-2;
    const float angle=(juce::jlimit(0.f,1.f,value)-.5f)*1.5f*juce::MathConstants<float>::pi;
    const float dx=std::sin(angle),dy=-std::cos(angle);
    const auto base=enabled?dim:juce::Colour(0xff403707);
    int x=r,y=0,error=1-r;
    while(x>=y)
    {
        for(auto pt:{juce::Point<int>(x,y),{y,x},{-y,x},{-x,y},{-x,-y},{-y,-x},{y,-x},{x,-y}})
        {
            if(pt.y>std::abs(pt.x))continue;
            const bool before=pt.x*dy-pt.y*dx>=0;
            const bool lit=pt.x<0?(angle>=0||before):(angle>=0&&before);
            g.setColour(lit&&enabled?yellow:base);
            g.fillRect(cx+pt.x-1,cy+pt.y-1,2,2);
        }
        ++y;
        if(error<0)error+=2*y+1;else {--x;error+=2*(y-x)+1;}
    }
    g.setColour(enabled?yellow:dim);
    pixels::line(g,cx-1,cy-1,cx-1+juce::roundToInt(dx*(r-5)),cy-1+juce::roundToInt(dy*(r-5)));
    g.fillRect(cx-2,cy-2,4,4);
    g.setColour(enabled?yellow:dim);
    pixels::centred(g,name,cx,cy+radius+6,name.length()<=9?2:1,18);
    valueInk(g,text,cx,cy+radius+24,flash,enabled);
}
PixelEditor::PixelEditor(CompanionProcessor& p):AudioProcessorEditor(p),processor(p),graphics(std::make_unique<ControlGraphics>())
{
    setLookAndFeel(&settingsStyle);
    adventureDoor=std::make_unique<copperwild::DoorButton>();adventureDoor->onClick=[this]{toggleAdventure();};addAndMakeVisible(*adventureDoor);
    if(auto service=processor.ensureAdventures()){adventureView=std::make_unique<copperwild::AdventureView>(service);adventureView->onClose=[this]{toggleAdventure();};addChildComponent(*adventureView);}
    for(int i=0;i<4;++i){addChildComponent(soundShortcuts[(size_t)i]);soundShortcuts[(size_t)i].setComponentID("record-slot-"+juce::String(i+1));soundShortcuts[(size_t)i].onClick=[this,i]{openSoundSlot(i);};}
    for(int i=0;i<2;++i){addChildComponent(curveShortcuts[(size_t)i]);curveShortcuts[(size_t)i].setComponentID("record-curve-"+juce::String(i+1));curveShortcuts[(size_t)i].onClick=[this,i]{openCurveEditor(i);};}
    addChildComponent(recorderReturn);
    recorderReturn.setComponentID("return-to-rec");
    recorderReturn.setIcon(&shortcutIcons::mix);
    recorderReturn.setTooltip("Mixer and recorder");
    recorderReturn.onClick=[this]{processor.selectTrack(7);showPerformance();};
    addChildComponent(hardwareShortcut);
    hardwareShortcut.setIcon(&shortcutIcons::dtFx);
    hardwareShortcut.setComponentID("dt-fx-shortcut");
    hardwareShortcut.setTooltip("Digitakt delay, reverb and send controls");
    hardwareShortcut.onClick=[this]{processor.selectTrack(6);showPerformance();};
    curveShortcuts[0].setIcon(&shortcutIcons::mod1);
    curveShortcuts[1].setIcon(&shortcutIcons::mod2);
    for(int i=0;i<2;++i)curveShortcuts[(size_t)i].setTooltip("Open modulation curve "+juce::String(i+1));
    for(auto* button:{&previousPart,&partSelector,&nextPart})addAndMakeVisible(*button);
    previousPart.setTitle("Previous Part");nextPart.setTitle("Next Part");
    previousPart.onClick=[this]{stepPart(-1);};
    nextPart.onClick=[this]{stepPart(1);};
    partSelector.onClick=[this]{selectPartMenu();};
    displayedPartSwitch=processor.parts->lastSwitch.load();
    for(int slot=0;slot<inserts::slots;++slot)
    {
        auto& button=editorButtons[(size_t)slot];
        addChildComponent(button);
        button.setComponentID("open-plugin-"+juce::String(slot));
        button.setTitle(slot==0?"Open instrument interface":"Open FX "+juce::String(slot)+" interface");
        button.setTooltip(button.getTitle());
        button.onClick=[this,slot]{openEditor(slot,onReturnFx());};
    }
    addMouseListener(&childResizeMenu,true);
    setOpaque(true);setWantsKeyboardFocus(true);setResizable(true,false);setResizeLimits(756,frameHeight*3/2,2016,frameHeight*4);if(auto* c=getConstrainer())c->setFixedAspectRatio(aspectRatio);const int percent=companion::windowSize::restore(processor.hostingEnabled?"standalone":"daw");
    setSize(defaultWidth*percent/100,defaultHeight*percent/100);startTimerHz(30);
}
PixelEditor::~PixelEditor(){removeMouseListener(&childResizeMenu);stopTimer();if(noteHeld)processor.keyboard.noteOff(noteChannel,60,0.f);closeHostedEditors();if(utilityWindow)delete utilityWindow.getComponent();if(transportWindow)delete transportWindow.getComponent();if(partsWindow)delete partsWindow.getComponent();setLookAndFeel(nullptr);}
void PixelEditor::closeHostedEditors(){pluginWindow.reset();}
void PixelEditor::resized()
{
    float scale=juce::jmin(getWidth()/(float)frameWidth,getHeight()/(float)frameHeight);viewport={(getWidth()-frameWidth*scale)*.5f,(getHeight()-frameHeight*scale)*.5f,frameWidth*scale,frameHeight*scale};
    auto place=[&](juce::Component& c,int x,int y,int w,int h){auto a=coreToView({(float)x,(float)y}),b=coreToView({(float)(x+w),(float)(y+h)});c.setBounds(juce::Rectangle<float>(a,b).toNearestInt());};
    if(adventureDoor)place(*adventureDoor,448,98,24,24);
    if(adventureView)place(*adventureView,8,133,464,123);
    constexpr int railLeft=7,railWidth=466,gap=4;
    auto placeShortcut=[&](juce::Component& button,int index,int count,int y)
    {
        const int available=railWidth-(count-1)*gap;
        const int start=index*available/count;
        const int width=(index+1)*available/count-start;
        place(button,railLeft+start+index*gap,y,width,railHeight-4);
    };
    for(int i=0;i<4;++i)placeShortcut(soundShortcuts[(size_t)i],i,4,2-railHeight);
    const int bottomCount=processor.hostingEnabled?4:3;
    for(int i=0;i<2;++i)placeShortcut(curveShortcuts[(size_t)i],i,bottomCount,302);
    if(processor.hostingEnabled)placeShortcut(hardwareShortcut,2,bottomCount,302);
    placeShortcut(recorderReturn,bottomCount-1,bottomCount,302);
    updateNavigation();
}
void PixelEditor::updateNavigation()
{
    bool onRecorder=!home&&processor.track()==7&&processor.page.load()==2;
    processor.pageControlsVisible.store(!home&&!adventureIsOpen());
    if(!onRecorder||adventureIsOpen())meterHover=-1;
    static constexpr const char* engineLabels[]={"SYNTH","METAL","FM","HOST"};
    static constexpr const shortcutIcons::Icon* engineIcons[]={
        &shortcutIcons::synth,&shortcutIcons::metal,&shortcutIcons::fm,&shortcutIcons::host};
    for(int i=0;i<4;++i)
    {
        auto& button=soundShortcuts[(size_t)i];
        const int engine=processor.engine(i);
        button.setVisible(true);
        button.setToggleState(!home&&processor.track()==i,juce::dontSendNotification);
        const auto label=juce::String(i+1)+" "+engineLabels[engine];
        if(button.getButtonText()!=label)button.setButtonText(label);
        button.setIcon(engineIcons[engine]);
    }
    for(int i=0;i<2;++i){
        curveShortcuts[i].setVisible(true);
        curveShortcuts[i].setToggleState(!home&&processor.track()==4+i,juce::dontSendNotification);
    }
    const int current=processor.parts->current.load();
    const int target=processor.parts->target();
    const bool queued=target!=current;
    const auto number=juce::String(target+1).paddedLeft('0',2);
    const auto name=processor.parts->name(target);
    auto partLabel=(queued?"NEXT ":name.isEmpty()?"PART ":"")+number;
    auto shortName=name.toUpperCase();
    const int nameLimit=queued?12:9;
    if(shortName.length()>nameLimit)shortName=shortName.substring(0,nameLimit-3)+"...";
    if(shortName.isNotEmpty())partLabel+=" "+shortName;
    const auto latestSwitch=processor.parts->lastSwitch.load(std::memory_order_acquire);
    const auto now=juce::Time::getMillisecondCounterHiRes();
    if(latestSwitch!=displayedPartSwitch)
    {
        displayedPartSwitch=latestSwitch;
        partFlashStart=now;
    }
    const auto elapsed=now-partFlashStart;
    const bool switching=displayedPartSwitch!=0&&(int)(displayedPartSwitch&15)==current
        &&partFlashStart>0&&elapsed<650&&!queued;
    if(switching)
    {
        const auto from=juce::String(((displayedPartSwitch>>4)&15)+1).paddedLeft('0',2);
        partLabel="P"+from+" > P"+number;
    }
    // A single short inversion marks the switch, then the active name returns.
    partSelector.setToggleState(queued||(switching&&elapsed<220),juce::dontSendNotification);
    auto tooltip="Choose or rename a Part. Current: "+juce::String(current+1);
    const auto currentName=queued?processor.parts->name(current):name;
    if(currentName.isNotEmpty())tooltip+=" "+currentName;
    if(queued)tooltip+=" / Next: "+number+(name.isEmpty()?juce::String():" "+name);
    if(partSelector.getTooltip()!=tooltip)partSelector.setTooltip(tooltip);
    auto placePartButton=[&](juce::Component& button,juce::Rectangle<int> bounds)
    {
        const auto topLeft=coreToView(bounds.getTopLeft().toFloat());
        const auto bottomRight=coreToView(bounds.getBottomRight().toFloat());
        button.setBounds(juce::Rectangle<float>(topLeft,bottomRight).toNearestInt());
    };
    const int partX=home?160:243;
    const int partY=home?218:9;
    placePartButton(previousPart,{partX,partY+3,24,18});
    placePartButton(partSelector,{partX+26,partY,108,24});
    placePartButton(nextPart,{partX+136,partY+3,24,18});
    if(partSelector.getButtonText()!=partLabel)partSelector.setButtonText(partLabel);
    hardwareShortcut.setVisible(processor.hostingEnabled);
    hardwareShortcut.setToggleState(!home&&processor.track()==6,juce::dontSendNotification);
    recorderReturn.setVisible(true);recorderReturn.setToggleState(!home&&processor.track()==7,juce::dontSendNotification);if(adventureDoor)adventureDoor->setVisible(onRecorder);
    const int page=processor.page.load();
    const bool sound=!home&&processor.hostingEnabled&&processor.track()<4;
    const bool host=sound&&processor.isPluginTrack();
    for(int slot=0;slot<inserts::slots;++slot)
    {
        auto& button=editorButtons[(size_t)slot];
        int first=sound?processor.fxFirst():0;
        const bool show=onReturnFx()?slot>0&&processor.returnRack.loaded(slot):(host||(first&&slot>=first&&slot<first+2))&&processor.currentRack().loaded(slot);
        if(show)
        {
            auto box=onReturnFx()?juce::Rectangle<int>(428,chainSlot(slot-1).getY()+3,32,26):host?(page==0?juce::Rectangle<int>(428,chainSlot(slot).getY()+3,32,26)
                                  :juce::Rectangle<int>(68+slot*92,38,25,17))
                         :fxRow(slot-first).withX(442).withWidth(28);
            box=box.reduced(3,2);
            auto a=coreToView(box.getTopLeft().toFloat()),b=coreToView(box.getBottomRight().toFloat());
            button.setBounds(juce::Rectangle<float>(a,b).toNearestInt());
        }
        button.setVisible(show);
    }
}
void PixelEditor::openAdventure()
{
    bool recorder=!home&&processor.track()==7&&processor.page.load()==2;
    if(!recorder)return;
    if(!adventureView){auto service=processor.ensureAdventures();if(!service)return;adventureView=std::make_unique<copperwild::AdventureView>(service);adventureView->onClose=[this]{toggleAdventure();};addChildComponent(*adventureView);resized();}
    processor.recorder.adventureService()->completed();adventureView->refresh(processor.recorder.isRecording(),processor.recorder.seconds());adventureView->setVisible(true);adventureView->entered();adventureView->grabKeyboardFocus();updateNavigation();repaint();
}
void PixelEditor::closeAdventure()
{
    bool wasOpen=adventureIsOpen();if(adventureView)adventureView->setVisible(false);updateNavigation();if(wasOpen&&adventureDoor&&adventureDoor->isVisible())adventureDoor->grabKeyboardFocus();repaint();
}
void PixelEditor::toggleAdventure()
{
    if(!adventureIsOpen()){openAdventure();return;}
    closeAdventure();
}
void PixelEditor::openSoundSlot(int slot)
{
    if(slot<0||slot>=4)return;if(noteHeld){processor.keyboard.noteOff(noteChannel,60,0.f);noteHeld=false;}closeAdventure();processor.selectTrack(slot);home=false;updateNavigation();repaint();
}
void PixelEditor::openCurveEditor(int curve)
{
    if(curve<0||curve>=2)return;if(noteHeld){processor.keyboard.noteOff(noteChannel,60,0.f);noteHeld=false;}closeAdventure();processor.selectTrack(4+curve);processor.setPage(0);home=false;updateNavigation();repaint();
}
void PixelEditor::returnToRecorder()
{
    processor.selectTrack(7);processor.setPage(2);home=false;closeAdventure();updateNavigation();repaint();
}
juce::Point<int> PixelEditor::logical(juce::Point<float> p) const{return {juce::roundToInt((p.x-viewport.getX())*frameWidth/viewport.getWidth()-bezelWidth),juce::roundToInt((p.y-viewport.getY())*frameHeight/viewport.getHeight()-railHeight)};}
juce::Point<float> PixelEditor::coreToView(juce::Point<float> p) const{return {viewport.getX()+(p.x+bezelWidth)*viewport.getWidth()/frameWidth,viewport.getY()+(p.y+railHeight)*viewport.getHeight()/frameHeight};}
void PixelEditor::refreshIndicators()
{
    visualTime=juce::Time::getMillisecondCounterHiRes()*.001;int t=processor.track(),p=processor.page.load(),vertex=-1;
    if(processor.isModTrack()&&p==0){auto shape=processor.currentModulation().snapshot();vertex=shape.points[(size_t)juce::jlimit(0,shape.count-1,processor.currentModulation().selectedPoint.load())].id;}
    visuals.context(t+(p<<3)+((t<4?processor.engine(t):0)<<8)+((vertex+1)<<10)+(home?1<<15:0));
    if(!home)for(int i=0;i<8;++i){float base=t==6?processor.hardware.normalised(p,i):processor.controlValue(i);visuals.control(i,base,processor.effectiveControlValue(i,&modulationIndicators[i]),dragSlot==i||(dragPoint>=0&&p==0&&processor.isModTrack()),visualTime);}
    visuals.beat(processor.playing.load(),processor.clockActive.load(),processor.beats.load(),visualTime);
}
void PixelEditor::drawBezel(juce::Graphics& g)
{
    auto dark=juce::Colour(0xff302a04);g.setColour(dim);g.drawRect(0,0,frameWidth,frameHeight);pixels::centred(g,"T",5,4,1);pixels::centred(g,"M",498,4,1);
    for(int t=0;t<4;++t){int top=30+t*70,bottom=top+48;g.setColour(yellow);pixels::centred(g,juce::String(t+1),5,18+t*70,1);float level=companion::ActivityMeters::height(processor.activityMeters.level[(size_t)t].load()),peak=companion::ActivityMeters::height(processor.activityMeters.peak[(size_t)t].load());int lit=juce::roundToInt(level*16);for(int segment=0;segment<16;++segment){g.setColour(segment<lit?yellow:dark);g.fillRect(3,bottom-3*(segment+1),6,2);}if(peak>.005f){g.setColour(companion::display::highlight);g.fillRect(2,bottom-1-juce::roundToInt(peak*47),8,1);}}
    for(int k=0;k<2;++k){auto& mod=k==0?processor.modulation:processor.modulation2;bool active=mod.enabled.load();int top=29+k*147,bottom=top+112,zero=top+56;g.setColour(active?yellow:dim);pixels::centred(g,juce::String(k+1),498,16+k*147,1);g.setColour(dim);g.drawVerticalLine(498,(float)top,(float)bottom);g.fillRect(494,zero,9,1);float output=mod.output.load();if(!std::isfinite(output))output=0;int position=zero-juce::roundToInt(juce::jlimit(-1.f,1.f,active?output:0.f)*52);g.setColour(active?previewInk:dark);g.fillRect(497,juce::jmin(zero,position),2,juce::jmax(1,std::abs(zero-position)));g.setColour(active?yellow:dim);g.fillRect(496,position-1,5,3);}
}
int PixelEditor::tabCount() const{return home||processor.isModTrack()?4:processor.track()<4&&!processor.isPluginTrack()?(processor.hostingEnabled?4:3):processor.pageCount(processor.track());}
juce::String PixelEditor::sectionLabel(int tab) const
{
    if(!juce::isPositiveAndBelow(tab,tabCount()))return {};
    if(home){static const char* names[]={"TRK","LOAD","SAVE","UTILITY"};return names[tab];}
    int t=processor.track(),p=processor.page.load();
    if(processor.isModTrack()){if(tab==3)return modTabs[tab];int sub=companion::modui::section(p)==tab?companion::modui::subpage(p):modSectionPages[(size_t)t-4][(size_t)tab];return juce::String(modTabs[tab])+" "+juce::String(sub+1)+"/"+juce::String(companion::modui::sectionPages(tab));}
    if(t<4){if(processor.isPluginTrack())return hostPages[tab];
        if(tab==3)return (processor.fxFirst()?processor.fxFirst()==3:extraInserts[t])?"FX 2/2":"FX 1/2";
        bool paired=tab==1||tab==2||(tab==0&&processor.engine()!=1);if(!paired)return synthPages[tab];int sub=processor.nativeSection(t,p)==tab?(p!=tab?1:0):nativeSectionPages[(size_t)t][(size_t)tab];return juce::String(synthPages[tab])+" "+juce::String(sub+1)+"/2";}
    return t==6?hardwarePages[tab]:mixerPages[tab];
}
juce::PopupMenu::Options PixelEditor::menuOptions(){return juce::PopupMenu::Options().withTargetComponent(this).withParentComponent(this).withMousePosition();}
void PixelEditor::paint(juce::Graphics& g)
{
    refreshIndicators();
    graphics->reset();modBadges={};
    {juce::Graphics c(screen);drawScreen(c);}
    {juce::Graphics c(frame);c.fillAll(juce::Colours::black);c.drawImageAt(screen,bezelWidth,railHeight);drawBezel(c);}
    g.fillAll(juce::Colours::black);
    g.setImageResamplingQuality(juce::Graphics::lowResamplingQuality);
    g.drawImage(frame,viewport);
    const auto origin=coreToView({0,0});
    juce::Graphics::ScopedSaveState save(g);
    g.addTransform(juce::AffineTransform::scale(viewport.getWidth()/frameWidth).translated(origin.x,origin.y));
    graphics->paint(g,yellow,dim,previewInk);
}
void PixelEditor::drawModulationArc(juce::Graphics& g,int slot,int cx,int cy,int radius,float base)
{
    const auto& mod=modulationIndicators[slot];
    if(!mod.active||std::abs(mod.value-base)<.0001f)return;
    const int r=radius+3;
    const auto position=[&](float v){
        const auto angle=(v-.5f)*1.5f*juce::MathConstants<float>::pi;
        return juce::Point<int>(cx+juce::roundToInt(r*std::sin(angle)),cy-juce::roundToInt(r*std::cos(angle)));
    };
    const int steps=juce::jmax(1,(int)std::ceil(std::abs(mod.value-base)*r*5));
    g.setColour(companion::display::highlight);
    auto point=position(base);
    for(int i=1;i<=steps;++i)
    {
        auto next=position(base+(mod.value-base)*i/steps);
        pixels::line(g,point.x-1,point.y-1,next.x-1,next.y-1);
        point=next;
    }
    g.fillRect(point.x-2,point.y-2,4,4);
}

void PixelEditor::drawAddress(juce::Graphics& g,int slot,int x,int y,int position)
{
    const auto& mod=modulationIndicators[slot];
    for(int k=0;k<2;++k)if(mod.assigned&(1<<k))
    {
        const bool active=(mod.active&(1<<k))!=0;
        const auto badge=juce::Rectangle<int>(x+(k==0?-55:38),y-2,17,11);
        g.setColour(active?yellow:dim);
        modBadges[slot][k]=badge.expanded(2);
        if(active)g.fillRect(badge);else g.drawRect(badge);
        g.setColour(active?juce::Colours::black:companion::display::text);
        pixels::text(g,k==0?"M1":"M2",badge.getX()+3,y);
    }
    int code=processor.controlCC(slot);if(code<0)return;int extra=processor.controlExtraCC(slot);g.setColour(dim);pixels::centred(g,juce::String::charToString((juce::juce_wchar)('A'+(position<0?slot:position)))+" CC"+juce::String(code)+(extra>=0?"/"+juce::String(extra):juce::String())+" CH"+juce::String(processor.controlChannel()),x,y,1);g.setColour(yellow);
}
void PixelEditor::drawRoutes(juce::Graphics& g,int page)
{
    auto& curve=processor.currentModulation();
    g.setColour(dim);
    pixels::centred(g,"CLICK A DESTINATION TO CHOOSE A TRACK AND PARAMETER",240,44);
    for(int col=0;col<4;++col)
    {
        const int route=(page-2)*4+col,cx=65+col*117,track=curve.targetTrack[route].load();
        const bool active=curve.destination[route].load()>=0;
        if(col>0){g.setColour(juce::Colour(0xff403707));g.drawVerticalLine(cx-59,59,263);}
        g.setColour(yellow);pixels::centred(g,"ROUTE "+juce::String(route+1),cx,63,2);
        auto box=juce::Rectangle<int>(cx-52,86,104,46);
        if(active)g.fillRect(box);else g.drawRect(box);
        g.setColour(active?juce::Colours::black:yellow);
        if(active)
        {
            pixels::centred(g,"TRACK "+juce::String(track+1),cx,93);
            auto text=processor.controlText(col);
            pixels::centred(g,text,cx,text.length()<=8?109:112,text.length()<=8?2:1,15);
        }
        else pixels::centred(g,"+ CHOOSE",cx,102,2);
        drawAddress(g,col,cx,140);
        if(active)
        {
            // Centre is zero. Show this route's signed contribution before summing.
            const float delta=curve.enabled.load()?curve.offsetFor(route):0.f;
            const int end=cx+juce::roundToInt(juce::jlimit(-1.f,1.f,delta)*48);
            g.setColour(dim);g.drawHorizontalLine(155,cx-48.f,cx+49.f);
            g.fillRect(cx,152,1,7);
            if(end!=cx)
            {
                g.setColour(companion::display::highlight);
                g.fillRect(juce::jmin(cx,end),154,std::abs(end-cx),3);
                g.fillRect(end-1,152,3,7);
            }
        }
        int slot=col+4;
        knob(g,cx,187,processor.controlValue(slot),true,"AMOUNT",processor.controlText(slot),23,controlFlash(slot));
        drawAddress(g,slot,cx,255);
    }
}
void PixelEditor::drawCurve(juce::Graphics& g)
{
    auto shape=processor.currentModulation().snapshot();auto effective=processor.currentModulation().effectiveSnapshot();g.setColour(dim);g.drawRect(25,49,431,104);
    const auto index=(size_t)processor.track()-4;
    const int choice=processor.curveGrid[index].load(),beatChoice=processor.curveBeatGrid[index].load();
    const bool musical=choice!=0&&processor.currentModulation().sync.load();
    const auto beatGrid=companion::modui::beatGrids[(size_t)beatChoice];
    const int rows=companion::modui::grids[(size_t)choice][1];
    const double columns=companion::modui::timeGrid(processor.currentModulation(),choice,beatChoice);
    // Thin dense views without changing the snap intervals.
    const int stride=juce::jmax(1,(int)std::ceil(columns/108));
    const int major=musical?beatGrid.stepsPerBeat:4;
    for(int x=stride;x<columns;x+=stride)
    {
        const int pixel=juce::roundToInt(x*430/columns);
        if(pixel>=430)break;
        g.setColour(x%major==0?dim:juce::Colour(0xff403707));
        g.drawVerticalLine(25+pixel,50,152);
    }
    for(int y=1;y<rows;++y){g.setColour(y%4==0||y==rows/2?dim:juce::Colour(0xff403707));g.drawHorizontalLine(151-juce::roundToInt(y*100.f/rows),25,455);}
    g.setColour(dim);
    int vertex=shape.points[(size_t)juce::jlimit(0,shape.count-1,processor.currentModulation().selectedPoint.load())].id;pixels::centred(g,"V"+juce::String(vertex+1)+" / X CC"+juce::String(companion::midi::vertexCC(vertex,0))+" / Y CC"+juce::String(companion::midi::vertexCC(vertex,1))+" / BEND CC"+juce::String(companion::midi::vertexCC(vertex,2))+" / CH"+juce::String(processor.controlChannel()),240,40,1);
    bool changed=false;for(int i=0;i<shape.count;++i){auto a=shape.points[(size_t)i],b=effective.points[(size_t)i];changed|=std::abs(a.x-b.x)>.0001f||std::abs(a.y-b.y)>.0001f||std::abs(a.bend-b.bend)>.0001f;}
    auto plot=[](const ModulationCurve::Shape& s,juce::Path& path)
    {
        path.startNewSubPath(25,151-s.points[0].y*100);
        for(int i=1;i<s.count;++i)
        {
            const auto a=s.points[(size_t)i-1],b=s.points[(size_t)i];
            // Preserve the exact corner positions, including very short segments.
            if(a.bend!=0)
            {
                int steps=juce::jmax(12,juce::roundToInt((b.x-a.x)*430));
                for(int j=1;j<steps;++j)
                {
                    float x=a.x+(b.x-a.x)*j/steps;
                    path.lineTo(25+x*430,151-ModulationCurve::sample(s,x)*100);
                }
            }
            path.lineTo(25+b.x*430,151-b.y*100);
        }
    };
    if(changed&&lfoPreview[(size_t)processor.track()-4])plot(effective,graphics->preview);
    plot(shape,graphics->curve);
    graphics->selected=processor.currentModulation().selectedPoint.load();
    graphics->vertexCount=shape.count;
    g.setColour(yellow);
    for(int i=0;i<shape.count;++i)
    {
        auto p=shape.points[(size_t)i];
        auto& centre=graphics->vertices[(size_t)i];
        centre={25+p.x*430,151-p.y*100};
        auto pos=centre.roundToInt();
        // Label the endpoints outside the grid. For the other points choose
        // the clearer side of both the base curve and the live LFO trace.
        int x=pos.x,y=pos.y-13;
        if(i==0||i==shape.count-1)
        {
            x+=i==0?-10:10;
            y=juce::jlimit(49,148,pos.y-3);
        }
        else
        {
            float best=-1;
            for(int offset:{0,11,-11})for(int dy:{-13,7})
            {
                int cx=pos.x+offset,cy=pos.y+dy;
                if(cx<30||cx>450||cy<53||cy>142)continue;
                float clearance=12.f;
                for(int dx:{-3,0,3})
                {
                    float t=(cx+dx-25)/430.f;
                    auto distance=[&](const auto& s){return std::abs(151-ModulationCurve::sample(s,t)*100-(cy+3));};
                    clearance=juce::jmin(clearance,distance(shape));
                    if(!graphics->preview.isEmpty())clearance=juce::jmin(clearance,distance(effective));
                }
                if(offset!=0)clearance-=2;
                if(clearance>best){best=clearance;x=cx;y=cy;}
            }
        }
        if(i>0&&i<shape.count-1)
        {
            y=juce::jlimit(53,142,y);
            int pad=p.id>=9?8:5;
            g.setColour(juce::Colours::black);g.fillRect(x-pad,y-2,2*pad,11);
            g.setColour(yellow);
        }
        pixels::centred(g,juce::String(p.id+1),x,y);
    }
    g.setColour(yellow);if(processor.currentModulation().enabled.load())g.drawVerticalLine(25+juce::roundToInt(processor.currentModulation().phase.load()*430),50,152);
    g.setColour(dim);pixels::centred(g,"BRIGHT: YOUR CURVE / DIM: LFO RESULT",240,160,1);g.setColour(yellow);
    for(int i=0;i<3;++i){knob(g,65+i*117,187,processor.controlValue(i),true,processor.controlName(i),processor.controlText(i),17,controlFlash(i));drawAddress(g,i,65+i*117,247);}
    bool preview=lfoPreview[(size_t)processor.track()-4];g.setColour(dim);g.drawRect(365,172,102,56);pixels::centred(g,"LFO PREVIEW",416,181,1);pixels::centred(g,preview?(changed?"ON / DIM":"NO CHANGE"):"HIDDEN",416,196,1);pixels::centred(g,"CLICK TO TOGGLE",416,213,1);
    g.drawRect(curveGridButton);
    g.setColour(choice==0?dim:yellow);
    const auto gridLabel=musical?juce::String(beatGrid.label):juce::String((int)columns)+"X"+juce::String(rows);
    pixels::centred(g,choice==0?"SNAP OFF":"GRID "+gridLabel,416,238);
    g.setColour(dim);pixels::centred(g,(processor.currentModulation().enabled.load()?"MOD ON":"MOD OFF")+juce::String(" / CLICK HERE TO TOGGLE / PRESS R TO RESTART"),240,259,1);g.setColour(yellow);
}
void PixelEditor::drawEnvelope(juce::Graphics& g)
{
    std::array<float,4> values;for(int i=0;i<4;++i)values[(size_t)i]=processor.controlValue(i);
    auto envelope=companion::EnvelopeGraphic::make(values,processor.page.load()==1,{25,55,429,46});
    auto live=values;
    for(int i=0;i<4;++i)if(modulationIndicators[i].active)live[i]=modulationIndicators[i].value;
    if(live!=values)
    {
        const auto shape=companion::EnvelopeGraphic::make(live,processor.page.load()==1,{25,55,429,46});
        graphics->liveEnvelope.startNewSubPath(shape.points[0]);
        for(size_t i=1;i<shape.points.size();++i)graphics->liveEnvelope.lineTo(shape.points[i]);
    }
    g.setColour(dim);pixels::centred(g,processor.page.load()==1?"FILTER ENVELOPE":"AMP ENVELOPE",240,41,1);g.drawHorizontalLine(103,18,462);
    graphics->activeStage=dragSlot;
    graphics->stages=envelope.points;
    graphics->envelope.startNewSubPath(envelope.points[0]);
    for(size_t i=1;i<envelope.points.size();++i)graphics->envelope.lineTo(envelope.points[i]);
    for(int i=0;i<4;++i){int x=65+i*117;g.setColour(dragSlot==i?juce::Colour(0xfffff07c):yellow);pixels::centred(g,compactLabels[processor.page.load()==1?3:4][i],x,109,2);auto text=processor.controlText(i);valueInk(g,text,x,127,controlFlash(i));drawAddress(g,i,x,144);}
    g.setColour(yellow);
}
void PixelEditor::drawFilterResponse(juce::Graphics& g,bool detail)
{
    const int track=processor.track();
    const auto& params=processor.trackSound[track];
    const juce::Rectangle<float> bounds=detail?juce::Rectangle<float>(25,58,429,65):juce::Rectangle<float>(18,169,211,36);
    std::array<float,4> base {params[8]->get(),params[9]->get(),params[10]->get(),processor.filterStages[track]->getIndex()/3.f};
    auto live=base;
    for(int i=0;i<4;++i)
    {
        // Slope lives on FILT 2. Include it in both views of the response.
        const auto mod=i==3?(detail?modulationIndicators[0]:processor.modulationDisplay(48,base[i])):
                              (detail?processor.modulationDisplay(8+i,base[i]):modulationIndicators[4+i]);
        if(mod.active)live[i]=mod.value;
    }
    auto plot=[&](juce::Path& path,const auto& values){
        const auto graph=companion::FilterGraphic::make(values[0],values[1],values[2],processor.getSampleRate(),bounds,1+juce::roundToInt(values[3]*3));
        path.startNewSubPath(graph.points[0]);
        for(size_t i=1;i<graph.points.size();++i)path.lineTo(graph.points[i]);
        return graph.maximumFrequency;
    };
    const auto maximum=plot(graphics->filter,base);
    const bool moving=live!=base;
    if(moving)plot(graphics->liveFilter,live);
    graphics->filterBottom=detail?125:206;
    g.setColour(dim);
    const auto type=companion::parameterText(10,base[2]);
    pixels::centred(g,moving?"BASE + MOD / "+type:"BASE / "+type,detail?240:123,detail?41:157);
    g.drawHorizontalLine(detail?91:187,detail?25.f:18.f,detail?455.f:230.f);
    g.drawHorizontalLine(detail?125:206,detail?25.f:18.f,detail?455.f:230.f);
    auto high=maximum>=20000?juce::String("20"):juce::String(maximum/1000.,0);
    if(detail){pixels::text(g,"20 HZ",25,130);pixels::text(g,high+" KHZ",410,130);}
    else {pixels::text(g,"20",18,210);pixels::text(g,high+"K",211,210);}
}
void PixelEditor::drawFilter(juce::Graphics& g)
{
    drawFilterResponse(g,false);
    for(int slot=4;slot<=5;++slot){int x=65+(slot-4)*117;g.setColour(dragSlot==slot?juce::Colour(0xfffff07c):yellow);pixels::centred(g,compactLabels[3][slot],x,221,2);auto text=processor.controlText(slot);valueInk(g,text,x,238,controlFlash(slot));drawAddress(g,slot,x,256);}
    g.setColour(yellow);
}
namespace
{
juce::Rectangle<int> envelopeClockButton(bool filter)
{
    return filter?juce::Rectangle<int>(205,207,181,25):juce::Rectangle<int>(150,112,180,28);
}

void drawEnvelopeClock(juce::Graphics& g,bool filter,bool synced)
{
    const auto box=envelopeClockButton(filter);
    g.setColour(synced?yellow:dim);
    if(synced){g.fillRect(box);g.setColour(juce::Colours::black);}
    else g.drawRect(box);
    pixels::centred(g,synced?"ENV TIME / SYNC":"ENV TIME / FREE",box.getCentreX(),box.getCentreY()-3);
}
}
void PixelEditor::drawFilterDetail(juce::Graphics& g)
{
    int stages=processor.filterStages[(size_t)processor.track()]->getIndex()+1;
    drawFilterResponse(g,true);
    knob(g,65,190,processor.controlValue(0),true,"SLOPE",processor.controlText(0),23,controlFlash(0));
    drawModulationArc(g,0,65,190,23,processor.controlValue(0));drawAddress(g,0,65,256);
    g.setColour(yellow);pixels::centred(g,"LP / HP: "+juce::String(stages*12)+" DB/OCT",295,174,1);pixels::centred(g,"BP: "+juce::String(stages*6)+" DB/OCT PER SIDE",295,196,1);
    drawEnvelopeClock(g,true,processor.envelopeSync[(size_t)processor.track()][0].load());g.setColour(dim);pixels::centred(g,"CLICK FILT AGAIN: ENVELOPE",295,243,1);g.setColour(yellow);
}
void PixelEditor::drawScreen(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black);g.setColour(yellow);g.drawRect(5,5,470,290,1);int track=processor.track(),page=processor.page.load();bool plugin=track<4&&processor.isPluginTrack();
    if(home)
    {
        g.drawRect(7,7,293,31,1);g.drawRect(300,7,78,31,1);g.drawRect(378,7,95,31,1);pixels::text(g,"DTX COMPANION",16,16,2);pixels::centred(g,juce::String(processor.hostingEnabled?processor.transport.displayBpm.load():processor.bpm.load(),1),339,16,2);
        transportIcon(g,389,16,processor.playing.load(),processor.hostingEnabled,visuals.pulse(visualTime));
        int beat=(int)std::floor(juce::jmax(0.,processor.beats.load()));
        pixels::text(g,(juce::String(beat/4+1)+":"+juce::String(beat%4+1)).substring(0,7),405,18,1);
        for(int t=0;t<8;++t)
        {
            auto box=trackBounds(t);int x=box.getX(),y=box.getY();bool selected=track==t;
            if(selected)g.fillRect(box);else g.drawRect(box,1);
            auto ink=selected?juce::Colours::black:yellow;g.setColour(ink);g.drawRect(x+8,y+7,24,24,1);pixels::centred(g,juce::String(t+1),x+20,y+12,2);
            pixels::centred(g,processor.trackName(t),x+52,y+38,1,16);
            if(t<4){pixels::text(g,"...",x+79,y+16,1);g.setColour(selected?juce::Colour(0xff524919):juce::Colour(0xffb7a669));pixels::centred(g,"MIDI CH "+juce::String(processor.channel(t)),x+52,y+51,1);for(int s=0;s<8;++s){g.setColour(processor.activityMeters.level[(size_t)t].load()>s*.085f?ink:selected?yellow:dim);g.fillRect(x+13+s*10,y+64,8,5);}}
            else{pixels::centred(g,t<6?"MSEG / ASSIGN":t==6?"DIGITAKT I":"MIX / RECORD",x+52,y+51,1);if(t<6){auto& mod=t==4?processor.modulation:processor.modulation2;pixels::centred(g,mod.enabled.load()?"ACTIVE":"BYPASSED",x+52,y+64,1);}}
            g.setColour(yellow);
        }
        auto& parts=*processor.parts;int pending=parts.pending.load();juce::String mode=parts.mode.load()==0?"IMMEDIATE":(parts.mode.load()==1?"GRID ":"AFTER ")+juce::String(parts.length.load())+" BEATS";
        juce::String status=pending>=0?"PART "+juce::String(pending+1)+" QUEUED / WAIT "+juce::String(juce::jmax(0.,parts.dueBeat.load()-processor.beats.load()),1)+" BEATS":"PART "+juce::String(parts.current.load()+1)+" / "+mode+" / "+(parts.programChannel.load()==0?juce::String("PC OFF"):"PC "+juce::String(parts.programBase.load()+1)+"-"+juce::String(parts.programBase.load()+16)+" CH"+juce::String(parts.programChannel.load()));
        g.setColour(dim);pixels::centred(g,status,240,246,1,75);g.setColour(yellow);
    }
    else
    {
        page=juce::jlimit(0,processor.pageCount(track)-1,page);g.fillRect(7,7,150,29);g.drawRect(157,7,250,29,1);g.drawRect(407,7,66,29,1);
        auto title=juce::String(track+1)+":"+(processor.isModTrack()?juce::String("MOD ")+juce::String(track-3):track==6?juce::String("DT FX"):track==7?juce::String("MIX / REC"):plugin?juce::String("HOST"):processor.engine()==2?juce::String("FM"):processor.engine()==1?juce::String("METAL"):juce::String("SYNTH"));
        g.setColour(juce::Colours::black);
        pixels::text(g,title,15,15,2);
        g.setColour(yellow); auto pageName=processor.isModTrack()?modPages[page]:track==6?hardwarePages[page]:track==7?mixerPages[page]:plugin?hostPages[page]:synthPages[processor.nativeSection(track,page)];const int pageScale=juce::String(pageName).length()<=7?2:1;
        pixels::centred(g,pageName,200,pageScale==2?15:18,pageScale,13);
        juce::String pageCounter;
        if(processor.isModTrack())
        {
            const int section=companion::modui::section(page);
            pageCounter=juce::String(companion::modui::subpage(page)+1)+"/"+juce::String(companion::modui::sectionPages(section));
        }
        else if(track<4&&!plugin)
        {
            const int section=processor.nativeSection(track,page);
            if(int first=processor.fxFirst())pageCounter=first==3?"2/2":"1/2";
            else if(section<3&&(section!=0||processor.engine()!=1))pageCounter=page==section?"1/2":"2/2";
            else pageCounter="1/1";
        }
        else pageCounter=juce::String(page+1)+"/"+juce::String(tabCount());
        pixels::centred(g,pageCounter,444,18);
        transportIcon(g,414,16,processor.playing.load(),processor.hostingEnabled,visuals.pulse(visualTime));
        if(track==7&&page==2)
        {
            const bool recording=processor.recorder.isRecording(),armed=processor.recorder.isArmed();
            const bool linked=processor.recordWithTransport.load();
            const auto record=recorderButton(0);
            g.setColour(yellow);
            if(recording){g.fillRect(record);g.setColour(juce::Colours::black);}
            else g.drawRect(record,2);
            const auto icon=juce::Rectangle<int>(record.getX()+13,record.getCentreY()-4,8,8);
            if(recording)g.fillRect(icon);else g.fillEllipse(icon.toFloat());
            pixels::centred(g,recording?"STOP / SAVE":armed?"DISARM":linked?"ARM REC":"RECORD",record.getCentreX()+9,record.getCentreY()-7,2);
            const auto plan=processor.recorderRouting.snapshot();
            const auto device=processor.recorderDevice();
            const auto main=device.namedMainInputs();
            const bool mainReady=processor.hostingEnabled&&device.activeInput(main[0])>=0&&device.activeInput(main[1])>=0;
            const char* secondary[]={"FOLDER","INPUTS",linked?"REC: SYNC":"REC: FREE",
                                     !processor.hostingEnabled?"MAIN --":!plan.recordMain?"MAIN OFF":mainReady?"MAIN ON":"MAIN --"};
            for(int i=1;i<=4;++i)
            {
                const auto box=recorderButton(i);
                g.setColour(i==4&&plan.recordMain&&mainReady?yellow:dim);g.drawRect(box);
                g.setColour(i==4&&!processor.hostingEnabled?dim:companion::display::text);
                pixels::centred(g,secondary[i-1],box.getCentreX(),box.getCentreY()-3);
            }
            g.setColour(yellow);
            pixels::centred(g,recording?"RECORDING":armed?"WAITING FOR PLAY":processor.recorder.hasError()?"RECORDING ERROR / CHECK TAKE":"READY",240,98,2);
            double elapsed=processor.recorder.seconds();pixels::centred(g,toastTicks>0?toast:juce::String(elapsed,1)+" SEC / 24 BIT WAV + MIDI",240,117,1,65);
            if(!adventureIsOpen())drawRecorderMeters(g,device,plan,main);
        }
        else if(onReturnFx())
        {
            g.setColour(dim);
            pixels::centred(g,processor.monitorEnabled.load()?"STEREO RETURN / MONITOR ON":"STEREO RETURN / ENABLE MONITOR IN ROUTING",240,51);
            for(int slot=1;slot<inserts::slots;++slot)
            {
                const auto box=chainSlot(slot-1);
                const bool loaded=processor.returnRack.loaded(slot);
                g.setColour(loaded?yellow:dim);g.drawRect(box);
                const int y=box.getY()+12;
                pixels::centred(g,"FX "+juce::String(slot),44,y);
                const auto name=processor.returnRack.name(slot);
                pixels::text(g,name=="EMPTY"?juce::String("+ LOAD EFFECT"):name.substring(0,42),85,y);
                if(loaded)drawSlotPower(g,slotPower(box.getY()+6,20).withX(382),!processor.returnFxBypassed(slot));
            }
        }
        else if(track==7)
        {
            drawMixer(g,page==1);
            if(page==0&&processor.hostingEnabled)
            {
                const auto box=returnFxButton();
                g.setColour(yellow);g.drawRect(box);
                pixels::centred(g,"FX >",box.getCentreX(),box.getY()+5);
            }
        }
        else if(processor.isModTrack()&&page==0)drawCurve(g);
        else if(processor.isModTrack()&&(page==2||page==3))drawRoutes(g,page);
        else if(processor.isFilterDetailPage())drawFilterDetail(g);
        else if(processor.isAmpDetailPage(track,page))
        {
            g.setColour(yellow);pixels::centred(g,"AMP ENVELOPE",240,78,2);
            drawEnvelopeClock(g,false,processor.envelopeSync[(size_t)track][1].load());
            g.setColour(dim);pixels::centred(g,"CLICK AMP AGAIN FOR ADSR",240,163);
        }
        else if(plugin&&page==0)
        {
            g.setColour(dim);
            pixels::text(g,"MIDI CH "+juce::String(processor.channel())+" / SETUP",22,51);
            pixels::text(g,"WET",297,51);pixels::text(g,"STATE",357,51);
            auto levels=processor.mixValues();
            for(int slot=0;slot<inserts::slots;++slot)
            {
                auto box=chainSlot(slot);
                const int y=box.getY()+12;
                bool loaded=processor.currentRack().loaded(slot);
                g.setColour(loaded?yellow:dim);g.drawRect(box);
                if(loaded)
                {
                    g.fillRect(box.getX(),box.getY(),58,box.getHeight());
                    g.setColour(juce::Colours::black);
                }
                pixels::centred(g,slot==0?"SOURCE":"FX "+juce::String(slot),44,y);
                if(slot<inserts::count)
                {
                    g.setColour(dim);g.fillRect(43,box.getBottom(),2,6);
                }
                g.setColour(yellow);
                auto name=processor.currentRack().name(slot);
                if(name=="EMPTY")name=slot==0?"+ LOAD INSTRUMENT":"+ LOAD EFFECT";
                pixels::text(g,name.substring(0,32),85,y);
                if(loaded)drawSlotPower(g,slotPower(box.getY()+6,20).withX(382),slot==0?!processor.hostedSourceMuted[(size_t)track].load():levels[inserts::bypass(slot)]<=.5f);
                if(loaded&&slot>0)
                {
                    pixels::centred(g,juce::String(juce::roundToInt(levels[inserts::wet(slot)]*100))+"%",306,y);
                }
            }
            g.setColour(yellow);
        }
        else
        {
            if(plugin)for(int slot=0;slot<inserts::slots;++slot)
                if(processor.currentRack().loaded(slot))
                    pixels::centred(g,slot==0?"SOURCE":"FX "+juce::String(slot),41+slot*92,43);
            if(int first=processor.fxFirst())for(int row=0;row<2;++row)
            {
                int slot=first+row;auto box=fxRow(row);
                bool loaded=processor.currentRack().loaded(slot);
                g.setColour(dim);g.drawRect(loaded?box.withTrimmedRight(32):box);
                g.setColour(yellow);
                auto name=processor.currentRack().name(slot).substring(0,43);
                if(name=="EMPTY")name="+ LOAD EFFECT";
                pixels::text(g,"FX "+juce::String(slot)+" / "+name,18,box.getY()+5);
                if(loaded)
                {
                    auto levels=processor.mixValues();
                    auto wet=juce::String(juce::roundToInt(levels[inserts::wet(slot)]*100))+"% WET";
                    pixels::centred(g,wet,356,box.getY()+5);
                    drawSlotPower(g,slotPower(box.getY()+1,15),levels[inserts::bypass(slot)]<=.5f);
                }
            }
            bool envelope=track<4&&!plugin&&(page==1||page==2);if(envelope)drawEnvelope(g);if(envelope&&page==1)drawFilter(g);
            for(int position=0;position<8;++position)
            {
                const bool osc=track<4&&!plugin&&page==0;
                const int engine=osc?processor.engine():0;
                const int i=osc?companion::oscControlSlot(engine,position):position;
                if(processor.isModTrack()&&companion::modui::lfoIndex(page)>=0&&i==4)continue;
                if(envelope&&i<4)continue;
                if(envelope&&page==1&&(i==4||i==5))continue;
                if(processor.isFmDetailPage(track,page)&&i!=0)continue;
                if(processor.isVoicePage()&&i>=2)continue;if(processor.isModTrack()&&!processor.controlEnabled(i))continue;
                float value=track==6?processor.hardware.normalised(page,i):processor.controlValue(i);bool enabled=track==6?processor.hostingEnabled:processor.controlEnabled(i);auto name=track==6?juce::String(HardwareMidi::label(page,i)):processor.controlName(i);
                if(track<4&&!plugin&&page<3)name=compactLabels[page==0?processor.engine():page+2][i];juce::String text=enabled?(track==6?juce::String(processor.hardware.value(page,i)):processor.controlText(i)):"--";
                if(track==6&&!processor.hardware.isKnown(page,i))text="--";
                if(processor.isModTrack()&&companion::modui::lfoIndex(page)>=0&&i==7)name="VERT AMT";
                const bool fx=processor.fxFirst()!=0;
                const int row=position/4, cx=65+(position%4)*117;
                const int cy=fx?82+row*114:plugin&&row==0?81:78+row*112;
                const int radius=fx?18:plugin&&row==0?20:23;
                if(osc&&((engine==0&&i<2)||(engine==2&&i==0)))
                {
                    const float effective=processor.effectiveControlValue(i);
                    if(engine==0)
                        drawOscWave(g,cx,cy,value,effective,controlFlash(i));
                    else
                        drawFmRouting(g,cx,cy,juce::roundToInt(effective*7),controlFlash(i));
                    g.setColour(yellow);pixels::centred(g,name,cx,cy+radius+6,2);
                    valueInk(g,text,cx,cy+radius+24,controlFlash(i));
                }
                else
                {
                    if(osc&&engine==1&&i==7&&processor.effectiveControlValue(1)<1.f)
                    {
                        enabled=false;
                        text="MODEL 4";
                    }
                    knob(g,cx,cy,value,enabled,name,text,radius,controlFlash(i));
                    if(enabled)drawModulationArc(g,i,cx,cy,radius,value);
                }
                drawAddress(g,i,cx,fx?142+row*114:144+row*112,position);
            }
            if(processor.isFmDetailPage(track,page))
            {
                g.setColour(dim);
                pixels::text(g,"FM / OSC PAGE 2",183,61,2);
                pixels::text(g,"MODULATION INDEX FALLS AFTER NOTE ON",183,92);
                pixels::text(g,"OFF HOLDS THE INDEX STEADY",183,109);
            }
            if(processor.isVoicePage()){g.setColour(dim);pixels::centred(g,"VOICE / OSC PAGE 2",240,42,1);pixels::centred(g,"MONO LEGATO: OVERLAP NOTES TO GLIDE",240,188,1);pixels::centred(g,"LAST NOTE PRIORITY / HELD NOTES RETURN ON RELEASE",240,211,1);pixels::centred(g,"POLY IS THE DEFAULT / GLIDE TIME 0-2 SECONDS",240,234,1);g.setColour(yellow);}
            if(track==6){g.setColour(dim);pixels::centred(g,!processor.hostingEnabled?"HARDWARE MIDI: STANDALONE APP":processor.hardware.outputReady.load()?"OUTPUT READY / CLICK FOR SETUP":"OUTPUT OFF / UTILITY > MIDI I/O",240,42,1);g.setColour(yellow);}
            if(processor.isModTrack()&&page==6){g.setColour(dim);pixels::centred(g,"50 HZ / VALUE CHANGES",325,186,1);pixels::centred(g,"RECORDER SAVES BOTH LANES",325,207,1);pixels::centred(g,"LIVE OUTPUT IS OPTIONAL",325,228,1);g.setColour(yellow);}
            if(processor.isModTrack()&&page==1){g.setColour(dim);pixels::centred(g,"MULT: FREE / BPM RANGES",350,185,1);pixels::centred(g,"CLICK CURVE AGAIN: DESIGN",350,207,1);pixels::centred(g,"BPM: BEATS / MULT",350,229,1);g.setColour(yellow);}
            if(processor.isModTrack()&&companion::modui::lfoIndex(page)>=0)
            {
                auto text=processor.controlText(4);
                const bool on=text!="OFF";
                g.setColour(yellow);
                if(on)g.fillRect(13,169,104,43);else g.drawRect(13,169,104,43);
                g.setColour(on?juce::Colours::black:yellow);
                pixels::centred(g,on?text.substring(0,2):"SELECT",65,175);
                auto label=on?text.substring(3):"+ CHOOSE";
                pixels::centred(g,label,65,label.length()>8?193:189,label.length()>8?1:2,16);
                g.setColour(yellow);pixels::centred(g,"ENGINE",65,215,2);
                auto amount=processor.currentModulation().lfos[companion::modui::lfoIndex(page)].engineAmount.load();
                g.setColour(dim);g.drawRect(13,235,104,23);
                g.setColour(yellow);pixels::centred(g,"AMT "+juce::String(amount>0?"+":"")+juce::String(amount*100,1)+"%",65,243);
            }
        }
    }
    if(toastTicks>0&&(home||track!=7||page!=2)){g.setColour(juce::Colours::black);g.fillRect(12,252,456,18);g.setColour(yellow);pixels::centred(g,toast,240,258,1,72);}
    int tabs=tabCount();for(int i=0;i<tabs;++i){int x=7+i*466/tabs,w=7+(i+1)*466/tabs-x;bool selected=home?i==0:processor.isModTrack()?i==companion::modui::section(page):track<4&&!plugin?i==processor.nativeSection(track,page):i==juce::jmin(tabs-1,page);g.setColour(yellow);if(selected)g.fillRect(x,271,w-2,24);else g.drawRect(x,271,w-2,24,1);g.setColour(selected?juce::Colours::black:yellow);
        auto label=sectionLabel(i);int split=label.lastIndexOfChar(' ');bool paired=split>=0&&label.substring(split+1).containsChar('/');
        if(paired){auto name=label.substring(0,split),counter=label.substring(split+1);int nameWidth=(name.length()*6-1)*2,counterWidth=counter.length()*6-1,start=x+(w-nameWidth-8-counterWidth)/2;pixels::text(g,name,start,276,2);pixels::text(g,counter,start+nameWidth+8,280,1);}
        else pixels::centred(g,label,x+w/2,276,tabs>6?1:2);g.setColour(yellow);}

}
void PixelEditor::activateModSection(int section)
{
    int current=processor.page.load(),previous=companion::modui::section(current),curve=processor.track()-4;auto& remembered=modSectionPages[(size_t)curve];if(previous<3)remembered[(size_t)previous]=companion::modui::subpage(current);
    if(section==3){processor.setPage(6);return;}int count=companion::modui::sectionPages(section),next=previous==section?(companion::modui::subpage(current)+1)%count:remembered[(size_t)section];remembered[(size_t)section]=next;processor.setPage(companion::modui::sectionPage(section,next));
}
void PixelEditor::activateNativeSection(int section)
{
    int t=processor.track(),p=processor.page.load(),previous=processor.nativeSection(t,p);auto& remembered=nativeSectionPages[(size_t)t];if(previous<3)remembered[(size_t)previous]=p!=previous;
    if(previous==3)extraInserts[t]=processor.fxFirst()==3;
    if(section==3)
    {
        if(previous==3)extraInserts[t]=!extraInserts[t];
        processor.setPage(extraInserts[t]?processor.extraFxPage(t):3);
        return;
    }
    bool paired=section==1||section==2||(section==0&&processor.engine()!=1);int next=paired?(previous==section?1-remembered[(size_t)section]:remembered[(size_t)section]):0;
    if(section<3)remembered[(size_t)section]=next;processor.setPage(next?(section==0?(processor.engine()==2?processor.fmDetailPage(t):(processor.hostingEnabled?4:3)):section==1?processor.filterDetailPage(t):processor.ampDetailPage(t)):section);
}
juce::PopupMenu PixelEditor::controlMenu(int slot) const
{
    juce::PopupMenu menu;int t=processor.track(),p=processor.page.load();menu.addSectionHeader(processor.controlName(slot));
    bool reset=processor.canResetControl(t,p,slot);menu.addItem(1,reset?"Reset to default":"Default unavailable",reset);
    int destination=processor.controlModulationDestination(t,p,slot);
    if(destination>=0){menu.addSeparator();for(int curve=0;curve<2;++curve){const auto& mod=curve==0?processor.modulation:processor.modulation2;int route=processor.controlModulationRoute(t,p,slot,curve);juce::String label="Mod curve "+juce::String(curve+1);if(route>=0){menu.addItem(40+curve,"Edit "+label+" (route "+juce::String(route+1)+")");menu.addItem(20+curve,"Remove "+label+" routes");}else{bool free=false;for(auto& d:mod.destination)free|=d.load()<0;menu.addItem(10+curve,"Add "+label+(free?" (+25%)":" (all routes used)"),free);}}}
    if(processor.isPluginTrack()&&p==1){menu.addSeparator();menu.addItem(30,"Assign macro parameter...");}
    if(processor.fxFirst(t,p)){menu.addSeparator();menu.addItem(32,"Assign FX knob...",processor.currentRack().loaded(processor.fxFirst()+slot/4));menu.addItem(31,"FX slot options...");}
    return menu;
}
void PixelEditor::addWindowSizeMenu(juce::PopupMenu& menu) const
{
    juce::PopupMenu sizes;
    const int current=juce::roundToInt(100.f*getWidth()/defaultWidth);
    for(const int percent:companion::windowSize::presets)
        sizes.addItem(5000+percent,juce::String(percent)+"%",true,current==percent);
    menu.addSubMenu("Window size",sizes);
}

bool PixelEditor::handleWindowSize(int choice)
{
    if(choice<5000||choice>5200||!companion::windowSize::isPreset(choice-5000))return false;
    windowDisplay=companion::windowSize::displayKey(*this);
    companion::windowSize::save(processor.hostingEnabled?"standalone":"daw",choice-5000,windowDisplay);
    applyWindowSize(choice-5000);
    return true;
}

void PixelEditor::applyWindowSize(int percent)
{
    const int width=juce::roundToInt(defaultWidth*percent/100.);
    const int height=juce::roundToInt(defaultHeight*percent/100.);
    if(width==getWidth()&&height==getHeight())return;
    if(onResizeWindow)onResizeWindow(width,height);
    else setSize(width,height);
}

void PixelEditor::refreshWindowDisplay()
{
    if(++displayCheckTicks<6)return;
    displayCheckTicks=0;
    if(!isShowing()||juce::ModifierKeys::getCurrentModifiersRealtime().isAnyMouseButtonDown())return;
    const auto display=companion::windowSize::displayKey(*this);
    if(display.isEmpty()||display==windowDisplay)return;
    windowDisplay=display;
    applyWindowSize(companion::windowSize::restore(processor.hostingEnabled?"standalone":"daw",display));
}

void PixelEditor::showWindowSizeMenu()
{
    juce::PopupMenu menu;
    addWindowSizeMenu(menu);
    menu.showMenuAsync(menuOptions(),[safe=juce::Component::SafePointer<PixelEditor>(this)](int choice)
    {
        if(safe)safe->handleWindowSize(choice);
    });
}
void PixelEditor::showControlMenu(int slot)
{
    int t=processor.track(),p=processor.page.load(),engine=t<4?processor.engine(t):-1,vertex=-1;
    if(processor.isModTrack()&&p==0){auto shape=processor.currentModulation().snapshot();vertex=shape.points[(size_t)juce::jlimit(0,shape.count-1,processor.currentModulation().selectedPoint.load())].id;}
    auto menu=controlMenu(slot);menu.addSeparator();addWindowSizeMenu(menu);
    menu.showMenuAsync(menuOptions(),[safe=juce::Component::SafePointer<PixelEditor>(this),t,p,slot,engine,vertex](int action){if(!safe||!action||safe->handleWindowSize(action))return;if(t<4&&safe->processor.engine(t)!=engine){safe->toast="CONTROL CHANGED / OPEN MENU AGAIN";safe->toastTicks=90;safe->repaint();return;}safe->performControlAction(t,p,slot,action,vertex);});
}
void PixelEditor::performControlAction(int t,int p,int slot,int action,int vertex)
{
    if(action==1){if(processor.resetControl(t,p,slot,vertex))toast="RESET TO DEFAULT";}
    if(action==10||action==11){int curve=action-10,route=processor.addControlModulation(t,p,slot,curve);toast=route<0?"NO FREE MODULATION ROUTE":"MOD "+juce::String(curve+1)+" / ROUTE "+juce::String(route+1);}
    if(action==20||action==21){processor.removeControlModulation(t,p,slot,action-20);toast="MODULATION ROUTES REMOVED";}
    if(action==40||action==41){int curve=action-40,route=processor.controlModulationRoute(t,p,slot,curve);if(route>=0){processor.selectTrack(4+curve);processor.setPage(2+route/4);showPerformance();toast="ROUTE "+juce::String(route+1)+" / AMOUNT BELOW";}}
    if(action==32&&processor.track()==t&&processor.page.load()==p&&processor.fxFirst())fxKnobMenu(processor.fxFirst()+slot/4,slot%4);
    if((action==30||action==31)&&processor.track()==t&&processor.page.load()==p){if(action==30)assignMenu(slot);else slotMenu(processor.fxFirst()+slot/4);}
    if(action<30||action>=40)toastTicks=90;repaint();
}
int PixelEditor::pointAt(juce::Point<int> p) const
{
    auto s=processor.currentModulation().snapshot();for(int i=0;i<s.count;++i){int x=25+juce::roundToInt(s.points[(size_t)i].x*430),y=151-juce::roundToInt(s.points[(size_t)i].y*100);if(p.getDistanceSquaredFrom({x,y})<=81)return i;}return -1;
}
void PixelEditor::showCurveGridMenu(int track)
{
    using namespace companion::modui;
    juce::PopupMenu menu;
    menu.addSectionHeader("Curve grid");
    const auto index=(size_t)track-4;
    const int selected=processor.curveGrid[index].load(),beatChoice=processor.curveBeatGrid[index].load();
    const bool synced=processor.currentModulation().sync.load();
    menu.addItem(1,"Snap off",true,selected==0);
    if(synced)
    {
        const char* labels[]={"Beat (1/4)","Eighth (1/8)","Sixteenth (1/16)","Eighth triplet (1/8T)","Sixteenth triplet (1/16T)"};
        for(size_t i=0;i<beatGrids.size();++i)menu.addItem(10+(int)i,labels[i],true,selected!=0&&(int)i==beatChoice);
        menu.addSeparator();
    }
    for(size_t i=1;i<grids.size();++i)
    {
        const auto [columns,rows]=grids[i];
        menu.addItem((int)i+1,synced?juce::String(rows)+" value divisions":juce::String(columns)+" × "+juce::String(rows),true,(int)i==selected);
    }
    menu.showMenuAsync(menuOptions(),[safe=juce::Component::SafePointer<PixelEditor>(this),index](int choice)
    {
        if(!safe||choice==0)return;
        auto& grid=safe->processor.curveGrid[index];
        if(choice>=10)
        {
            safe->processor.curveBeatGrid[index].store(choice-10);
            if(grid.load()==0)grid.store(1);
        }
        else grid.store(choice-1);
        safe->repaint();
    });
}
int PixelEditor::knobAt(juce::Point<int> p) const
{
    if(p.x<0||p.x>=480)return -1;
    if(home||(processor.track()==7&&processor.page.load()==2))return -1;
    if(processor.track()==7)return onReturnFx()?-1:mixerSlotAt(p);
    if(processor.fxFirst()&&(fxRow(0).contains(p)||fxRow(1).contains(p)))return -1;
    if(processor.isModTrack()&&processor.page.load()==0)return p.y>=171&&p.y<=254?juce::jlimit(0,3,(p.x-7)*4/466):-1;
    if(processor.isFmDetailPage(processor.track(),processor.page.load()))return p.x>=7&&p.x<124&&p.y>=54&&p.y<155?0:-1;
    if(processor.isFilterDetailPage())return p.x>=7&&p.x<124&&p.y>=155&&p.y<=253?0:-1;
    if((processor.track()<4&&processor.isPluginTrack()&&processor.page.load()==0)||p.y<54||p.y>258)return -1;
    const int position=juce::jlimit(0,3,(p.x-7)*4/466)+(p.y>=155?4:0);
    if(processor.track()<4&&!processor.isPluginTrack()&&processor.page.load()==0)
        return companion::oscControlSlot(processor.engine(),position);
    return position;
}
void PixelEditor::mouseDown(const juce::MouseEvent& e)
{

    grabKeyboardFocus();auto p=logical(e.getEventRelativeTo(this).position);
    if(e.mods.isPopupMenu()&&!(e.mods.isLeftButtonDown()&&e.mods.isCtrlDown()
                               &&!e.mods.isRightButtonDown()&&knobAt(p)>=0&&processor.track()!=7))
    {

        const int track=processor.track(),page=processor.page.load();
        if(home)
        {
            for(int t=0;t<8;++t)if(trackBounds(t).contains(p)){trackMenu(t);return;}
        }
        else
        {
            if(p.x>=7&&p.x<157&&p.y>=7&&p.y<36){trackMenu(track);return;}
            if(onReturnFx())for(int slot=1;slot<inserts::slots;++slot)
                if(chainSlot(slot-1).contains(p)){slotMenu(slot,true);return;}
            if(int first=processor.fxFirst())
                for(int row=0;row<2;++row)if(fxRow(row).contains(p)){slotMenu(first+row);return;}
            if(track<4&&processor.isPluginTrack()&&page==0)
                for(int slot=0;slot<inserts::slots;++slot)if(chainSlot(slot).contains(p)){slotMenu(slot);return;}
            if(processor.isModTrack()&&page==0)
            {
                if(int point=pointAt(p);point>=0)
                {
                    const auto shape=processor.currentModulation().snapshot();
                    const auto vertex=shape.points[(size_t)point].id;
                    juce::PopupMenu menu;
                    menu.addItem(1,"Remove vertex");
                    addWindowSizeMenu(menu);
                    menu.showMenuAsync(menuOptions(),[safe=juce::Component::SafePointer<PixelEditor>(this),track,vertex](int choice)
                    {
                        if(!safe||safe->handleWindowSize(choice)||choice!=1)return;
                        auto& curve=track==4?safe->processor.modulation:safe->processor.modulation2;
                        const auto current=curve.snapshot();
                        for(int i=0;i<current.count;++i)
                            if(current.points[(size_t)i].id==vertex){curve.removePoint(i);safe->repaint();return;}
                    });
                    return;
                }
            }
            if(int slot=knobAt(p);slot>=0){showControlMenu(slot);return;}
        }
        showWindowSizeMenu();
        return;
    }
    if(p.x<0||p.x>=480||p.y<0||p.y>=300)return;int track=processor.track(),page=processor.page.load();
    if(!home&&track<4)
        for(auto& badges:modBadges)for(int k=0;k<2;++k)
            if(badges[k].contains(p)){openCurveEditor(k);return;}
    if(p.y>=271&&p.y<=294){closeAdventure();int tab=juce::jlimit(0,tabCount()-1,(p.x-7)*tabCount()/466);if(home){if(tab==1)choosePatch(false);if(tab==2)choosePatch(true);if(tab==3)utility();}else if(processor.isModTrack())activateModSection(tab);else if(track<4&&!processor.isPluginTrack())activateNativeSection(tab);else processor.setPage(tab);updateNavigation();repaint();return;}
    if((home?juce::Rectangle<int>(378,7,95,31):juce::Rectangle<int>(407,7,66,29)).contains(p)){if(!processor.toggleTransport()){toast="DAW CONTROLS TRANSPORT";toastTicks=90;}repaint();return;}
    if(home&&p.y>=244&&p.y<270){partSettings();return;}
    if(home&&p.y<38&&p.x>=300){transportSettings();return;}
    if(!home&&p.y<38&&p.x<157){showHome();return;}
    if(home)
    {
        for(int t=0;t<8;++t)if(trackBounds(t).contains(p)){if(t<8&&(t<4&&p.x>=trackBounds(t).getRight()-30&&p.y<trackBounds(t).getY()+34)){trackMenu(t);return;}if(noteHeld){processor.keyboard.noteOff(noteChannel,60,0.f);noteHeld=false;}processor.selectTrack(t);showPerformance();return;}return;
    }
    if(track==7&&page==2)
    {
        for(int i=0;i<5;++i)if(recorderButton(i).contains(p))
        {
            if(i==0)
            {
                if(processor.recorder.isRecording()||processor.recorder.pendingFinalization())processor.recorder.stop();
                else
                {
                    const auto saved=savedRecordingFolder();
                    const auto result=saved!=juce::File()&&!saved.isDirectory()
                        ?juce::Result::fail("TAKES FOLDER UNAVAILABLE / CHECK DRIVE")
                        :processor.startRecording(saved==juce::File()?defaultRecordingFolder():saved,
                                                  processor.recordWithTransport.load());
                    if(result.failed()){toast=result.getErrorMessage().toUpperCase();toastTicks=120;}
                    else toastTicks=0;
                }
            }
            else if(i==1)chooseRecordingFolder();
            else if(i==2)recorderSettings();
            else if(!processor.recorder.pendingFinalization())
            {
                if(i==3)processor.recordWithTransport.store(!processor.recordWithTransport.load());
                if(i==4&&processor.hostingEnabled)
                {
                    const bool recordMain=processor.recorderRouting.toggleRecordMain();
                    const auto device=processor.recorderDevice();
                    const auto [left,right]=device.namedMainInputs();
                    if(recordMain&&(device.activeInput(left)<0||device.activeInput(right)<0))
                    {
                        toast="MAIN L/R UNAVAILABLE / CHECK INPUTS";
                        toastTicks=120;
                    }
                    else toastTicks=0;
                }
            }
            repaint();break;
        }
        return;
    }
    const bool filterDetail=processor.isFilterDetailPage();
    if((filterDetail||processor.isAmpDetailPage(track,page))&&envelopeClockButton(filterDetail).contains(p))
    {
        auto& synced=processor.envelopeSync[(size_t)track][filterDetail?0:1];
        synced.store(!synced.load());repaint();return;
    }
    if(onReturnFx())
    {
        for(int slot=1;slot<inserts::slots;++slot)
        {
            const auto box=chainSlot(slot-1);
            if(!box.contains(p))continue;
            if(processor.returnRack.loaded(slot)&&slotPower(box.getY()+6,20).withX(382).contains(p))
                processor.setReturnFxBypass(slot,!processor.returnFxBypassed(slot));
            else slotMenu(slot,true);
            repaint();return;
        }
        return;
    }
    if(track==7&&page==0&&processor.hostingEnabled&&returnFxButton().contains(p))
    {
        processor.setPage(CompanionProcessor::returnFxPage);updateNavigation();repaint();return;
    }
    if(track==6&&p.y>=38&&p.y<53){utility();return;}
    if(processor.isModTrack()&&page==0&&curveGridButton.contains(p)){showCurveGridMenu(track);return;}
    if(processor.isModTrack()&&page==0&&juce::Rectangle<int>(365,172,102,56).contains(p)){auto index=(size_t)track-4;lfoPreview[index]=!lfoPreview[index];repaint();return;}
    if(processor.isModTrack()&&page==0&&p.y>=255&&p.y<270){auto& mod=processor.currentModulation();mod.enabled.store(!mod.enabled.load());repaint();return;}
    if(processor.isModTrack()&&page==0&&p.y>=43&&p.y<=157)
    {
        int point=pointAt(p);if(point>=0){processor.currentModulation().selectedPoint.store(point);dragPoint=point;}repaint();return;
    }
    if(int first=processor.fxFirst())for(int row=0;row<2;++row)
        if(fxRow(row).contains(p))
        {
            const int slot=first+row;
            if(!e.mods.isPopupMenu()&&slotPower(fxRow(row).getY()+1,15).contains(p)&&processor.currentRack().loaded(slot))
                processor.setFxBypass(slot,processor.mixValues()[inserts::bypass(slot)]<=.5f);
            else slotMenu(slot);
            repaint();return;
        }
    if(track<4&&processor.isPluginTrack()&&page==0)
    {
        if(juce::Rectangle<int>(15,40,130,30).contains(p))trackMenu(track);
        else for(int slot=0;slot<inserts::slots;++slot)if(chainSlot(slot).contains(p))
        {
            if(!e.mods.isPopupMenu()&&slotPower(chainSlot(slot).getY()+6,20).withX(382).contains(p)&&processor.currentRack().loaded(slot))
            {
                if(slot==0)
                {
                    auto& muted=processor.hostedSourceMuted[(size_t)track];
                    muted.store(!muted.load());
                }
                else processor.setFxBypass(slot,processor.mixValues()[inserts::bypass(slot)]<=.5f);
            }
            else slotMenu(slot);
            repaint();break;
        }
        return;
    }
    int slot=knobAt(p);if(slot<0)return;
    if(processor.isModTrack()&&companion::modui::lfoIndex(page)>=0&&slot==4)
    {
        if(p.y>=231){dragSlot=4;dragOrigin=p;dragValue=processor.currentModulation().lfos[companion::modui::lfoIndex(page)].engineAmount.load();return;}
        modAssignMenu(0,companion::modui::lfoIndex(page));return;
    }
    if(processor.isModTrack()&&(page==2||page==3)&&slot<4){modAssignMenu((page-2)*4+slot);return;}
    if(processor.isModTrack()&&companion::modui::lfoIndex(page)>=0&&slot==3){lfoAssignMenu(companion::modui::lfoIndex(page));return;}
    if(processor.isVoicePage()&&slot==0){processor.setControl(0,processor.controlValue(0)>.5f?0.f:1.f);repaint();return;}
    if(processor.isModTrack()&&((page==1&&(slot==3||slot==4||slot==5))||(page==6&&slot==0))){processor.setControl(slot,processor.controlValue(slot)>.5f?0.f:1.f);repaint();return;}
    if(processor.fxFirst()&&!processor.controlEnabled(slot))
    {
        int fx=processor.fxFirst()+slot/4;
        if(processor.currentRack().loaded(fx))fxKnobMenu(fx,slot%4);else slotMenu(fx);
        return;
    }
    if(track==6&&!processor.hostingEnabled)return;
    if(track==6||processor.controlEnabled(slot))
    {
        dragSlot=slot;dragOrigin=p;
        dragValue=track==6?processor.hardware.normalised(page,slot):processor.controlValue(slot);
        if(track==7&&page==1&&!processor.hardware.levelKnown[(size_t)slot].load())
            dragValue=juce::jlimit(0.f,1.f,(faderBottom-p.y)/(float)faderTravel);
        if(track<4||track==7)processor.beginGesture(slot);
    }
}
float PixelEditor::snapKnob(int slot,float value,int delta) const
{
    using namespace companion::modui;
    const int page=processor.page.load();
    if(processor.isModTrack())
    {
        if(slot==0&&(page==1||lfoIndex(page)>=0))
            return steppedRate(processor.currentModulation(),page,dragValue,delta);
        if(control(page,slot).multiplier())return snapGrid(value,29);
        if(lfoIndex(page)>=0)
        {
            constexpr int steps[]={0,29,3,24,8,8,2,8};
            return snapGrid(value,steps[slot]);
        }
        if(page==6&&slot>=1&&slot<=2)return snapGrid(value,slot==1?119:15);
        return snapGrid(value,8);
    }
    if(processor.track()<4&&!processor.isPluginTrack()&&page<3)
    {
        const int index=companion::parameterIndex(processor.engine(),page,slot);
        if(page>0&&slot<4&&slot!=2&&processor.envelopeSync[(size_t)processor.track()][page-1].load())
            return snapGrid(value,15);
        if(companion::discreteSteps(index)>1)return snapGrid(value,companion::discreteSteps(index)-1);
        if(index==0||index==1||index==10)return snapGrid(value,index==10?2:3);
    }
    if(auto* parameter=processor.controlParameter(slot);parameter&&parameter->isDiscrete()&&parameter->getNumSteps()>1)
        return snapGrid(value,parameter->getNumSteps()-1);
    return snapGrid(value,20);
}
void PixelEditor::mouseDrag(const juce::MouseEvent& e)
{
    auto p=logical(e.position);
    if(dragPoint>=0)
    {
        const auto index=(size_t)processor.track()-4;
        const auto choice=e.mods.isAltDown()?0:processor.curveGrid[index].load();
        auto& curve=processor.currentModulation();
        const auto columns=companion::modui::timeGrid(curve,choice,processor.curveBeatGrid[index].load());
        const int rows=companion::modui::grids[(size_t)choice][1];
        curve.movePoint(dragPoint,(p.x-25)/430.f,(151-p.y)/100.f,choice?columns:0,choice?rows:0);
        repaint();return;
    }
    if(dragSlot<0)return;
    if(processor.track()==7&&processor.page.load()==1&&dragOrigin.y==p.y&&!processor.hardware.levelKnown[(size_t)dragSlot].load())return;
    float travel=processor.track()==7?(float)faderTravel:130.f;
    const int delta=dragOrigin.y-p.y;
    const bool snap=processor.track()!=7&&!e.mods.isAltDown()&&(e.mods.isCtrlDown()||e.mods.isCommandDown());
    float v=dragValue+delta/(e.mods.isShiftDown()&&!snap?900.f:travel);
    int lfo=companion::modui::lfoIndex(processor.page.load());
    if(processor.isModTrack()&&processor.page.load()==0&&(dragSlot==1||dragSlot==2))
    {
        const auto curveIndex=(size_t)processor.track()-4;
        const int choice=processor.curveGrid[curveIndex].load();
        if(!e.mods.isAltDown()&&(choice!=0||snap))
        {
            auto& curve=processor.currentModulation();
            const auto shape=curve.snapshot();
            const int index=juce::jlimit(0,shape.count-1,curve.selectedPoint.load());
            const auto point=shape.points[(size_t)index];
            const auto columns=companion::modui::timeGrid(curve,juce::jmax(1,choice),processor.curveBeatGrid[curveIndex].load());
            const int rows=companion::modui::grids[(size_t)choice][1];
            curve.movePoint(index,dragSlot==1?v:point.x,dragSlot==2?v:point.y,dragSlot==1?columns:0,dragSlot==2?rows:0);
            repaint();return;
        }
    }
    if(processor.isModTrack()&&lfo>=0&&dragSlot==4)
    {
        auto& source=processor.currentModulation().lfos[lfo];
        float amount=juce::jlimit(-1.f,1.f,dragValue+2*(v-dragValue));
        if(snap)amount=2*companion::modui::snapGrid((amount+1)*.5f,8)-1;
        source.engineAmount.store(amount);
        source.enabled.store(true);repaint();return;
    }
    if(snap)v=snapKnob(dragSlot,v,delta);
    if(processor.track()==6)processor.hardware.edit(processor.page.load(),dragSlot,v);else processor.setControl(dragSlot,v);
    repaint();
}
void PixelEditor::mouseUp(const juce::MouseEvent&){refreshIndicators();if(dragSlot>=0&&(processor.track()<4||processor.track()==7))processor.endGesture(dragSlot);dragSlot=-1;dragPoint=-1;}
void PixelEditor::mouseDoubleClick(const juce::MouseEvent& e)
{
    if(e.mods.isPopupMenu())return;
    auto p=logical(e.position);if(p.x<0||p.x>=480||p.y<0||p.y>=300)return;
    if(!home&&processor.isModTrack()&&processor.page.load()==0&&juce::Rectangle<int>(25,49,431,104).contains(p))
    {
        float x=(p.x-25)/430.f,y=(151-p.y)/100.f;
        const auto index=(size_t)processor.track()-4;
        const int choice=processor.curveGrid[index].load();
        auto& curve=processor.currentModulation();
        if(choice!=0&&!e.mods.isAltDown())
        {
            const auto columns=companion::modui::timeGrid(curve,choice,processor.curveBeatGrid[index].load());
            const int rows=companion::modui::grids[(size_t)choice][1];
            x=companion::modui::snapGrid(x,columns);
            y=companion::modui::snapGrid(y,rows);
        }
        if(pointAt(p)<0&&curve.addPoint(x,y)<0)
        {
            toast=processor.currentModulation().snapshot().count>=8?"MAXIMUM 8 VERTICES":"POINT TOO CLOSE TO NEIGHBOUR";toastTicks=60;
        }
        repaint();return;
    }
    int slot=knobAt(p);if(slot>=0&&!e.mods.isPopupMenu())processor.resetControl(processor.track(),processor.page.load(),slot);repaint();
}
bool PixelEditor::keyPressed(const juce::KeyPress& key)
{
    if(key.getKeyCode()==','&&(key.getModifiers().isCtrlDown()||key.getModifiers().isCommandDown()))
    {
        utility();return true;
    }
    if(key==juce::KeyPress::escapeKey&&adventureIsOpen()){closeAdventure();return true;}
    if(key.getTextCharacter()=='t'||key.getTextCharacter()=='T'){transportSettings();return true;}
    if(key==juce::KeyPress::escapeKey){showHome();return true;}if(key.getTextCharacter()=='r'||key.getTextCharacter()=='R'){processor.currentModulation().restart();return true;}
    if(key.getKeyCode()==juce::KeyPress::spaceKey){if(!noteHeld){noteChannel=processor.channel();processor.keyboard.noteOn(noteChannel,60,.65f);noteHeld=true;}return true;}if(key.getTextCharacter()=='!'){processor.reset();return true;}return false;
}
bool PixelEditor::keyStateChanged(bool){if(noteHeld&&!juce::KeyPress::isKeyCurrentlyDown(juce::KeyPress::spaceKey)){processor.keyboard.noteOff(noteChannel,60,0.f);noteHeld=false;return true;}return false;}
void PixelEditor::timerCallback(){refreshWindowDisplay();updateNavigation();if(adventureDoor){bool onRecorder=!home&&processor.track()==7&&processor.page.load()==2;if(!onRecorder)closeAdventure();if(onRecorder&&adventureIsOpen()){++adventureTick;if(adventureTick%30==0)processor.recorder.adventureService()->completed();if(adventureTick%3==0)adventureView->refresh(processor.recorder.isRecording(),processor.recorder.seconds());}}if(toastTicks>0)--toastTicks;repaint();}
void PixelEditor::trackMenu(int t)
{
    juce::PopupMenu m;m.addSectionHeader("TRACK "+juce::String(t+1));
    if(t<4){m.addItem(1,"Synth",true,processor.engine(t)==0);m.addItem(2,"Metallic",true,processor.engine(t)==1);m.addItem(3,"Four-op FM",true,processor.engine(t)==2);if(processor.hostingEnabled)m.addItem(4,"VST3 / CLAP instrument",true,processor.engine(t)==3);}
    if(t<4){m.addSeparator();m.addItem(20,"Engine presets...");}
    int ch=t<4?processor.channel(t):t==4?processor.modulation.channel.load():t==5?processor.modulation2.channel.load():t==6?processor.hardware.inputChannel.load():processor.mixerChannel.load();
    juce::PopupMenu channels;for(int c=1;c<=16;++c)channels.addItem(100+c,juce::String(c),true,ch==c);m.addSubMenu("MIDI input channel",channels);
    m.addSeparator();addWindowSizeMenu(m);
    m.showMenuAsync(menuOptions(),[safe=juce::Component::SafePointer<PixelEditor>(this),t](int action){if(!safe||safe->handleWindowSize(action))return;if(t<4&&action>=1&&action<=4)safe->processor.setTrackEngine(t,action-1);if(action==20&&t<4)safe->enginePresetMenu(t);if(action>=101&&action<=116)safe->processor.setControlChannel(t,action-100);safe->repaint();});
}
namespace
{
juce::PopupMenu parameterChoices(juce::AudioProcessor& plugin,int first,int selected,int stride=1)
{
    juce::PopupMenu menu;
    auto& params=plugin.getParameters();
    for(int start=0;start<params.size();start+=24)
    {
        juce::PopupMenu group;
        int end=juce::jmin(start+24,params.size());
        for(int i=start;i<end;++i)if(params[i]->isAutomatable())
            group.addItem(first+i*stride,juce::String(i+1)+"  "+params[i]->getName(64),true,i==selected);
        if(params.size()<=24)return group;
        if(group.getNumItems())menu.addSubMenu(juce::String(start+1)+" - "+juce::String(end),group);
    }
    return menu;
}
}
void PixelEditor::fxKnobMenu(int slot,int knob)
{
    int t=processor.soundTrack();
    auto& rack=processor.rackForTrack(t);
    auto plugin=rack.instance(slot);
    if(!plugin)return;
    auto menu=parameterChoices(*plugin,1,rack.fxIndex(slot,knob));
    menu.showMenuAsync(menuOptions(),[safe=juce::Component::SafePointer<PixelEditor>(this),plugin,t,slot,knob](int id){
        if(!safe||!id)return;
        auto& rack=safe->processor.rackForTrack(t);
        if(plugin==rack.instance(slot)&&!rack.assignFx(slot,knob,id-1)){safe->toast="COULD NOT SAVE FX DEFAULT";safe->toastTicks=90;}
        safe->repaint();
    });
}
void PixelEditor::modAssignMenu(int route,int lfo)
{
    auto& mod=processor.currentModulation();
    const int selected=lfo>=0?mod.lfos[lfo].engineTarget.load():
        mod.destination[route].load()*4+mod.targetTrack[route].load();
    juce::PopupMenu menu;
    menu.addSectionHeader(lfo>=0?"LFO "+juce::String(lfo+1)+" / ENGINE":"Route "+juce::String(route+1)+" / Choose a track and parameter");
    menu.addItem(1,"Clear destination",true,selected<0);
    for(int t=0;t<4;++t)
    {
        juce::PopupMenu trackMenu;
        int engine=processor.engine(t);
        auto add=[&](juce::PopupMenu& m,int d,juce::String label,bool enabled=true){
            m.addItem(2+d*4+t,label,enabled,selected==d*4+t);
        };
        auto& rack=processor.rackForTrack(t);
        if(engine<3)
        {
            for(int page=0;page<3;++page)
            {
                juce::PopupMenu group;
                for(int i=0;i<8;++i)
                {
                    int d=companion::parameterIndex(engine,page,i);
                    add(group,d,companion::names[d]);
                }
                trackMenu.addSubMenu(page==0?"Oscillator":page==1?"Filter":"Amplifier",group);
            }
            add(trackMenu,48,"FILTER SLOPE");
            if(engine==0)add(trackMenu,49,"GLIDE");
        }
        else if(lfo>=0)
        {
            if(auto plugin=rack.instance(0))
                trackMenu.addSubMenu("Instrument / "+plugin->getName(),parameterChoices(*plugin,
                    2+ModulationCurve::Lfo::sourceBase*4+t,selected>=0&&selected%4==t?selected/4-ModulationCurve::Lfo::sourceBase:-1,4));
        }
        for(int slot=1;slot<=inserts::count;++slot)
        {
            auto plugin=rack.instance(slot);
            juce::PopupMenu group;
            for(int k=0;k<4;++k)
            {
                int index=rack.fxIndex(slot,k);
                auto* param=plugin&&juce::isPositiveAndBelow(index,plugin->getParameters().size())?plugin->getParameters()[index]:nullptr;
                add(group,inserts::destination(slot,k),param?param->getName(60):"P"+juce::String(k+1)+" (empty)",param&&param->isAutomatable());
            }
            trackMenu.addSubMenu("FX "+juce::String(slot)+" / "+rack.name(slot),group,processor.hostingEnabled&&plugin!=nullptr);
        }
        menu.addSubMenu("Track "+juce::String(t+1)+" / "+processor.trackName(t),trackMenu);
    }
    menu.showMenuAsync(menuOptions(),[safe=juce::Component::SafePointer<PixelEditor>(this),route,lfo,modTrack=processor.track()](int id){
        if(!safe||!id)return;
        auto& mod=modTrack==5?safe->processor.modulation2:safe->processor.modulation;
        const int target=id-2;
        if(lfo>=0)mod.lfos[lfo].engineTarget.store(target);
        else if(target<0)mod.destination[route].store(-1);
        else {mod.targetTrack[route].store(target%4);mod.destination[route].store(target/4);}
        safe->repaint();
    });
}
void PixelEditor::lfoAssignMenu(int lfo)
{
    auto& mod=processor.currentModulation();auto shape=mod.snapshot();juce::PopupMenu menu;menu.addSectionHeader("LFO "+juce::String(lfo+1)+" / VERTEX PARAMETER");menu.addItem(1,"Off",true,mod.lfos[(size_t)lfo].target.load()<0);
    for(int i=0;i<shape.count;++i){int id=shape.points[(size_t)i].id;juce::PopupMenu vertex;const char* labels[]={"X (time)","Y (level)","Bend / Z (curve)"};for(int d=0;d<3;++d)vertex.addItem(10+id*3+d,labels[d],d!=0||(i>0&&i<shape.count-1),mod.lfos[(size_t)lfo].target.load()==id*3+d);menu.addSubMenu("VERTEX "+juce::String(id+1),vertex);}
    menu.showMenuAsync(menuOptions(),[safe=juce::Component::SafePointer<PixelEditor>(this),lfo,track=processor.track()](int action){if(!safe)return;auto& mod=track==5?safe->processor.modulation2:safe->processor.modulation;if(action==1)mod.lfos[(size_t)lfo].target.store(-1);if(action>=10&&action<34)mod.lfos[(size_t)lfo].target.store(action-10);safe->repaint();});
}
void PixelEditor::transportSettings()
{
    if(transportWindow){transportWindow->toFront(true);return;}
    juce::DialogWindow::LaunchOptions o;o.content.setOwned(new TransportSettings(processor));o.content->setLookAndFeel(&settingsStyle);o.dialogTitle="Companion tempo / transport";o.dialogBackgroundColour=juce::Colours::black;o.useNativeTitleBar=true;o.escapeKeyTriggersCloseButton=true;o.componentToCentreAround=this;transportWindow=o.launchAsync();
}
void PixelEditor::recorderSettings()
{
    if(onRecorderSettings){onRecorderSettings();return;}if(utilityWindow){utilityWindow->toFront(true);return;}juce::DialogWindow::LaunchOptions o;o.content.setOwned(new RecorderSettings(processor));o.content->setLookAndFeel(&settingsStyle);o.dialogTitle="Recorder inputs";o.dialogBackgroundColour=juce::Colours::black;o.useNativeTitleBar=true;o.escapeKeyTriggersCloseButton=true;o.componentToCentreAround=this;utilityWindow=o.launchAsync();
}
void PixelEditor::chooseRecordingFolder()
{
    if(chooser||processor.recorder.pendingFinalization())return;
    const auto saved=savedRecordingFolder();
    chooser=std::make_unique<juce::FileChooser>("Choose parent folder for recording takes",
        saved.isDirectory()?saved:defaultRecordingFolder(),"",false);
    chooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectDirectories,
        [safe=juce::Component::SafePointer<PixelEditor>(this)](const juce::FileChooser& f)
        {
            if(!safe)return;
            const auto selected=f.getResult();
            if(selected.isDirectory()&&!safe->processor.recorder.pendingFinalization())
            {
                const auto preference=recordingFolderPreference();
                const bool saved=preference.getParentDirectory().createDirectory().wasOk()
                    &&preference.replaceWithText(selected.getFullPathName());
                safe->toast=saved?"TAKES FOLDER SAVED":"COULD NOT SAVE TAKES FOLDER";
                safe->toastTicks=120;
            }
            safe->chooser.reset();
            safe->repaint();
        });
}
void PixelEditor::utility()
{
    if(onUtility){onUtility();return;}
    if(utilityWindow){utilityWindow->toFront(true);return;}
    juce::DialogWindow::LaunchOptions o;o.content.setOwned(new MidiSettings(processor));o.content->setLookAndFeel(&settingsStyle);o.dialogTitle="Companion MIDI mappings";o.dialogBackgroundColour=juce::Colours::black;o.useNativeTitleBar=true;o.escapeKeyTriggersCloseButton=true;o.componentToCentreAround=this;utilityWindow=o.launchAsync();
}
void PixelEditor::choosePatch(bool save)
{
    if(chooser)return;auto folder=packageFolder().getChildFile("Patches");
    if(!folder.isDirectory())folder=juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
    chooser=std::make_unique<juce::FileChooser>(save?"Save Companion project":"Load Companion project",folder.getChildFile(save?"Companion Patch.json":"Init.json"),"*.json",false);
    int flags=juce::FileBrowserComponent::canSelectFiles|(save?juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::warnAboutOverwriting:juce::FileBrowserComponent::openMode);
    chooser->launchAsync(flags,[safe=juce::Component::SafePointer<PixelEditor>(this),save](const juce::FileChooser& f){
        if(!safe)return;auto file=f.getResult();if(file!=juce::File())
        {
            if(save){bool ok=file.withFileExtension("json").replaceWithText(juce::JSON::toString(safe->processor.state()));safe->toast=ok?"PROJECT SAVED":"SAVE FAILED";}
            else {safe->closeHostedEditors();bool ok=safe->processor.restore(juce::JSON::parse(file));safe->toast=ok?"PROJECT LOADED":"INVALID PROJECT";safe->showHome();if(safe->processor.lastError.isNotEmpty())juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,"Some plugins could not be restored",safe->processor.lastError);}
            safe->toastTicks=90;
        }safe->chooser.reset();
    });
}
void PixelEditor::slotMenu(int slot,bool returnFx)
{
    juce::PopupMenu menu;menu.addItem(1,"Load VST3 / CLAP (browse)...");
    menu.addItem(20,"Load from system VST3 folder...",commonPlugins("VST3").isDirectory());menu.addItem(21,"Load from system CLAP folder...",commonPlugins("CLAP").isDirectory());
    menu.addItem(22,"Load from user VST3 folder...",userPlugins("VST3").isDirectory());menu.addItem(23,"Load from user CLAP folder...",userPlugins("CLAP").isDirectory());
    menu.addItem(24,"Load bundled Companion plugin...");menu.addSeparator();bool loaded=(returnFx?processor.returnRack:processor.currentRack()).loaded(slot);
    menu.addItem(2,"Open plugin editor",loaded);menu.addItem(3,"Remove plugin",loaded);
    if(returnFx)menu.addItem(4,"Bypass",loaded,processor.returnFxBypassed(slot));
    else if(slot>0)
    {
        if(loaded)
        {
            juce::PopupMenu knobs;
            for(int k=0;k<4;++k)knobs.addItem(30+k,"Knob "+juce::String(k+1)+" / "+processor.modulationTargetName(processor.soundTrack(),inserts::destination(slot,k)));
            menu.addSubMenu("Assign FX knobs",knobs);
        }
        menu.addItem(4,"Bypass",loaded,processor.mixValues()[inserts::bypass(slot)]>.5f);
        juce::PopupMenu wet;for(int i=0;i<=4;++i)wet.addItem(10+i,juce::String(i*25)+"%",loaded,std::abs(processor.mixValues()[inserts::wet(slot)]-i*.25f)<.001f);
        menu.addSubMenu("Wet mix",wet,loaded);
    }
    menu.addSeparator();addWindowSizeMenu(menu);
    menu.showMenuAsync(menuOptions(),[safe=juce::Component::SafePointer<PixelEditor>(this),slot,returnFx](int action){
        if(!safe||safe->handleWindowSize(action))return;const int target=returnFx?CompanionProcessor::returnFxTrack:-1;if(action==1)safe->choosePlugin(slot,{},target);
        if(action>=20&&action<=23)safe->choosePlugin(slot,action<22?commonPlugins(action%2?"CLAP":"VST3"):userPlugins(action%2?"CLAP":"VST3"),target);
        if(action==24)safe->choosePlugin(slot,packageFolder().getChildFile("Plugins"),target);if(action==2)safe->openEditor(slot,returnFx);if(action==3){safe->closeHostedEditors();safe->processor.removePlugin(slot,target);}if(action==4&&returnFx)safe->processor.setReturnFxBypass(slot,!safe->processor.returnFxBypassed(slot));else if(action==4)safe->processor.setFxBypass(slot,safe->processor.mixValues()[inserts::bypass(slot)]<.5f);
        safe->updateNavigation();safe->repaint();
        if(action>=30&&action<34)safe->fxKnobMenu(slot,action-30);
        if(action>=10&&action<=14)safe->processor.setFxWet(slot,(action-10)*.25f);
    });
}
void PixelEditor::choosePlugin(int slot,juce::File folder,int target)
{
    if(chooser)return;
    if(folder==juce::File())folder=lastPluginFolder.isDirectory()?lastPluginFolder:commonPlugins("VST3").isDirectory()?commonPlugins("VST3"):commonPlugins("CLAP").isDirectory()?commonPlugins("CLAP"):juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
    chooser=std::make_unique<juce::FileChooser>("Choose a VST3 or CLAP plugin",folder,"*.vst3;*.clap",false);
    chooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles|juce::FileBrowserComponent::canSelectDirectories,[safe=juce::Component::SafePointer<PixelEditor>(this),slot,target=target<0?processor.soundTrack():target](const juce::FileChooser& f){if(!safe)return;auto file=f.getResult();safe->chooser.reset();if(file!=juce::File()){safe->lastPluginFolder=file.getParentDirectory();safe->loadFile(slot,file,target);}});
}
void PixelEditor::loadFile(int slot,const juce::File& file,int targetTrack)
{
    if(targetTrack<0)targetTrack=processor.soundTrack();
    try
    {
        auto found=processor.rack.discover(file);if(found.empty()){toast="NO COMPATIBLE PLUGINS FOUND";toastTicks=120;return;}
        auto load=[safe=juce::Component::SafePointer<PixelEditor>(this),slot,found,targetTrack](int index){
            if(!safe||!juce::isPositiveAndBelow(index,(int)found.size()))return;safe->closeHostedEditors();auto error=safe->processor.loadPlugin(slot,found[(size_t)index],targetTrack);safe->toast=error.isEmpty()?"LOADED "+found[(size_t)index].name.toUpperCase():"LOAD FAILED";safe->toastTicks=120;
            if(error.isNotEmpty())juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,"Plugin could not be loaded",error);
        };
        if(found.size()==1)load(0);else{juce::PopupMenu m;for(int i=0;i<(int)found.size();++i)m.addItem(i+1,found[(size_t)i].name);m.showMenuAsync(menuOptions(),[load](int id){if(id>0)load(id-1);});}
    }
    catch(const std::exception& error){juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,"Plugin scan failed",error.what());}
}
void PixelEditor::openEditor(int slot,bool returnFx)
{
    if(!processor.hostingEnabled||(!returnFx&&(home||processor.track()>=4)))return;
    auto p=(returnFx?processor.returnRack:processor.currentRack()).instance(slot);
    if(!p)return;
    if(pluginWindow&&pluginWindow->pluginEditor()->getAudioProcessor()==p.get())
    {
        pluginWindow->setVisible(true);
        pluginWindow->setMinimised(false);
        pluginWindow->toFront(true);
        return;
    }
    closeHostedEditors();
    pluginWindow=std::make_unique<HostedEditorWindow>(p,this);
}
void PixelEditor::assignMenu(int macro)
{
    juce::PopupMenu root;root.addItem(1,"Unassign");
    for(int slot=0;slot<inserts::slots;++slot)if(auto p=processor.currentRack().instance(slot))
    {
        juce::PopupMenu sub;for(int i=0;i<juce::jmin(512,p->getParameters().size());++i)if(p->getParameters()[i]->isAutomatable())sub.addItem(100+slot*10000+i,p->getParameters()[i]->getName(80));root.addSubMenu((slot==0?juce::String("Source"):("FX "+juce::String(slot)))+" / "+p->getName(),sub);
    }
    root.showMenuAsync(menuOptions(),[safe=juce::Component::SafePointer<PixelEditor>(this),macro](int id){if(!safe)return;if(id==1)safe->processor.assignMacro(macro,0,-1);else if(id>=100){int encoded=id-100;safe->processor.assignMacro(macro,encoded/10000,encoded%10000);}});
}
bool PixelEditor::isInterestedInFileDrag(const juce::StringArray& files){if(!processor.hostingEnabled||processor.track()>=4)return false;for(auto& f:files)if(juce::File(f).hasFileExtension("clap;vst3"))return true;return false;}
void PixelEditor::filesDropped(const juce::StringArray& files,int x,int y)
{
    if(processor.track()>=4)return;auto p=logical({(float)x,(float)y});if(p.x<0||p.x>=480||p.y<0||p.y>=300)return;int slot=0;
    if(!processor.isPluginTrack())slot=juce::jmax(1,processor.fxFirst())+(p.y>=153?1:0);
    else if(processor.page.load()==0)
    {
        slot=-1;
        for(int i=0;i<inserts::slots;++i)if(chainSlot(i).contains(p))slot=i;
        if(slot<0)return;
    }
    for(auto& file:files)if(juce::File(file).hasFileExtension("clap;vst3")){loadFile(slot,juce::File(file));break;}
}

