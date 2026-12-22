#include "Processor.h"
#include "MidiPortSettings.h"
#include "PixelEditor.h"
#include "HostedEditorWindow.h"
#include "ParameterDisplay.h"
#include "EnvelopeGraphic.h"
#include "FilterGraphic.h"
#include <complex>
#include "TransportSettings.h"
#include "RoutingSettings.h"
#include "RecorderSettings.h"
#include <cstdio>
#include <cstdlib>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

static void pump(int milliseconds=120)
{
    auto until=juce::Time::getMillisecondCounter()+milliseconds;
    do{MSG message;while(PeekMessageW(&message,nullptr,0,0,PM_REMOVE)){TranslateMessage(&message);DispatchMessageW(&message);}juce::Thread::sleep(1);}while(juce::Time::getMillisecondCounter()<until);
}

static void require(bool ok,const char* message){if(!ok){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}}

static void pageControlChecks(const juce::File& folder)
{
    auto processor=std::make_unique<CompanionProcessor>();
    auto& p=*processor;
    p.hostingEnabled=true;
    p.prepareToPlay(48000,512);
    p.pageControlChannel.store(8);
    juce::AudioBuffer<float> audio(2,512);
    auto send=[&](int ch,int cc,int value)
    {
        juce::MidiBuffer messages;
        messages.addEvent(juce::MidiMessage::controllerEvent(ch,cc,value),0);
        p.processBlock(audio,messages);
    };
    p.selectTrack(0);p.setPage(0);
    send(8,116,127);
    require(p.controlValue(3)>.99f,"page CC E edits OSC MIX in its new position");
    p.setPage(1);
    send(8,116,0);
    require(p.controlValue(4)<.01f,"same page CC E edits filter on the next page");
    send(p.channel(0),16,0);
    p.setPage(0);
    require(p.controlValue(0)<.01f&&p.controlValue(3)>.99f,"fixed CC still edits its own address off-page");
    p.pageControlsVisible.store(false);
    send(8,116,0);
    require(p.controlValue(3)>.99f,"page CC cannot edit the hidden page on Home");
    p.pageControlsVisible.store(true);
    {
        PixelEditor editor(p);
        editor.showPerformance();
        auto snapshot=[&](const juce::String& name)
        {
            auto image=editor.createComponentSnapshot(editor.getLocalBounds());
            auto file=folder.getChildFile(name+".png");
            juce::MemoryOutputStream data;
            require(juce::PNGImageFormat().writeImageToStream(image,data)
                &&file.replaceWithData(data.getData(),data.getDataSize()),"OSC preview is written");
        };
        snapshot("osc-layout-synth");
        p.setTrackEngine(0,1);
        send(8,112,127);
        require(p.trackSound[0][25]->get()>.85f,"page CC A selects the moved Metal model");
        send(p.channel(0),25,0);
        require(p.trackSound[0][25]->get()<.15f,"fixed Metal model CC retains its destination");
        send(8,113,66);
        require(std::abs((p.trackSound[0][24]->get()-.5f)*48.f-1.f)<.00001f,"page-following Metal Tune snaps to semitones");
        send(p.channel(0),24,61);
        require(std::abs((p.trackSound[0][24]->get()-.5f)*48.f+1.f)<.00001f,"fixed Metal Tune CC snaps to semitones");
        p.trackSound[0][24]->setValueNotifyingHost(.513f);
        require(p.controlText(0)=="0.62 ST","saved fractional Metal Tune still shows its actual pitch");
        snapshot("osc-layout-metal");
        p.setTrackEngine(0,2);
        send(8,115,127);
        require(p.trackSound[0][38]->get()>.99f,"page CC D edits the moved FM shift");
        for(int pair=0;pair<4;++pair)
        {
            send(p.channel(0),40,pair*32+4);
            require((int)(p.trackSound[0][32]->get()*8)/2==pair,"fixed FM algorithm CC selects an existing routing pair");
            snapshot("osc-layout-fm-"+juce::String(pair+1));
        }
    }
    p.selectTrack(5);p.setPage(4);
    send(8,116,127);
    require(p.modulation2.lfos[0].engineAmount.load()==1.f,"page CC E edits the visible engine LFO amount");
    p.selectTrack(7);p.setPage(0);
    send(8,112,0);
    require(p.controlValue(0)<.01f,"page CC A follows the mixer level");
    p.pageControlChannel.store(0);
    p.pageLearnSlot.store(0);
    send(6,74,127);
    require(p.pageLearnSlot.load()==-1&&p.pageLearnedCC[0].load()==5*128+74&&p.controlValue(0)<.01f,
        "learn captures the channel and CC and consumes the first movement");
    send(5,74,127);
    require(p.controlValue(0)<.01f,"learned CC only matches its learned channel");
    send(6,74,127);
    require(p.controlValue(0)>.99f,"learned CC drives the visible control with the fallback disabled");
    p.pageLearnSlot.store(1);
    send(6,74,0);
    send(6,74,0);
    require(p.pageLearnedCC[0].load()==-1&&p.controlValue(0)>.99f&&p.controlValue(1)<.01f,
        "learning an existing address moves the assignment to the new slot");
    companion::MidiPorts::restorePageLearn({},p.pageLearnedCC);
    require(p.pageLearnedCC[1].load()==-1,"startup accepts a missing MIDI Learn preference");
    auto saved=juce::JSON::parse("{\"pageLearnedCC\":[714,120,\"bad\"]}");
    companion::MidiPorts::restorePageLearn(saved,p.pageLearnedCC);
    require(p.pageLearnedCC[0].load()==714&&p.pageLearnedCC[1].load()==-1&&p.pageLearnedCC[7].load()==-1,
        "startup accepts short preference arrays and ignores invalid entries");
    p.hostedSourceMuted[0].store(true);
    require(p.restore(p.state(false))&&p.hostedSourceMuted[0].load()&&!p.hostedSourceMuted[1].load(),
        "hosted source on and off state round trips with the project");
}
static void autoChannelChecks()
{
    auto processor=std::make_unique<CompanionProcessor>();
    auto& p=*processor;
    p.hostingEnabled=true;
    p.prepareToPlay(48000,512);
    for(int t=0;t<4;++t)
    {
        p.setTrackEngine(t,0);
        p.trackSound[t][19]->setValueNotifyingHost(0); // 8 ms release
    }
    juce::AudioBuffer<float> audio(2,512);
    auto block=[&](std::initializer_list<juce::MidiMessage> events){
        juce::MidiBuffer input;
        for(auto& m:events)input.addEvent(m,32);
        p.processBlock(audio,input);
        require(input.isEmpty(),"Auto never echoes input notes or CC to the hardware");
    };
    using M=juce::MidiMessage;
    auto on=[](int ch,int key){return M::noteOn(ch,key,(juce::uint8)100);};
    auto sounding=[&](int t){return p.trackPeaks[t].load()>.00001f;};
    block({on(8,60)});
    require(!sounding(0),"Auto is initially off");
    p.autoChannel.store(8);
    p.selectTrack(1);
    block({on(8,60),M::controllerEvent(8,16,101)});
    require(sounding(1)&&!sounding(0)&&std::abs(p.trackSound[1][0]->get()-companion::knobToParameter(0,101.f/127))<.001f,"Auto plays and edits the selected slot");
    p.selectTrack(3);p.selectTrack(4);p.selectTrack(7);
    block({on(8,67),on(1,48)});
    require(sounding(1)&&sounding(3)&&sounding(0),"REC retains last engine and fixed channels still play");
    block({M::noteOff(8,60)});block({});
    require(!sounding(1)&&sounding(3)&&sounding(0),"key release follows original engine after a slot switch");
    block({M::controllerEvent(8,64,127),M::noteOff(8,67)});
    p.selectTrack(2);
    block({on(8,62)});block({M::noteOff(8,62)});block({});
    require(sounding(3)&&sounding(2),"sustain crosses slot changes");
    p.selectTrack(1);
    block({M::controllerEvent(8,64,0)});block({});
    require(!sounding(3)&&!sounding(2)&&sounding(0),"pedal up reaches both slots without silencing fixed MIDI");
    block({on(8,64)});
    p.autoChannel.store(0);block({});block({});
    require(!sounding(1)&&sounding(0),"turning off Auto releases only Auto keys");
    p.autoChannel.store(1);
    block({on(1,60)});block({});
    require(!sounding(0)&&sounding(1),"Auto takes priority over a duplicate fixed channel");
    p.selectTrack(2);
    block({on(1,60)});block({});
    require(!sounding(1)&&sounding(2),"repeated key changes slot without a hanging voice");
    p.selectTrack(3);
    block({M::allSoundOff(1)});
    // The peak of this block includes the 32 samples before All Sound Off.
    for(int i=32;i<512;++i)require(audio.getSample(0,i)==0&&audio.getSample(1,i)==0,"Auto all sound off respects sample offset");
    block({});
    require(!sounding(2),"Auto all sound off reaches prior slots");
    p.autoChannel.store(13);
    const auto speed=p.modulation.speed.load();
    block({M::controllerEvent(13,16,42)});
    require(p.modulation.speed.load()==speed&&std::abs(p.trackSound[3][0]->get()-companion::knobToParameter(0,42.f/127))<.001f,"Auto controller avoids curve channel collision");
    p.autoChannel.store(0);block({on(1,60)});
    require(sounding(0)&&!sounding(3),"disabling Auto restores the fixed mapping");
    std::puts("PASS: Auto Channel selection, CC, fixed routing, REC, overlap, sustain, repeat and release");
}
static void clickInterface(PixelEditor& editor,CompanionProcessor& host,int slot)
{
    editor.setVisible(true);
    auto* button=editor.findChildWithID("open-plugin-"+juce::String(slot));
    require(button&&button->isVisible()&&editor.getComponentAt(button->getBounds().getCentre())==button,"interface button has its own click target");
    auto* icon=dynamic_cast<juce::Button*>(button);
    require(icon&&icon->getButtonText().isEmpty()&&icon->getTitle().isNotEmpty(),"icon-only plugin button has an accessible title");
    auto point=button->getLocalBounds().getCentre().toFloat();
    auto event=[&](int flags)
    {
        auto now=juce::Time::getCurrentTime();
        return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(),point,flags,1,0,0,0,0,button,button,now,point,now,1,false);
    };
    button->mouseDown(event(juce::ModifierKeys::leftButtonModifier));
    pump(45);
    button->mouseUp(event(0));
    pump();
    auto* view=host.currentRack().instance(slot)->getActiveEditor();
    require(view&&view->isShowing(),"one click opens the selected live plugin editor");
}
static double render(CompanionProcessor& p,int channel=1)
{
    juce::AudioBuffer<float> audio(2,512);juce::MidiBuffer midi;midi.addEvent(juce::MidiMessage::noteOn(channel,60,(juce::uint8)100),0);
    double energy=0;
    for(int i=0;i<12;++i){p.processBlock(audio,midi);midi.clear();for(int c=0;c<2;++c)for(int s=0;s<512;++s){auto v=audio.getSample(c,s);require(std::isfinite(v),"finite plugin audio");energy+=(double)v*v;}}
    p.panic.store(true);midi.clear();p.processBlock(audio,midi);return energy;
}
#if defined(_MSC_VER)
__declspec(noinline)
#else
__attribute__((noinline))
#endif
static void filterDisplayChecks(char** argv)
    {
        for(double rate:{44100.,48000.,96000.})for(double type:{0.,.5,1.}){
            auto c=dtx_filter_coefficients(2000,.18,rate);double morph=dtx_filter_morph(type);std::array<double,3> frequencies={100,2000,12000};std::array<std::complex<double>,3> measured={};double s1=0,s2=0;
            for(int n=0;n<(int)rate;++n){double y=dtx_filter_process(n==0?1.:0.,&s1,&s2,&c,morph);for(size_t k=0;k<3;++k)measured[k]+=y*std::polar(1.,-juce::MathConstants<double>::twoPi*frequencies[k]*n/rate);}
            for(size_t k=0;k<3;++k)require(std::abs(20*std::log10(std::abs(measured[k]))-companion::FilterGraphic::gainDb(c,morph,frequencies[k],rate))<.00001,"display frequency response matches the actual DSP impulse response for LP/BP/HP at each sample rate");
        }
        auto folder=juce::File(juce::String::fromUTF8(argv[4]));folder.createDirectory();
        for(int engine=0;engine<3;++engine){auto owned=std::make_unique<CompanionProcessor>();auto& p=*owned;p.prepareToPlay(48000,512);p.setTrackEngine(0,engine);p.selectTrack(0);p.setPage(1);auto editor=std::make_unique<PixelEditor>(p);editor->showPerformance();editor->resized();
            auto event=[&](int x,int y){auto pos=editor->coreToView({(float)x,(float)y});auto time=juce::Time::getCurrentTime();return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(),pos,juce::ModifierKeys::leftButtonModifier,1,0,0,0,0,editor.get(),editor.get(),time,pos,time,1,false);};
            for(int slot:{4,5}){p.setControl(slot,.3f);int x=65+(slot-4)*117;auto down=event(x,190),up=event(x,177);editor->mouseDown(down);editor->mouseDrag(up);editor->mouseUp(up);require(std::abs(p.trackSound[0][(size_t)(slot+4)]->get()-.4f)<.00001f&&p.controlCC(slot)==44+slot,"shared filter plot left/right gestures retain cutoff/resonance parameters and CCs");editor->mouseDoubleClick(down);require(p.controlValue(slot)==p.controlParameter(slot)->getDefaultValue(),"shared filter plot keeps parameter reset gestures");}
            p.setControl(4,.62f);p.setControl(5,.7f);std::array<juce::Image,3> images;
            for(int type=0;type<3;++type){p.setControl(6,type*.5f);images[(size_t)type]=editor->createComponentSnapshot(editor->getLocalBounds());juce::FileOutputStream out(folder.getChildFile("filter-response-"+juce::String(engine)+"-"+juce::String(type)+".png"));out.setPosition(0);out.truncate();juce::PNGImageFormat().writeImageToStream(images[(size_t)type],out);require(p.controlText(6)==(type==0?"LP":type==1?"BP":"HP"),"filter type text identifies exact endpoints and pure bandpass centre");}
            // Map each native image once; getPixelAt maps/readbacks per pixel.
            const juce::Image::BitmapData bpPixels(images[1],juce::Image::BitmapData::readOnly);
            for(int type:{0,2}){const juce::Image::BitmapData actualPixels(images[(size_t)type],juce::Image::BitmapData::readOnly);int changed=0;for(int y=338;y<426;++y)for(int x=36;x<460;++x)changed+=actualPixels.getPixelColour(x+2*PixelEditor::bezelWidth,y+2*PixelEditor::railHeight)!=bpPixels.getPixelColour(x+2*PixelEditor::bezelWidth,y+2*PixelEditor::railHeight);require(changed>100,"visible shared response distinguishes LP, BP and HP");}
            for(int cc:{63,64}){juce::AudioBuffer<float> audio(2,512);juce::MidiBuffer midi;midi.addEvent(juce::MidiMessage::controllerEvent(p.channel(),50,cc),0);p.processBlock(audio,midi);require(p.controlText(6)=="BP"&&dtx_filter_morph(p.controlValue(6))==1,"real fixed-address MIDI middle values select and display pure BP");}
        }
        std::puts("PASS: shared filter graph agrees with measured DSP, LP/BP/HP shapes, left/right cutoff/resonance gestures and pure midpoint MIDI on all engines");
    }

void runEditorActionsTests(const juce::File&);
void runModulation15Tests(const juce::File&);
void runActivity16Tests(const juce::File&);
void runParts17Tests(const juce::File&);
static void returnFxChecks(const juce::File& delayedEffect,const juce::File& output)
{
    auto processor=std::make_unique<CompanionProcessor>(), reference=std::make_unique<CompanionProcessor>();
    for(auto* p:{processor.get(),reference.get()})
    {
        p->hostingEnabled=true;
        auto layout=p->getBusesLayout();
        layout.inputBuses.getReference(0)=juce::AudioChannelSet::stereo();
        require(p->setBusesLayout(layout),"stereo return test buses");
        p->prepareToPlay(48000,512);
    }
    auto& p=*processor;
    RecorderDevice device;
    device.connected=true;device.name="Test Digitakt";device.inputs.add("DT L");device.inputs.add("DT R");
    device.enabledInputs.setRange(0,2,true);
    p.setRecorderDevice(device);
    RecorderLane lane;lane.name="Dry DT";lane.bind(0,0,device);
    p.recorderRouting.replace({{lane},true});
    p.monitorEnabled.store(true);
    const auto effects=p.returnRack.discover(delayedEffect);
    require(effects.size()==1&&p.loadPlugin(1,effects.front(),CompanionProcessor::returnFxTrack).isEmpty(),
        "load a stereo return effect with a real reported delay");
    p.returnRack.control(1,0,.375f);
    const auto savedGain=p.returnRack.instance(1)->getParameters()[0]->getValue();
    p.setReturnFxBypass(1,true);
    const auto project=p.state();
    auto restored=std::make_unique<CompanionProcessor>();
    restored->hostingEnabled=true;
    require(restored->restore(project)&&restored->returnRack.loaded(1)&&restored->returnFxBypassed(1)
        &&restored->returnRack.instance(1)->getParameters()[0]->getValue()==savedGain,
        "project restores return plugin, edited state and bypass");
    p.setReturnFxBypass(1,false);
    p.requestPart(1);
    juce::AudioBuffer<float> silence(2,512);silence.clear();
    juce::MidiBuffer quiet;
    p.processBlock(silence,quiet);
    p.reset();
    auto takeDir=output.getChildFile("return-fx-checks");
    require(p.startRecording(takeDir).wasOk(),"start recording dry input and final mix");
    juce::AudioBuffer<float> audio(2,512),native(2,512);
    audio.clear();native.clear();audio.setSample(0,0,.8f);
    juce::MidiBuffer midi;
    midi.addEvent(juce::MidiMessage::noteOn(1,60,(juce::uint8)100),0);
    auto referenceMidi=midi;
    p.processBlock(audio,midi);reference->processBlock(native,referenceMidi);
    const float injected=.8f*.75f;
    for(int i=0;i<512;++i)
    {
        const float synth=i>=64?native.getSample(0,i-64):0.f;
        require(std::abs(audio.getSample(0,i)-synth-(i==64?injected:0.f))<.00001f,
            "return uses its actual 64-sample delay, and other tracks align once");
    }
    require(p.parts->current.load()==1&&p.returnRack.loaded(1),"Part recall leaves return rack loaded");
    p.recorder.stop();
    juce::AudioFormatManager formats;formats.registerBasicFormats();
    auto checkFile=[&](const char* name,int sample,float expected)
    {
        std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(p.recorder.folder().getChildFile(name)));
        require(reader!=nullptr,"return FX recording stem exists");
        juce::AudioBuffer<float> read(2,512);
        require(reader->read(&read,0,512,0,true,true)&&std::abs(read.getSample(0,sample)-expected)<.00001f,
            "recorded device input is dry and Companion Mix has processed return");
    };
    checkFile("01-Dry DT.wav",0,.8f);
    checkFile("Companion-Mix.wav",64,audio.getSample(0,64));
    p.reset();p.setReturnFxBypass(1,true);
    audio.clear();audio.setSample(0,0,.8f);midi.clear();p.processBlock(audio,midi);
    require(std::abs(audio.getSample(0,0)-.8f)<.00001f,"bypassing the insert removes its delay and keeps the dry return");
    const auto delayed=std::dynamic_pointer_cast<ClapProcessor>(p.returnRack.instance(1));
    using ChangeDelay=void(*)(const clap_plugin_t*,unsigned);
    auto* extension=static_cast<const ChangeDelay*>(delayed->nativePlugin()->get_extension(delayed->nativePlugin(),"org.dtx.test.change-latency"));
    require(extension!=nullptr,"dynamic latency fixture extension");
    (*extension)(delayed->nativePlugin(),128);
    pump();
    p.setReturnFxBypass(1,false);
    p.alignmentMs.store(1);
    p.reset();reference->reset();
    audio.clear();native.clear();audio.setSample(0,48,.8f);
    midi.clear();midi.addEvent(juce::MidiMessage::noteOn(1,60,(juce::uint8)100),0);
    referenceMidi=midi;
    p.processBlock(audio,midi);reference->processBlock(native,referenceMidi);
    for(int i=0;i<512;++i)
        require(std::abs(audio.getSample(0,i)-(i>=176?native.getSample(0,i-176):0.f)-(i==176?injected:0.f))<.00001f,
            "changed return latency and measured hardware offset align in the same block");
    p.alignmentMs.store(0);
    p.setReturnFxBypass(1,true);
    PluginRack rack;
    require(rack.load(1,effects.front()).isEmpty(),"load dynamic insert fixture");
    const auto insert=std::dynamic_pointer_cast<ClapProcessor>(rack.instance(1));
    (*extension)(insert->nativePlugin(),128);
    pump();
    PluginRack::Mix mix {};
    mix[0]=2.f/3.f;mix[3]=1;mix[4]=.5f;mix[inserts::wet(1)]=.5f;
    audio.clear();audio.setSample(0,0,.8f);midi.clear();
    int samples=0;
    rack.process(audio,midi,false,mix,nullptr,{},nullptr,nullptr,false,&samples);
    require(samples==128,"rack reports the updated latency");
    for(int i=0;i<512;++i)
        require(std::abs(audio.getSample(0,i)-(i==128?.6f:0.f))<.00001f,"both dry and wet arrive at the updated latency");
    require(p.loadPlugin(1,effects.front(),0).isEmpty(),"load delayed effect on a Companion engine");
    const auto engineFx=std::dynamic_pointer_cast<ClapProcessor>(p.rackForTrack(0).instance(1));
    (*extension)(engineFx->nativePlugin(),128);
    pump();
    p.reset();reference->reset();
    audio.clear();native.clear();audio.setSample(0,0,.8f);
    midi.clear();midi.addEvent(juce::MidiMessage::noteOn(1,60,(juce::uint8)100),0);
    referenceMidi=midi;
    p.processBlock(audio,midi);reference->processBlock(native,referenceMidi);
    for(int i=0;i<512;++i)
        require(std::abs(audio.getSample(0,i)-(i>=128?.5f*native.getSample(0,i-128):0.f)-(i==128?.8f:0.f))<.00001f,
            "a live engine latency change delays the monitored Digitakt return by the matching amount");
    p.selectTrack(7);p.setPage(0);
    PixelEditor editor(p);
    auto pos=editor.coreToView({310.f,47.f});const auto now=juce::Time::getCurrentTime();
    const juce::MouseEvent click(juce::Desktop::getInstance().getMainMouseSource(),pos,
        juce::ModifierKeys::leftButtonModifier,1,0,0,0,0,&editor,&editor,now,pos,now,1,false);
    editor.mouseDown(click);
    require(p.page.load()==CompanionProcessor::returnFxPage&&editor.findChildWithID("open-plugin-1")->isVisible(),
        "return mixer button opens chain with the plugin editor shortcut");
    auto image=editor.createComponentSnapshot(editor.getLocalBounds());
    juce::MemoryOutputStream png;
    require(juce::PNGImageFormat().writeImageToStream(image,png)&&output.getChildFile("dt-return-fx.png")
        .replaceWithData(png.getData(),png.getDataSize()),"write DT Return FX preview");
}
int main(int argc,char** argv)
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    juce::ScopedJuceInitialiser_GUI gui;
    if(argc==3&&juce::String(argv[1])=="--gui")
    {
        auto stage=[](const char* s){std::puts(s);std::fflush(stdout);};
        stage("Discovering native plugin");PluginRack rack;rack.prepare(48000,512);auto plugins=rack.discover(juce::File(juce::String::fromUTF8(argv[2])));require(!plugins.empty(),"native smoke plugin discovery");int slot=plugins[0].instrument?0:1;
        stage("Loading native plugin");require(rack.load(slot,plugins[0]).isEmpty(),"native smoke plugin load");
        juce::DocumentWindow owner("Companion native GUI check",juce::Colours::black,0);owner.setBounds(100,100,720,450);owner.setVisible(true);
        stage("Creating floating editor");{HostedEditorWindow floating(rack.instance(slot),&owner);stage("Floating editor created");std::printf("Editor %d x %d; client %d x %d; display scale %.2f\n",floating.pluginEditor()->getWidth(),floating.pluginEditor()->getHeight(),floating.getContentComponent()->getWidth(),floating.getContentComponent()->getHeight(),floating.getPeer()->getPlatformScaleFactor());std::fflush(stdout);for(int i=0;i<900&&floating.isVisible();++i)pump(100);stage("Closing floating editor");}
        stage("PASS: native GUI smoke check");return 0;
    }
    require(argc==5,"CLAP, VST3, effect and preview directory arguments");
    const auto testEffect=juce::File(juce::String::fromUTF8(argv[3]));
    const auto previewFolder=juce::File(juce::String::fromUTF8(argv[4]));
    returnFxChecks(testEffect.getSiblingFile("ClapTestLatency.clap"),previewFolder);
    runEditorActionsTests(juce::File(juce::String::fromUTF8(argv[4])));
    runModulation15Tests(juce::File(juce::String::fromUTF8(argv[4])));
    runActivity16Tests(juce::File(juce::String::fromUTF8(argv[4])));
    runParts17Tests(juce::File(juce::String::fromUTF8(argv[4])));
    filterDisplayChecks(argv);
    {
        auto filter=companion::EnvelopeGraphic::make({.4f,.5f,.6f,.7f},true,{25,55,429,46});
        auto amp=companion::EnvelopeGraphic::make({.4f,.5f,.6f,.7f},false,{25,55,429,46});
        require(std::abs(filter.attack-.322)<.000001&&std::abs(filter.decay-.758)<.000001&&std::abs(filter.release-1.478)<.000001&&std::abs(amp.release-1.968)<.000001,"envelope plots use actual filter/amp DSP stage times");
        require(filter.points[0]==juce::Point<float>(25,101)&&filter.points[1].y==55&&filter.points[2].y==filter.points[3].y&&std::abs(filter.points[2].y-73.4f)<.0001f&&filter.points[4]==juce::Point<float>(454,101),"ADSR plot rises to peak, decays to held sustain and releases to zero");
        require(amp.points==filter.points,"schematic stage widths follow their own control ranges while filter/amp time labels retain their different units");
        for(bool isFilter:{false,true}){auto reference=companion::EnvelopeGraphic::make({.4f,0,.6f,.7f},isFilter,{25,55,429,46});float previous=reference.points[2].x;for(float decay:{.1f,.5f,1.f}){auto changed=companion::EnvelopeGraphic::make({.4f,decay,.6f,.7f},isFilter,{25,55,429,46});require(changed.points[0]==reference.points[0]&&changed.points[1]==reference.points[1]&&changed.points[3]==reference.points[3]&&changed.points[4]==reference.points[4]&&changed.points[2].x>previous,"decay grows independently without moving or reshaping attack/release");previous=changed.points[2].x;}
            auto base=companion::EnvelopeGraphic::make({0,.5f,.6f,0},isFilter,{25,55,429,46});for(float value:{.1f,.5f,1.f}){auto attack=companion::EnvelopeGraphic::make({value,.5f,.6f,0},isFilter,{25,55,429,46});require(std::abs((attack.points[2].x-attack.points[1].x)-(base.points[2].x-base.points[1].x))<.0001f&&attack.points[3]==base.points[3]&&attack.points[4]==base.points[4],"attack edits retain decay width and fixed release geometry");auto release=companion::EnvelopeGraphic::make({0,.5f,.6f,value},isFilter,{25,55,429,46});require(release.points[0]==base.points[0]&&release.points[1]==base.points[1]&&release.points[2]==base.points[2]&&release.points[4]==base.points[4]&&release.points[3].x<base.points[3].x,"release grows from its fixed right anchor without changing attack/decay");}}
        for(bool isFilter:{false,true}){auto reference=companion::EnvelopeGraphic::make({.4f,.5f,0,.7f},isFilter,{25,55,429,46});for(float sustain:{.1f,.5f,1.f}){auto changed=companion::EnvelopeGraphic::make({.4f,.5f,sustain,.7f},isFilter,{25,55,429,46});for(size_t i=0;i<5;++i)require(reference.points[i].x==changed.points[i].x,"sustain changes no horizontal stage boundary");require(changed.points[0].y==reference.points[0].y&&changed.points[1].y==reference.points[1].y&&changed.points[4].y==reference.points[4].y&&changed.points[2].y<reference.points[2].y&&changed.points[2].y==changed.points[3].y,"sustain only lifts the plateau endpoints, preserving attack peak and release end");}}
        for(bool isFilter:{false,true})for(float a:{0.f,1.f})for(float d:{0.f,1.f})for(float s:{0.f,1.f})for(float r:{0.f,1.f}){auto graph=companion::EnvelopeGraphic::make({a,d,s,r},isFilter,{25,55,429,46});for(size_t i=0;i<5;++i){auto pt=graph.points[i];require(std::isfinite(pt.x)&&std::isfinite(pt.y)&&pt.x>=25&&pt.x<=454&&pt.y>=55&&pt.y<=101,"all extreme ADSR shapes stay finite inside the display");if(i)require(pt.x>=graph.points[i-1].x,"ADSR stage positions remain ordered including zero sustain");}}
        auto folder=juce::File(juce::String::fromUTF8(argv[4]));folder.createDirectory();
        for(int engine=0;engine<3;++engine){auto ownedProcessor1=std::make_unique<CompanionProcessor>();auto& p=*ownedProcessor1;p.prepareToPlay(48000,512);p.setTrackEngine(0,engine);p.selectTrack(0);auto editor=std::make_unique<PixelEditor>(p);editor->showPerformance();editor->resized();
            auto event=[&](int x,int y,int flags){auto position=editor->coreToView({(float)x,(float)y});auto time=juce::Time::getCurrentTime();return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(),position,juce::ModifierKeys(flags),1,0,0,0,0,editor.get(),editor.get(),time,position,time,1,false);};
            for(int page:{1,2}){p.setPage(page);for(int slot=0;slot<4;++slot)p.setControl(slot,.25f);auto before=editor->createComponentSnapshot(editor->getLocalBounds());
                for(int slot=0;slot<4;++slot){int index=(page==1?12:16)+slot,x=65+117*slot;auto down=event(x,75,juce::ModifierKeys::leftButtonModifier),up=event(x,62,juce::ModifierKeys::leftButtonModifier);editor->mouseDown(down);editor->mouseDrag(up);editor->mouseUp(up);
                    require(std::abs(p.trackSound[0][(size_t)index]->get()-.35f)<.00001f&&p.controlCC(slot)==(page==1?52:56)+slot,"dragging each ADSR graph column edits the correct parameter and fixed CC on every engine");
                    for(int other=slot+1;other<4;++other)require(p.controlValue(other)==.25f,"graph column gestures leave other stages untouched");
                    auto fine=event(x,49,juce::ModifierKeys::leftButtonModifier|juce::ModifierKeys::shiftModifier);editor->mouseDown(up);editor->mouseDrag(fine);editor->mouseUp(fine);require(std::abs(p.controlValue(slot)-(.35f+13.f/900))<.00001f,"ADSR graph retains Shift fine adjustment");
                    editor->mouseDoubleClick(down);require(p.trackSound[0][(size_t)index]->get()==p.controlParameter(slot)->getDefaultValue(),"ADSR graph column double click restores its actual parameter default");p.setControl(slot,.4f+slot*.12f);
                }
                auto after=editor->createComponentSnapshot(editor->getLocalBounds());const juce::Image::BitmapData beforePixels(before,juce::Image::BitmapData::readOnly),afterPixels(after,juce::Image::BitmapData::readOnly);int changed=0;for(int y=110;y<204;++y)for(int x=50;x<910;++x)changed+=beforePixels.getPixelColour(x+2*PixelEditor::bezelWidth,y+2*PixelEditor::railHeight)!=afterPixels.getPixelColour(x+2*PixelEditor::bezelWidth,y+2*PixelEditor::railHeight);require(changed>100,"actual upper-row envelope graphic changes after stage edits");
                juce::FileOutputStream out(folder.getChildFile(juce::String(page==1?"envelope-filter-":"envelope-amp-")+juce::String(engine)+".png"));out.setPosition(0);out.truncate();juce::PNGImageFormat().writeImageToStream(after,out);
            }
        }
        std::puts("PASS: independent ADSR stage geometry, actual time labels, all extremes, four stage gestures/fine/reset and unchanged CCs across native engines");
    }
    {
        ModulationCurve curve;for(int i=0;i<5;++i){auto point=curve.snapshot().points[(size_t)i];curve.movePoint(i,point.x,.2f);}curve.lfos[0].target.store(4);curve.lfos[0].wave.store(3);curve.lfos[0].amount.store(.25f);
        require(curve.effectiveSnapshot().points[1].y==.2f,"before the first audio callback an active LFO never displays the unrelated default curve");
        curve.advance(512,48000,0,false,false);require(std::abs(curve.effectiveSnapshot().points[1].y-.45f)<.00001f,"preview shows current LFO displacement");curve.movePoint(1,.2f,.4f);int added=curve.addPoint(.1f,.3f);auto effective=curve.effectiveSnapshot();require(added==1&&effective.count==6&&effective.points[1].y==.3f&&std::abs(effective.points[2].y-.65f)<.00001f,"editing and inserting vertices immediately uses the latest base geometry and stable LFO target before audio advances");
        curve.restart();require(curve.effectiveSnapshot().points[2].y==.4f,"restart clears old LFO preview offsets immediately");
        auto ownedProcessor2=std::make_unique<CompanionProcessor>();auto& p=*ownedProcessor2;p.prepareToPlay(48000,512);auto editor=std::make_unique<PixelEditor>(p);p.selectTrack(4);p.setPage(0);editor->showPerformance();editor->resized();auto folder=juce::File(juce::String::fromUTF8(argv[4]));
        for(int track:{4,5}){p.selectTrack(track);p.setPage(0);auto& mod=p.currentModulation();mod.movePoint(1,.2f,.4f);mod.lfos[0].target.store(4);mod.lfos[0].wave.store(3);mod.lfos[0].amount.store(.3f);mod.advance(512,48000,0,false,false);auto before=juce::JSON::toString(mod.save());auto visible=editor->createComponentSnapshot(editor->getLocalBounds());
            auto position=editor->coreToView({416,200});auto time=juce::Time::getCurrentTime();juce::MouseEvent click(juce::Desktop::getInstance().getMainMouseSource(),position,juce::ModifierKeys::leftButtonModifier,1,0,0,0,0,editor.get(),editor.get(),time,position,time,1,false);editor->mouseDown(click);editor->mouseUp(click);auto hidden=editor->createComponentSnapshot(editor->getLocalBounds());int muted=0,whiteVisible=0,whiteHidden=0;for(int y=100;y<304;++y)for(int x=50;x<910;++x){muted+=visible.getPixelAt(x+2*PixelEditor::bezelWidth,y+2*PixelEditor::railHeight)==juce::Colour(0xffb8a31d)&&hidden.getPixelAt(x+2*PixelEditor::bezelWidth,y+2*PixelEditor::railHeight)!=juce::Colour(0xffb8a31d);whiteVisible+=visible.getPixelAt(x+2*PixelEditor::bezelWidth,y+2*PixelEditor::railHeight)==juce::Colours::white;whiteHidden+=hidden.getPixelAt(x+2*PixelEditor::bezelWidth,y+2*PixelEditor::railHeight)==juce::Colours::white;}require(muted>100&&juce::Colour(0xffb8a31d).getBrightness()>juce::Colour(0xff7b6a0b).getBrightness()+.15f&&whiteVisible==whiteHidden&&juce::JSON::toString(mod.save())==before&&std::abs(mod.effectiveSnapshot().points[1].y-.7f)<.00001f,"preview toggle hides solid muted-yellow overlay with no added white pixels without altering saved curve, LFO settings or effective output on either editor");
            for(bool show:{true,false}){juce::FileOutputStream out(folder.getChildFile("curve-preview-"+juce::String(track-3)+(show?"-on.png":"-off.png")));out.setPosition(0);out.truncate();juce::PNGImageFormat().writeImageToStream(show?visible:hidden,out);}
        }
        std::puts("PASS: fresh LFO preview geometry before audio/after edits and insertions, restart, independent visual-only hide toggle on both curves");
    }
    {
        auto ownedProcessor3=std::make_unique<CompanionProcessor>();auto& p=*ownedProcessor3;p.prepareToPlay(48000,512);p.selectTrack(4);auto editor=std::make_unique<PixelEditor>(p);editor->showPerformance();editor->resized();
        auto click=[&](int x,int y){auto position=editor->coreToView({(float)x,(float)y});auto time=juce::Time::getCurrentTime();juce::MouseEvent event(juce::Desktop::getInstance().getMainMouseSource(),position,juce::ModifierKeys::leftButtonModifier,1,0,0,0,0,editor.get(),editor.get(),time,position,time,1,false);editor->mouseDown(event);editor->mouseUp(event);};
        auto before=juce::JSON::toString(p.modulation.save());require(p.pageCount(4)==9,"mod editor has nine pages across four sections");
        click(65,282);require(p.page.load()==1,"reclick CURVE opens its rate/setup page");click(65,282);require(p.page.load()==0,"reclick CURVE returns to designer");
        click(182,282);require(p.page.load()==2,"ASSIGN opens route page one");click(182,282);require(p.page.load()==3,"ASSIGN toggles route page two in the same tab");
        click(299,282);require(p.page.load()==4,"LFO opens source one");click(299,282);require(p.page.load()==5,"LFO toggles source two in the same tab");click(182,282);require(p.page.load()==3,"sections remember their last subpage");click(299,282);require(p.page.load()==5,"returning to LFO retains source two");click(416,282);click(416,282);require(p.page.load()==6,"MIDI remains a single page");
        require(juce::JSON::toString(p.modulation.save())==before,"section navigation never changes modulation or groove settings");
        p.selectTrack(5);click(299,282);require(p.page.load()==4,"each curve has independent section subpage memory");
        p.selectTrack(4);p.setPage(0);require(p.controlName(0)=="BEND"&&p.controlName(1)=="POINT X"&&p.controlName(2)=="POINT Y"&&!p.controlEnabled(3),"designer has vertex controls and no rate knob");require(p.controlCC(0)==89&&p.controlCC(1)==57&&p.controlCC(2)==73,"moved vertex knobs retain stable per-vertex CCs");p.setControl(0,1);require(p.modulation.snapshot().points[1].bend==1,"new bend position edits the selected actual vertex");
        p.setPage(1);float rate=p.modulation.speed.load();for(int choice=0;choice<30;++choice){p.setControl(1,choice/29.f);require(p.modulation.sync.load()==(choice>=15)&&ModulationCurve::multiplierValue(p.modulation.multiplier.load())==ModulationCurve::multiplierValue((choice%15)/14.f),"combined MULT visits all fifteen FREE and fifteen BPM factors");require(std::abs(p.controlValue(1)-choice/29.f)<.00001f&&p.modulation.speed.load()==rate,"combined MULT round trips without changing base rate");}
        require(p.controlCC(0)==16&&p.controlCC(1)==96&&p.controlExtraCC(1)==26&&p.controlCC(2)==24&&p.controlCC(3)==25&&p.controlCC(4)==27,"curve page two reports fixed rate/setup CCs including multiplier mode CC");p.setControl(0,11.f/127);p.setControl(1,21.f/29);p.modulation.restart();p.modulation.advance(256,48000,0,true,true);p.modulation.advance(256,48000,1.5,true,true);require(std::abs(p.modulation.phase.load()-.5)<.00001,"BPM multiplier range drives an actual three-beat curve");
        p.setPage(4);p.modulation.lfos[0].enabled.store(false);p.setControl(0,11.f/127);p.setControl(1,22.f/29);p.setControl(7,1);require(p.modulation.lfos[0].enabled.load()&&p.modulation.lfos[0].amount.load()==1&&p.modulation.lfoCycleBeats(0)==1.5,"visible LFO rate/multiplier/amount control actual source and reactivate old bypassed projects");require(p.controlCC(1)==97&&p.controlExtraCC(1)==107&&p.controlCC(7)==103&&p.controlEnabled(4)&&p.controlName(4)=="ENGINE","LFO one has its own multiplier and amount, with no Active or Sync knob");
        p.setPage(5);p.setControl(1,4.f/29);require(!p.modulation.lfos[1].sync.load()&&ModulationCurve::multiplierValue(p.modulation.lfos[1].multiplier.load())==1./3&&p.modulation.lfos[0].sync.load(),"LFO two multiplier is independent of LFO one");require(p.controlCC(1)==98&&p.controlExtraCC(1)==115&&p.controlCC(7)==111,"LFO two keeps its separate fixed addresses");
        p.selectTrack(7);juce::AudioBuffer<float> audio(2,512);juce::MidiBuffer midi;midi.addEvent(juce::MidiMessage::controllerEvent(13,96,0),0);midi.addEvent(juce::MidiMessage::controllerEvent(13,26,0),0);midi.addEvent(juce::MidiMessage::controllerEvent(14,97,127),0);midi.addEvent(juce::MidiMessage::controllerEvent(14,107,127),0);midi.addEvent(juce::MidiMessage::controllerEvent(13,103,0),0);p.processBlock(audio,midi);require(!p.modulation.sync.load()&&p.modulation.multiplier.load()==0&&p.modulation.lfos[0].amount.load()==-1&&p.modulation2.lfos[0].multiplier.load()==1&&p.modulation2.lfos[0].sync.load(),"original multiplier/sync/amount CCs retain function off-page on both curves");
        p.selectTrack(4);p.setPage(5);auto saved=p.state(false);auto ownedProcessor4=std::make_unique<CompanionProcessor>();auto& restored=*ownedProcessor4;require(restored.restore(saved)&&restored.page.load()==5,"new section page state round trips");auto old=saved.clone();old.getDynamicObject()->setProperty("layoutVersion",7);old["trackPages"].getArray()->set(4,6);old["trackPages"].getArray()->set(5,7);require(restored.restore(old)&&restored.page.load()==1,"old RATE page migrates to CURVE two");restored.selectTrack(5);require(restored.page.load()==6,"old MIDI page migrates to its single new section");
        auto folder=juce::File(juce::String::fromUTF8(argv[4]));folder.createDirectory();for(int page=0;page<9;++page){p.setPage(page);auto image=editor->createComponentSnapshot(editor->getLocalBounds());juce::FileOutputStream out(folder.getChildFile("sections-"+juce::String(page)+".png"));out.setPosition(0);out.truncate();juce::PNGImageFormat().writeImageToStream(image,out);}
        std::puts("PASS: actual section clicks, page toggles, independent subpage memory, combined multiplier clock mode, fixed CC compatibility and page migration");
    }
    {
        for(int engine=0;engine<3;++engine){auto ownedProcessor5=std::make_unique<CompanionProcessor>();auto& p=*ownedProcessor5;auto ownedProcessor6=std::make_unique<CompanionProcessor>();auto& reference=*ownedProcessor6;for(auto* synth:{&p,&reference}){synth->prepareToPlay(48000,512);synth->setTrackEngine(0,engine);synth->selectTrack(0);synth->setPage(1);}for(int k=0;k<4;++k){float envelope=.12f+k*.19f,filter=.22f+k*.17f;p.setControl(k,envelope);p.setControl(k+4,filter);reference.trackSound[0][(size_t)(12+k)]->setValueNotifyingHost(envelope);reference.trackSound[0][(size_t)(8+k)]->setValueNotifyingHost(filter);require(p.controlCC(k)==52+k&&p.controlCC(k+4)==48+k,"filter ADSR moves above filter controls without changing any CC");require(p.controlParameter(k)==p.trackSound[0][(size_t)(12+k)]&&p.controlParameter(k+4)==p.trackSound[0][(size_t)(8+k)],"new filter rows keep original automation parameter identities");}double actual=render(p),expected=render(reference);require(actual>.0001&&std::abs(actual-expected)<.00001,"all three engines render filter UI edits identically to their actual DSP parameters");p.selectTrack(0);p.setPage(1);auto editor=std::make_unique<PixelEditor>(p);editor->showPerformance();auto image=editor->createComponentSnapshot(editor->getLocalBounds());juce::FileOutputStream out(juce::File(juce::String::fromUTF8(argv[4])).getChildFile("filter-rows-"+juce::String(engine)+".png"));juce::PNGImageFormat().writeImageToStream(image,out);}
        std::puts("PASS: ADSR upper row and cutoff/resonance/type/env lower row preserve native DSP, MIDI and automation IDs for all three engines");
    }

    {
        ModulationCurve curve;auto original=curve.snapshot();int originalId=original.points[1].id;int inserted=curve.addPoint(.1f,.4f);require(inserted==1,"vertex can be inserted ahead of an existing point");int newId=curve.snapshot().points[1].id;curve.selectedPoint.store(0);curve.queueVertexControl(originalId,0,.3f);curve.queueVertexControl(originalId,1,.25f);curve.queueVertexControl(originalId,2,1);curve.advance(512,48000,0,false,false);auto points=curve.snapshot();bool reached=false,otherUntouched=false;
        for(int i=0;i<points.count;++i){auto p=points.points[(size_t)i];if(p.id==originalId)reached=p.x==.3f&&p.y==.25f&&p.bend==1;if(p.id==newId)otherUntouched=p.y==.4f;}require(reached&&otherUntouched&&curve.selectedPoint.load()==0,"fixed vertex CC edits stable identity without depending on selection or insertion order");
        require(curve.addPoint(.45f,.3f)>=0&&curve.addPoint(.7f,.6f)>=0&&curve.snapshot().count==8&&curve.addPoint(.9f,.2f)<0,"curve capacity is exactly eight vertices");points=curve.snapshot();unsigned ids=0;for(int i=0;i<8;++i)ids|=1u<<points.points[(size_t)i].id;require(ids==255,"all eight vertex IDs are unique");
        curve.lfos[0].target.store(originalId*3);curve.lfos[0].wave.store(3);curve.lfos[0].amount.store(1);curve.lfos[1].target.store(points.points[3].id*3);curve.lfos[1].wave.store(3);curve.lfos[1].amount.store(-1);curve.advance(512,48000,0,false,false);auto effective=curve.effectiveSnapshot();require(effective.points[0].x==0&&effective.points[7].x==1,"LFOs keep endpoint anchors");for(int i=1;i<8;++i)require(effective.points[(size_t)i].x-effective.points[(size_t)i-1].x>=.0049f,"simultaneous opposing X LFOs cannot cross vertices");require(curve.snapshot().points[2].x==points.points[2].x,"LFO geometry does not overwrite base vertices");
        curve.removePoint(2);require(curve.lfos[0].target.load()==-1,"deleting a vertex disconnects LFOs assigned to its identity");
        ModulationCurve bend;for(int k=0;k<2;++k){auto& l=bend.lfos[(size_t)k];l.target.store(5);l.wave.store(3);l.amount.store(.25f);}bend.advance(512,48000,0,false,false);require(bend.effectiveSnapshot().points[1].bend==1&&bend.snapshot().points[1].bend==0,"both LFOs can add to the same vertex bend without changing its base");bend.lfos[0].enabled.store(false);bend.advance(512,48000,0,false,false);require(bend.effectiveSnapshot().points[1].bend==.5f,"each vertex LFO can be disabled independently");bend.lfos[1].amount.store(1);bend.lfos[1].smooth.store(1);bend.restart();bend.advance(480,48000,0,false,false);require(bend.lfoOutput[1].load()>0&&bend.lfoOutput[1].load()<.2f,"LFO smoothing limits a square-wave transition using its time constant");
        ModulationCurve synced;synced.lfos[0].target.store(4);synced.lfos[0].amount.store(.5f);synced.lfos[0].sync.store(true);synced.lfos[0].speed.store(15.f/127);synced.advance(512,48000,8,true,true);synced.advance(512,48000,9,true,true);require(std::abs(synced.lfoOutput[0].load()-.5f)<.00001f,"vertex LFO sync follows beats independently of the curve's free-run mode");synced.advance(512,48000,10,false,true);require(synced.lfoOutput[0].load()==0,"synced LFO restores base geometry when transport stops");
        auto legacy=original.count>0?synced.save():juce::var();legacy.getDynamicObject()->removeProperty("vertexVersion");legacy.getDynamicObject()->removeProperty("lfoVersion");legacy.getDynamicObject()->removeProperty("lfos");juce::Array<juce::var> dense;for(int i=0;i<16;++i){auto* p=new juce::DynamicObject();p->setProperty("x",i/15.f);p->setProperty("y",(i%3)*.4f);p->setProperty("bend",0);dense.add(juce::var(p));}legacy.getDynamicObject()->setProperty("points",dense);ModulationCurve migrated;require(migrated.restore(legacy)&&migrated.snapshot().count==8&&migrated.save()["originalPoints"].size()==16,"older dense curves reduce to eight and preserve all original points for recovery");auto roundtrip=migrated.save();ModulationCurve recovered;require(recovered.restore(roundtrip)&&recovered.save()["originalPoints"].size()==16,"original dense-point backup survives re-save");
        auto invalid=roundtrip.clone();invalid["points"][1].getDynamicObject()->setProperty("id",(int)invalid["points"][0]["id"]);require(!recovered.restore(invalid),"duplicate vertex IDs rejected");
        std::array<bool,120> used {};for(int p=0;p<8;++p)for(int k=0;k<8;++k){int cc=companion::midi::modCC(p,k);if(cc>=0){require(!used[(size_t)cc],"all six modulation pages have distinct static CCs");used[(size_t)cc]=true;}}for(int id=0;id<8;++id)for(int d=0;d<3;++d){int cc=companion::midi::vertexCC(id,d);require(!used[(size_t)cc]&&cc!=32&&cc!=64&&cc<120,"24 fixed vertex CCs avoid every other modulation control");used[(size_t)cc]=true;}
        auto ownedProcessor7=std::make_unique<CompanionProcessor>();auto& p=*ownedProcessor7;p.prepareToPlay(48000,512);p.selectTrack(7);p.modulation.selectedPoint.store(4);juce::AudioBuffer<float> a(2,512);juce::MidiBuffer midi;midi.addEvent(juce::MidiMessage::controllerEvent(13,73,23),0);midi.addEvent(juce::MidiMessage::controllerEvent(14,73,87),0);p.processBlock(a,midi);require(std::abs(p.modulation.snapshot().points[1].y-23.f/127)<.00001&&std::abs(p.modulation2.snapshot().points[1].y-87.f/127)<.00001&&p.modulation.selectedPoint.load()==4,"both curves receive their own per-vertex CCs off-page and off-selection");
        midi.clear();midi.addEvent(juce::MidiMessage::controllerEvent(13,106,32),0);midi.addEvent(juce::MidiMessage::controllerEvent(14,111,0),0);p.processBlock(a,midi);require(std::abs(p.modulation.lfos[0].phaseOffset.load()-32.f/127)<.00001&&p.modulation2.lfos[1].amount.load()==-1&&p.modulation.lfos[1].amount.load()==0,"LFO CC banks route to the correct source and curve independently of the visible page");
        p.modulation2.lfos[1].target.store(4);p.modulation2.lfos[1].amount.store(-.75f);p.modulation2.lfos[1].wave.store(2);p.modulation2.lfos[1].smooth.store(.5f);p.selectTrack(5);p.setPage(5);auto project=p.state(false);auto ownedProcessor8=std::make_unique<CompanionProcessor>();auto& restored=*ownedProcessor8;require(restored.restore(project)&&restored.page.load()==5&&restored.modulation2.lfos[1].target.load()==4&&restored.modulation2.lfos[1].amount.load()==-.75f&&restored.modulation2.lfos[1].wave.load()==2,"both LFO configurations and six-page navigation round trip");
        std::puts("PASS: eight stable vertex identities, fixed CCs, independent LFOs, constrained geometry, dense-curve migration and state");
    }
    {
        auto ownedProcessor9=std::make_unique<CompanionProcessor>();auto& dry=*ownedProcessor9;auto ownedProcessor10=std::make_unique<CompanionProcessor>();auto& animated=*ownedProcessor10;for(auto* p:{&dry,&animated}){p->prepareToPlay(48000,512);p->sound[20]->setValueNotifyingHost(0);auto shape=p->modulation.snapshot();for(int i=0;i<shape.count;++i)p->modulation.movePoint(i,shape.points[(size_t)i].x,0);p->modulation.depth.store(1);p->modulation.bipolar.store(false);p->modulation.destination[0].store(20);p->modulation.amount[0].store(1);}
        animated.modulation.lfos[0].target.store(1);animated.modulation.lfos[0].wave.store(3);animated.modulation.lfos[0].speed.store(0);animated.modulation.lfos[0].amount.store(1);require(render(dry)==0&&render(animated)>.01,"vertex LFO changes curve output and actual synth audio");require(animated.sound[20]->get()==0&&animated.modulation.snapshot().points[0].y==0,"vertex LFO preserves synth and curve base values");animated.modulation.lfos[0].enabled.store(false);require(render(animated)==0,"disabling vertex LFO restores base curve audio");
        animated.selectTrack(0);animated.setPage(3);require(animated.isVoicePage()&&animated.controlCC(0)==70&&animated.controlCC(1)==71,"DAW simple synth exposes voice/glide page and fixed CCs");animated.setControl(0,1);animated.setControl(1,std::sqrt(.05f));require(animated.mono[0]->get()&&animated.controlText(1)=="100.0 MS","glide time and mono legato controls use real units");require(animated.getParameters()[196]==animated.mono[0]&&animated.getParameters().size()==213,"new voice parameters append without shifting existing automation ordinals");auto state=animated.state(false);auto ownedProcessor11=std::make_unique<CompanionProcessor>();auto& restored=*ownedProcessor11;require(restored.restore(state)&&restored.mono[0]->get()&&std::abs(restored.glide[0]->get()-std::sqrt(.05f))<.00001f&&!restored.mono[1]->get(),"independent voice/glide settings save per sound track");state.getDynamicObject()->setProperty("layoutVersion",4);require(restored.restore(state)&&!restored.mono[0]->get()&&restored.glide[0]->get()==0,"older projects default to poly with glide off");
        auto directory=juce::File(juce::String::fromUTF8(argv[4]));directory.createDirectory();animated.selectTrack(4);animated.modulation.lfos[0].enabled.store(true);animated.modulation.lfos[0].target.store(4);animated.modulation.lfos[0].amount.store(.35f);animated.modulation.lfos[1].target.store(8);animated.modulation.lfos[1].amount.store(-.5f);animated.modulation.advance(512,48000,0,false,false);auto editor=std::make_unique<PixelEditor>(animated);editor->showPerformance();auto snapshot=[&](const juce::String& name){auto image=editor->createComponentSnapshot(editor->getLocalBounds());juce::FileOutputStream out(directory.getChildFile(name));out.setPosition(0);out.truncate();juce::PNGImageFormat().writeImageToStream(image,out);};
        for(int page=0;page<9;++page){animated.setPage(page);snapshot("vertex-"+juce::String(page)+".png");}animated.selectTrack(0);animated.setPage(3);snapshot("synth-voice.png");
        std::puts("PASS: audible vertex modulation, base preservation, glide controls/automation/state and rendered six-page editors");
    }
    {
        std::array<bool,120> used {};for(int i=0;i<40;++i){int code=companion::midi::nativeCC(i);require(code<120&&!used[(size_t)code]&&code!=32&&code!=64,"native parameter CC addresses are unique and avoid bank/sustain controllers");used[(size_t)code]=true;require(companion::midi::nativeParameter(code)==i,"fixed CC map reverses to exact native parameter");}
        for(int code=72;code<=95;++code)require(!used[(size_t)code],"FX, macro and mix banks do not collide with native parameters");
        std::array<bool,120> curveCC {};for(int page=0;page<4;++page)for(int k=0;k<8;++k){int c=companion::midi::modCC(page,k);if(c<0)continue;require(!curveCC[(size_t)c],"all modulation pages have distinct knob CCs");curveCC[(size_t)c]=true;}
        auto ownedProcessor12=std::make_unique<CompanionProcessor>();auto& groove=*ownedProcessor12;auto ownedProcessor13=std::make_unique<CompanionProcessor>();auto& reference=*ownedProcessor13;groove.prepareToPlay(48000,512);reference.prepareToPlay(48000,512);reference.setPage(2);juce::AudioBuffer<float> a(2,512),b(2,512);
        for(int block=0;block<24;++block)
        {
            groove.selectTrack(block%8);groove.setPage(block%4);juce::MidiBuffer input;if(block==0)input.addEvent(juce::MidiMessage::noteOn(1,60,(juce::uint8)100),0);
            input.addEvent(juce::MidiMessage::controllerEvent(1,48,30+block*3),0);input.addEvent(juce::MidiMessage::controllerEvent(1,16,block*5),0);input.addEvent(juce::MidiMessage::controllerEvent(1,56,block*2),0);auto copy=input;groove.processBlock(a,input);reference.processBlock(b,copy);
            for(int c=0;c<2;++c)for(int s=0;s<512;++s)require(std::abs(a.getSample(c,s)-b.getSample(c,s))<.000001f,"the same parameter-lock groove sounds identical on every selected track/page");
            require(std::abs(groove.sound[8]->get()-(30+block*3)/127.f)<.00001f,"filter CC continues updating cutoff on unrelated pages");
        }
        auto old=groove.state(false);old.getDynamicObject()->setProperty("layoutVersion",3);for(const char* key:{"modulation","modulation2"}){auto mod=old[key];mod.getDynamicObject()->removeProperty("routeVersion");mod.getDynamicObject()->removeProperty("midiChannel");mod["routes"].getArray()->removeRange(4,4);for(auto& r:*mod["routes"].getArray())r.getDynamicObject()->setProperty("amount",.35);}
        auto ownedProcessor14=std::make_unique<CompanionProcessor>();auto& migrated=*ownedProcessor14;require(migrated.restore(old)&&migrated.modulation.targetTrack[1].load()==1&&migrated.modulation.destination[4].load()==-1&&std::abs(migrated.modulation.amount[0].load()-.35f)<.00001f&&migrated.modulation2.channel.load()==14,"0.5 curves migrate positive amounts and track targets without changing their sound");
        std::puts("PASS: unique fixed CC maps, page-independent audible parameter locks and four-route migration");
    }
    {
        for(float position:{0.f,.5f,64.f/127.f,1.f})
        {
            auto ownedProcessor15=std::make_unique<CompanionProcessor>();auto& p=*ownedProcessor15;auto ownedProcessor16=std::make_unique<CompanionProcessor>();auto& reference=*ownedProcessor16;p.prepareToPlay(48000,512);reference.prepareToPlay(48000,512);p.selectTrack(4);p.setPage(2);p.setControl(4,position);float amount=p.modulation.amount[0].load();require(amount==(position==0?-1.f:position==1?1.f:0.f),"modulation amount has negative/zero/positive endpoints and exact MIDI centre");
            auto shape=p.modulation.snapshot();for(int i=0;i<shape.count;++i)p.modulation.movePoint(i,shape.points[(size_t)i].x,1);p.modulation.destination[0].store(20);p.modulation.depth.store(.25f);p.modulation.bipolar.store(false);p.sound[20]->setValueNotifyingHost(.5f);reference.sound[20]->setValueNotifyingHost(.5f+.25f*amount);double actual=render(p),expected=render(reference);require(std::abs(actual-expected)<.001,"negative and positive route amounts invert/scale real DSP modulation");
        }
        auto ownedProcessor17=std::make_unique<CompanionProcessor>();auto& p=*ownedProcessor17;auto ownedProcessor18=std::make_unique<CompanionProcessor>();auto& reference=*ownedProcessor18;p.prepareToPlay(48000,512);reference.prepareToPlay(48000,512);p.sound[20]->setValueNotifyingHost(0);reference.sound[20]->setValueNotifyingHost(.32f);auto shape=p.modulation.snapshot();for(int i=0;i<shape.count;++i)p.modulation.movePoint(i,shape.points[(size_t)i].x,1);p.modulation.depth.store(.04f);p.modulation.bipolar.store(false);
        for(int r=0;r<8;++r){p.modulation.targetTrack[(size_t)r].store(0);p.modulation.destination[(size_t)r].store(20);p.modulation.amount[(size_t)r].store(1);}require(std::abs(render(p)-render(reference))<.001,"all eight freely assignable routes can target one sound track and sum correctly");
        p.selectTrack(4);p.setPage(3);p.modulation.targetTrack[7].store(3);p.modulation.destination[7].store(47);p.modulation.amount[7].store(-.9f);auto state=p.state(false);auto ownedProcessor19=std::make_unique<CompanionProcessor>();auto& restored=*ownedProcessor19;require(restored.restore(state)&&restored.page.load()==3&&restored.modulation.targetTrack[7].load()==3&&restored.modulation.destination[7].load()==47&&restored.modulation.amount[7].load()==-.9f,"second assignment page saves arbitrary track/FX/negative amount");
        auto malformed=state.clone();malformed["modulation"]["routes"][7].getDynamicObject()->setProperty("track",4);require(!restored.restore(malformed),"invalid free-route target is rejected");
        std::puts("PASS: bipolar amounts, exact centre, eight routes per curve, same-track sums and second assignment page state");
    }
    {
        struct Sink final : juce::MidiInputCallback
        {
            juce::MidiBuffer received;
            void handleIncomingMidiMessage(juce::MidiInput*,const juce::MidiMessage& msg) override
            {
                received.addEvent(msg,received.getNumEvents()*35);
            }
        } sink;
        companion::MidiFeed keys(sink),sync(sink);
        sync.sync.store(true);
        for(auto* port:{&keys,&sync})
        {
            port->handleIncomingMidiMessage(nullptr,juce::MidiMessage::noteOn(1,63,(juce::uint8)90));
            port->handleIncomingMidiMessage(nullptr,juce::MidiMessage::controllerEvent(1,16,56));
            port->handleIncomingMidiMessage(nullptr,juce::MidiMessage::midiStart());
            port->handleIncomingMidiMessage(nullptr,juce::MidiMessage::midiClock());
        }
        require(sink.received.getNumEvents()==6,"both controllers deliver notes and CC, only one delivers sync");
        companion::MidiPorts config;
        auto settings=juce::JSON::parse(R"({"midiInput":"keys","midiOutput":"synth"})");
        config.read(settings);
        require(config.inputs.size()==1&&config.syncInput=="keys"&&config.controlOut=="synth"&&config.clockOut=="synth"&&!config.relay,"legacy MIDI ports migrate with shared output and no echo");
        require(config.autoChannel==0,"legacy configs default Auto to Off");
        config.autoChannel=16;config.pageControlChannel=8;config.pageControlFirstCC=112;
        config.enable("second",true);config.syncInput="second";config.clockOut="usb";config.relay=true;
        config.write(*settings.getDynamicObject());
        companion::MidiPorts loaded;loaded.read(juce::JSON::parse(juce::JSON::toString(settings)));
        require(loaded.autoChannel==16&&loaded.pageControlChannel==8&&loaded.pageControlFirstCC==112&&loaded.inputs==config.inputs&&loaded.syncInput=="second"&&loaded.clockOut=="usb"&&loaded.controlOut=="synth"&&loaded.relay,"multi-input and independent USB routing persists");
        loaded.enable("second",false);require(loaded.syncInput=="keys","removing clock source selects remaining input");
        struct Port
        {
            int calls=0;
            juce::MidiBuffer sent;
            void sendBlockOfMessages(const juce::MidiBuffer& data,double,double rate)
            {
                require(rate==48000,"MIDI scheduled from audio sample rate");
                ++calls;sent=data;
            }
        } data,clock;
        auto proc=std::make_unique<CompanionProcessor>();proc->hostingEnabled=true;
        proc->prepareToPlay(48000,512);
        auto* target=&clock;
        proc->sendMidiBlock=[&](auto& cc,const auto& timing,double rate){companion::sendMidi(&data,target,cc,timing,rate);};
        juce::AudioBuffer<float> audio(2,512);
        auto input=sink.received;
        proc->processBlock(audio,input);
        require(input.isEmpty()&&!data.calls&&!clock.calls,"no raw echo or sync forwarding by default");
        proc->relayClock.store(true);
        proc->hardware.edit(0,0,.7f);
        proc->processBlock(audio,sink.received);
        require(clock.calls==1&&clock.sent.getNumEvents()==2&&data.calls==1&&data.sent.getNumEvents()==1,"clock out is separate from controls");
        for(auto e:data.sent)require(e.getMessage().isController(),"control output gets CC only");
        for(auto e:clock.sent)require(e.getMessage().isMidiStart()?e.samplePosition==140:e.getMessage().isMidiClock()&&e.samplePosition==175,"external timing and positions forwarded");
        proc->transport.source.store(TransportClock::companion);proc->transport.requestStart();
        proc->processBlock(audio,input);
        require(clock.calls==2&&data.calls==1&&clock.sent.getNumEvents()==2,"internal start and pulse sent only to USB");
        target=&data;proc->transport.requestStop();proc->hardware.edit(0,0,.3f);
        proc->processBlock(audio,input);
        int ccCount=0,stops=0,ticks=0;
        for(auto event:data.sent)
        {
            auto msg=event.getMessage();
            ccCount+=msg.isController();stops+=msg.isMidiStop();ticks+=msg.isMidiClock();
        }
        require(data.calls==2&&ccCount==1&&stops==1&&ticks==1&&clock.calls==2,"shared port sends a single CC, stop and free-running clock in one block");
        target=nullptr;proc->transport.requestStart();proc->processBlock(audio,input);
        require(data.calls==2&&clock.calls==2,"clock off does not fall back to control port");
        companion::MidiPorts blank;
        MidiPortSettings panel(*proc,blank,[]{},[](auto&){return false;});
        companion::Preferences preferences;
        preferences.setSize(760,684);
        preferences.addTab("MIDI I/O",juce::Colours::black,&panel,false);
        for(int i=0;i<4;++i)
        {
            auto* box=dynamic_cast<juce::ComboBox*>(panel.findChildWithID("engine-channel-"+juce::String(i+1)));
            require(box&&box->getSelectedId()==proc->channel(i),"MIDI panel displays each engine receive channel");
            box->setSelectedId(9+i,juce::sendNotificationSync);
            require(proc->channel(i)==9+i,"MIDI panel sets its own track channel");
        }
        auto* selector=dynamic_cast<juce::ComboBox*>(panel.findChildWithID("auto-channel"));
        require(selector&&selector->getNumItems()==17&&selector->getSelectedId()==1,"Auto offers Off and all sixteen channels");
        selector->setSelectedId(9,juce::sendNotificationSync);
        require(blank.autoChannel==8&&proc->autoChannel.load()==8,"Auto selector updates session and audio thread");
        proc->selectTrack(1);
        auto image=panel.createComponentSnapshot(panel.getLocalBounds());
        juce::FileOutputStream stream(juce::File(juce::String::fromUTF8(argv[4])).getChildFile("midi-ports.png"));
        stream.setPosition(0);stream.truncate();juce::PNGImageFormat().writeImageToStream(image,stream);
        std::puts("PASS: multi-input sync isolation, external relay, USB clock, shared or disabled ports, migration and MIDI I/O panel");
    }
    {
        autoChannelChecks();
        pageControlChecks(juce::File(juce::String::fromUTF8(argv[4])));
        // Exercise the same JUCE delivery thread used by MidiOutput without
        // transmitting to an instrument. A fake port that ignores timestamps
        // cannot detect a QPC/timeGetTime mismatch on Windows.
        struct TimedPort
        {
            std::vector<juce::uint32> ticks;
            int starts=0,stops=0,controls=0;
            juce::ScheduledEventThread<juce::MidiMessage> thread{[this](const auto& m){
                if(m.isMidiClock())ticks.push_back(juce::Time::getMillisecondCounter());
                if(m.isMidiStart())++starts;
                if(m.isMidiStop())++stops;
                if(m.isController())++controls;
            }};
            void sendBlockOfMessages(const juce::MidiBuffer& buffer,double start,double rate)
            {
                for(auto event:buffer)
                {
                    auto m=event.getMessage();
                    m.setTimeStamp(start+1000.*event.samplePosition/rate);
                    thread.addEvent(m);
                }
            }
        } port;
        TransportClock transport;
        transport.source.store(TransportClock::companion);transport.setTempo(148);transport.requestStart();
        juce::MidiBuffer timing,data;
        port.thread.start();
        const auto start=juce::Time::getMillisecondCounter();
        for(int k=0;k<100;++k)
        {
            juce::Time::waitForMillisecondCounter(start+10*k);
            if(k==50)transport.requestStop();
            transport.advance(441,44100,timing);
            data.clear();if(k%5==0)data.addEvent(juce::MidiMessage::controllerEvent(1,23,42),0);
            companion::sendMidi(&port,&port,data,timing,44100);
        }
        juce::Thread::sleep(80);
        port.thread.stop();
        require(port.ticks.size()==60&&port.starts==1&&port.stops==1&&port.controls==20,"148 BPM clock and shared CCs reach scheduler throughout Stop");
        auto first=port.ticks.front()-start;
        double spacing=(port.ticks.back()-port.ticks.front())/59.;
        int gap=0;
        for(size_t i=1;i<port.ticks.size();++i)gap=juce::jmax(gap,int(port.ticks[i]-port.ticks[i-1]));
        std::printf("CLOCK: first %u ms, mean %.3f ms, max gap %d ms, QPC minus scheduler %.1f ms\n",first,spacing,gap,juce::Time::getMillisecondCounterHiRes()-juce::Time::getMillisecondCounter());
        require(first<100&&std::abs(spacing-60000./(148*24))<1.0,"real scheduler clock time base and rate");
        transport.requestStart();transport.advance(441,44100,timing);
        transport.resumeOutput();transport.advance(441,44100,timing);
        require(!timing.isEmpty()&&(*timing.begin()).getMessage().isMidiContinue(),"reconnected clock port gets Continue without resetting the running master");
        transport.resumeOutput();transport.requestStop();transport.advance(441,44100,timing);
        for(auto event:timing)require(!event.getMessage().isMidiContinue(),"user stop takes priority over reconnect");
    }
    {
        TransportClock master;master.source.store(TransportClock::companion);master.setTempo(120);master.requestStart();int pulses=0,starts=0;juce::MidiBuffer out;
        for(int block=0;block<96;++block){master.advance(500,48000,out);for(auto e:out){if(e.getMessage().isMidiClock())++pulses;if(e.getMessage().isMidiStart())++starts;require(e.samplePosition>=0&&e.samplePosition<500,"clock events have valid sample positions");}}
        require(pulses==48&&starts==1&&master.running.load()&&std::abs(master.beat.load()-2)<.00001,"120 BPM master generates exactly 24 PPQN with start and sample-time beats");master.requestStop();master.advance(512,48000,out);bool stopped=false;for(auto e:out)stopped|=e.getMessage().isMidiStop();require(stopped&&!master.running.load(),"master stop is emitted once");master.requestContinue();master.advance(512,48000,out);require(master.running.load(),"master continue resumes transport");
        auto saved=master.save();TransportClock restored;require(restored.restore(saved)&&!restored.running.load(),"clock source/tempo restore without automatically starting hardware");restored.advance(512,48000,out);for(auto e:out)require(e.getMessage().isMidiClock(),"restoring master sends no start/continue command");
        saved.getDynamicObject()->setProperty("source",0);require(master.restore(saved),"switching from running master via project restore succeeds");master.advance(512,48000,out);bool restoreStop=false;for(auto e:out)restoreStop|=e.getMessage().isMidiStop();require(restoreStop,"restoring an external-clock project stops the previous running master");
        TransportClock slave;slave.advance(1000,48000,out);slave.input(juce::MidiMessage::midiStart(),0,48000);
        for(int pulse=0;pulse<180;++pulse){double stamp=slave.samplePosition();slave.advance(1000,48000,out);slave.input(juce::MidiMessage::midiClock(),stamp+(pulse%2?20:-20),48000);require(out.isEmpty(),"slave never echoes incoming clock or transport");}
        require(std::abs(slave.bpm.load()-120)<.02&&std::abs(slave.displayBpm.load()-120)<.2,"full-beat tempo estimation and held display reject alternating pulse jitter");
        auto ownedProcessor20=std::make_unique<CompanionProcessor>();auto& p=*ownedProcessor20;p.hostingEnabled=true;p.prepareToPlay(48000,512);p.transport.source.store(TransportClock::companion);p.transport.requestStart();juce::AudioBuffer<float> audio(2,512);juce::MidiBuffer midi;midi.addEvent(juce::MidiMessage::noteOn(1,60,(juce::uint8)100),0);midi.addEvent(juce::MidiMessage::midiStop(),16);p.processBlock(audio,midi);require(p.playing.load(),"master ignores incoming transport feedback");for(auto e:midi)require(e.getMessage().isMidiStart()||e.getMessage().isMidiClock(),"standalone output contains generated transport only, with no raw note echo");
        std::puts("PASS: clock master sample timing, PPQN/start/stop/continue, no input echo, state and jitter-resistant slave tempo");
    }
    {
        auto ownedProcessor21=std::make_unique<CompanionProcessor>();auto& p=*ownedProcessor21;p.hostingEnabled=true;auto layout=p.getBusesLayout();layout.inputBuses.getReference(0)=juce::AudioChannelSet::stereo();require(p.setBusesLayout(layout),"standalone accepts stereo return input");p.prepareToPlay(48000,512);juce::AudioBuffer<float> audio(2,512);juce::MidiBuffer midi;
        auto fill=[&]{for(int i=0;i<512;++i){audio.setSample(0,i,.25f);audio.setSample(1,i,-.5f);}};fill();p.processBlock(audio,midi);require(audio.getMagnitude(0,512)==0,"hardware return monitoring defaults off");
        p.monitorEnabled.store(true);p.monitorGain.store(.5f);fill();p.processBlock(audio,midi);require(audio.getSample(0,100)==.125f&&audio.getSample(1,100)==-.25f,"stereo return preserves channels and applies gain into the shared output");
        p.alignmentMs.store(-10);p.monitorGain.store(1);p.reset();audio.clear();audio.setSample(0,0,.75f);audio.setSample(1,0,.75f);midi.clear();p.processBlock(audio,midi);for(int i=0;i<512;++i)require(std::abs(audio.getSample(0,i)-(i==480?.75f:0))<.000001f,"negative alignment delays hardware return by the requested sample count");
        auto state=p.state(false);auto ownedProcessor22=std::make_unique<CompanionProcessor>();auto& restored=*ownedProcessor22;require(restored.restore(state)&&restored.monitorEnabled.load()&&restored.monitorGain.load()==1&&restored.alignmentMs.load()==-10,"return routing settings round trip");
        auto ownedProcessor23=std::make_unique<CompanionProcessor>();auto& delayed=*ownedProcessor23;auto ownedProcessor24=std::make_unique<CompanionProcessor>();auto& normal=*ownedProcessor24;delayed.hostingEnabled=normal.hostingEnabled=true;delayed.alignmentMs.store(10);delayed.prepareToPlay(48000,512);normal.prepareToPlay(48000,512);juce::AudioBuffer<float> a(2,512),b(2,512);juce::MidiBuffer input;input.addEvent(juce::MidiMessage::noteOn(1,60,(juce::uint8)100),0);auto copy=input;delayed.processBlock(a,input);normal.processBlock(b,copy);for(int i=0;i<512;++i)require(std::abs(a.getSample(0,i)-(i<480?0:b.getSample(0,i-480)))<.000001f,"positive alignment delays Companion synths by the requested sample count");
        std::puts("PASS: optional stereo return, default-off monitoring/gain, signed timing alignment and saved routing state");
        juce::File directory(juce::String::fromUTF8(argv[4]));directory.createDirectory();auto snapshot=[&](juce::Component& component,const juce::String& name){auto image=component.createComponentSnapshot(component.getLocalBounds());juce::FileOutputStream file(directory.getChildFile(name));require(file.openedOk(),"settings snapshot opens");file.setPosition(0);file.truncate();juce::PNGImageFormat().writeImageToStream(image,file);};
        p.transport.source.store(TransportClock::companion);
        juce::AudioDeviceManager noDevice;
        companion::MidiPorts config;
        companion::Preferences tabs;
        const auto bg=juce::Colours::black;
        tabs.addTab("Audio",bg,new juce::AudioDeviceSelectorComponent(noDevice,0,64,0,2,false,false,true,false),true);
        tabs.addTab("Routing",bg,new RoutingSettings(noDevice,p),true);
        tabs.addTab("Tempo",bg,new TransportSettings(p),true);
        tabs.addTab("DT FX",bg,new juce::Component(),true);
        tabs.addTab("Recorder",bg,new RecorderSettings(p,&noDevice),true);
        tabs.addTab("MIDI I/O",bg,new MidiPortSettings(p,config,[]{},[](auto&){return false;}),true);
        tabs.setSize(760,819);
        for(int i:{1,2,4,5})
        {
            tabs.setCurrentTabIndex(i);
            snapshot(tabs,i==1?"routing-latency.png":i==2?"transport-master.png":i==4?"recorder-settings.png":"midi-preferences.png");
            if(i==5)
            {
                auto* autoBox=dynamic_cast<juce::ComboBox*>(tabs.getCurrentContentComponent()->findChildWithID("auto-channel"));
                require(autoBox,"Auto Channel is in MIDI I/O");
                p.selectTrack(2);
                autoBox->setSelectedId(11,juce::sendNotificationSync);
                snapshot(tabs,"auto-channel.png");
            }
        }
    }
    {
        auto ownedProcessor25=std::make_unique<CompanionProcessor>();auto& p=*ownedProcessor25;p.prepareToPlay(48000,512);
        for(int engine=0;engine<3;++engine){p.selectTrack(engine);auto e=render(p,engine+1);std::printf("Engine %d energy %.9f (selected %d, level %.3f)\n",engine,e,p.engine(),p.sound[20]->get());require(e>.0001,"independent DAW channel renders each engine");}
        p.engineParameter->setValueNotifyingHost(.5f);require(p.engine(0)==1,"legacy normalized engine automation retains metallic at 0.5");p.engineParameter->setValueNotifyingHost(1.f);require(p.engine(0)==2,"legacy normalized engine automation retains FM at 1.0");p.setTrackEngine(0,0);require(p.sound[0]->paramID=="dual.shape1"&&p.trackSound[1][0]->paramID=="track2.dual.shape1","stable track 1 IDs and distinct track 2 automation IDs");
        p.selectTrack(0);p.setPage(1);juce::AudioBuffer<float> audio(2,512);juce::MidiBuffer midi;midi.addEvent(juce::MidiMessage::controllerEvent(1,48,64),0);p.processBlock(audio,midi);
        require(std::abs(p.sound[8]->get() - 64.f/127.f)<.00001f,"MIDI CC updates automatable cutoff");
        p.mix[3]->setValueNotifyingHost(.25f);require(std::abs(p.mixValues()[3]-.25f)<.00001f,"DAW output automation retained");
        juce::MemoryBlock state;p.getStateInformation(state);auto ownedProcessor26=std::make_unique<CompanionProcessor>();auto& restored=*ownedProcessor26;restored.setStateInformation(state.getData(),(int)state.getSize());
        require(std::abs(restored.sound[8]->get()-p.sound[8]->get())<.000001f&&restored.engine()==0,"DAW processor state restores engine and parameters");
        auto editor=std::make_unique<PixelEditor>(p);juce::File directory(juce::String::fromUTF8(argv[4]));directory.createDirectory();
        auto snapshot=[&](const juce::String& name){auto image=editor->createComponentSnapshot(editor->getLocalBounds());juce::FileOutputStream file(directory.getChildFile(name));require(file.openedOk(),"preview file opens");file.setPosition(0);file.truncate();juce::PNGImageFormat().writeImageToStream(image,file);};
        snapshot("tracks.png");p.selectTrack(0);editor->showPerformance();
        for(int page=0;page<3;++page){p.setPage(page);snapshot(juce::String(page)+"-synth.png");}
    }
    {
        auto ownedProcessor27=std::make_unique<CompanionProcessor>();auto& ensemble=*ownedProcessor27;ensemble.setTrackEngine(3,2);ensemble.prepareToPlay(48000,512);
        std::array<std::unique_ptr<CompanionProcessor>,4> references;
        std::array<juce::AudioBuffer<float>,4> separate;
        for(int t=0;t<4;++t){references[(size_t)t]=std::make_unique<CompanionProcessor>();references[(size_t)t]->setTrackEngine(3,2);references[(size_t)t]->prepareToPlay(48000,512);separate[(size_t)t].setSize(2,512);}
        juce::AudioBuffer<float> together(2,512);juce::MidiBuffer all;
        for(int t=0;t<4;++t)all.addEvent(juce::MidiMessage::noteOn(t+1,60+t*3,(juce::uint8)92),t*91);
        double energy=0;
        for(int block=0;block<8;++block)
        {
            ensemble.selectTrack(block);ensemble.processBlock(together,all);
            for(int t=0;t<4;++t){juce::MidiBuffer one;if(block==0)one.addEvent(juce::MidiMessage::noteOn(t+1,60+t*3,(juce::uint8)92),t*91);references[(size_t)t]->processBlock(separate[(size_t)t],one);}
            for(int c=0;c<2;++c)for(int s=0;s<512;++s){float sum=0;for(auto& a:separate)sum+=a.getSample(c,s);require(std::abs(together.getSample(c,s)-sum)<.00001f,"four simultaneous tracks equal independent audio sum, including MIDI positions and UI changes");energy+=sum*sum;}
            all.clear();
        }
        require(energy>.01,"four-track ensemble audible");for(auto& peak:ensemble.trackPeaks)require(peak.load()>.0001f,"all four tracks keep sounding while other pages are selected");
        all.addEvent(juce::MidiMessage::allSoundOff(1),0);ensemble.processBlock(together,all);require(ensemble.trackPeaks[0].load()==0&&ensemble.trackPeaks[1].load()>.0001f&&ensemble.trackPeaks[2].load()>.0001f&&ensemble.trackPeaks[3].load()>.0001f,"track-local all sound off leaves other tracks playing");
        ensemble.setTrackChannel(3,12);all.clear();all.addEvent(juce::MidiMessage::noteOn(4,72,(juce::uint8)100),0);ensemble.processBlock(together,all);require(ensemble.trackPeaks[3].load()==0,"old MIDI channel no longer triggers track");all.clear();all.addEvent(juce::MidiMessage::noteOn(12,72,(juce::uint8)100),127);ensemble.processBlock(together,all);require(ensemble.trackPeaks[3].load()>.0001f,"custom MIDI channel triggers the fourth track");
        for(int t=0;t<4;++t){ensemble.setTrackEngine(t,2);ensemble.selectTrack(t);ensemble.setPage(1);ensemble.setControl(4,.15f+t*.18f);}
        ensemble.selectTrack(7);auto saved=ensemble.state(false);auto ownedProcessor28=std::make_unique<CompanionProcessor>();auto& restored=*ownedProcessor28;require(restored.restore(saved),"four-track project restores");require(restored.track()==7&&restored.soundTrack()==3,"reserved selection and last sound track restore independently");
        for(int t=0;t<4;++t)require(restored.engine(t)==2&&std::abs(restored.trackSound[(size_t)t][8]->get()-(.15f+t*.18f))<.00001f,"same engine on four tracks retains independent patches");
        auto malformed=saved.clone();malformed["tracks"][1].getDynamicObject()->setProperty("parameters",juce::Array<juce::var>{.5});float before=restored.trackSound[0][8]->get();require(!restored.restore(malformed)&&restored.trackSound[0][8]->get()==before,"malformed multitrack project rejected without partial changes");
        auto legacy=saved.clone();for(const char* key:{"layoutVersion","tracks","trackPages","selectedTrack","lastSoundTrack","modulation"})legacy.getDynamicObject()->removeProperty(key);legacy.getDynamicObject()->setProperty("engine",2);legacy.getDynamicObject()->setProperty("channel",9);auto ownedProcessor29=std::make_unique<CompanionProcessor>();auto& migrated=*ownedProcessor29;migrated.hostingEnabled=true;require(migrated.restore(legacy),"previous single-source project migrates");for(int t=0;t<4;++t)require(migrated.channel(t)==9+(t+2)%4&&std::abs(migrated.trackSound[(size_t)t][8]->get()-ensemble.trackSound[0][8]->get())<.00001f,"legacy shared patch migrates while the old selected source keeps its receive channel");
        auto ownedProcessor30=std::make_unique<CompanionProcessor>();auto& oldDaw=*ownedProcessor30;require(oldDaw.restore(legacy)&&oldDaw.engine(0)==2&&oldDaw.track()==0&&oldDaw.channel(0)==1,"legacy DAW source keeps sounding on MIDI channel 1");
        std::puts("PASS: simultaneous four-track audio, sample-position routing, selection continuity, custom channels, independent engine patches and legacy migration");
    }
    {
        auto ownedProcessor31=std::make_unique<CompanionProcessor>();auto& p=*ownedProcessor31;p.prepareToPlay(48000,512);p.selectTrack(0);p.setTrackEngine(0,2);p.setPage(0);
        for(int algorithm=0;algorithm<8;++algorithm){p.setControl(0,algorithm/7.f);require(p.controlText(0)==juce::String(algorithm+1)+" / 8"&&std::abs(p.controlValue(0)-algorithm/7.f)<.00001f,"FM knob visits exactly eight algorithms with matching display/position");require((int)std::floor(p.trackSound[0][32]->get()*8)==algorithm,"FM knob agrees with DSP algorithm selection");}
        p.setControl(1,0);require(p.controlText(1)=="0.0625 X","FM ratio display matches DSP at lower bound");p.setControl(1,1);require(p.controlText(1)=="16 X","FM ratio display matches DSP upper bound");
        p.setTrackEngine(0,1);for(int model=0;model<4;++model){p.setControl(1,model/3.f);require(p.controlText(1)=="MODEL "+juce::String(model+1),"metallic knob has exactly four models");}
        p.setTrackEngine(0,0);p.setControl(2,0);require(p.controlText(2)=="-24 ST","oscillator semitone lower bound");p.setControl(2,1);require(p.controlText(2)=="24 ST","oscillator semitone upper bound");p.setControl(7,.49f);require(p.controlText(7)=="OFF","sync control snaps to off");p.setControl(7,.51f);require(p.controlText(7)=="ON","sync control snaps to on");
        p.setPage(1);p.setControl(4,0);require(p.controlText(4)=="35.0 HZ","base cutoff display follows DSP frequency mapping");p.setControl(0,1);require(p.controlText(0)=="2.00 S","filter attack display follows DSP time mapping");
        require(p.controlCC(4)==48,"cutoff has a fixed page-specific CC");
        p.selectTrack(4);p.setPage(1);p.setControl(0,.2f);p.currentModulation().movePoint(1,.3f,.7f);
        p.selectTrack(5);p.setPage(1);p.setControl(0,.8f);p.currentModulation().movePoint(1,.4f,.2f);p.setPage(2);p.setControl(4,1);p.currentModulation().destination[0].store(47);
        require(std::abs(p.modulation.speed.load()-.2f)<.00001f&&std::abs(p.modulation2.speed.load()-.8f)<.00001f&&p.modulation.snapshot().points[1].y!=p.modulation2.snapshot().points[1].y,"track 6 edits a separate curve and settings");
        p.selectTrack(7);juce::AudioBuffer<float> a(2,512);juce::MidiBuffer cc;cc.addEvent(juce::MidiMessage::controllerEvent(14,16,100),0);p.processBlock(a,cc);require(std::abs(p.modulation2.speed.load()-100.f/127)<.00001f&&p.modulation.speed.load()==.2f&&p.hardware.takeMessages().isEmpty()&&!p.hardware.active.load(),"track 6 MIDI controls the second curve without hardware output or changing curve 1 while another track is selected");p.selectTrack(5);p.setPage(1);p.setControl(0,.8f);p.setPage(2);
        auto project=p.state(false);auto ownedProcessor32=std::make_unique<CompanionProcessor>();auto& loaded=*ownedProcessor32;require(loaded.restore(project)&&loaded.track()==5&&loaded.modulation2.destination[0].load()==47&&loaded.modulation2.amount[0].load()==1&&loaded.modulation2.snapshot().points[1].y==.2f,"both curves, FX routes, editor pages and selected track round trip");
        auto bad=project.clone();bad["modulation2"]["points"][1].getDynamicObject()->setProperty("x",0);float before=loaded.sound[8]->get();require(!loaded.restore(bad)&&loaded.sound[8]->get()==before,"invalid second curve rejected before patch mutation");
        auto old=project.clone();old.getDynamicObject()->setProperty("layoutVersion",2);old.getDynamicObject()->removeProperty("modulation2");old.getDynamicObject()->setProperty("selectedTrack",5);old["trackPages"].getArray()->set(5,3);old["modulation"]["routes"][0].getDynamicObject()->setProperty("destination",8);
        require(loaded.restore(old)&&loaded.track()==6&&loaded.page.load()==3&&loaded.modulation2.destination[0].load()==-1&&loaded.modulation.destination[0].load()==8,"0.4 FX selection/page migrates to track 7 and second curve initializes unassigned");
        // Two unipolar curves add before clamping, and continue while track 7 is visible.
        auto ownedProcessor33=std::make_unique<CompanionProcessor>();auto& dual=*ownedProcessor33;dual.prepareToPlay(48000,512);dual.sound[20]->setValueNotifyingHost(0);dual.selectTrack(6);
        for(auto* mod:{&dual.modulation,&dual.modulation2}){auto shape=mod->snapshot();for(int i=0;i<shape.count;++i)mod->movePoint(i,shape.points[(size_t)i].x,1);mod->enabled.store(true);mod->bipolar.store(false);mod->depth.store(.2f);mod->amount[0].store(1);mod->destination[0].store(20);}
        auto ownedProcessor34=std::make_unique<CompanionProcessor>();auto& reference=*ownedProcessor34;reference.prepareToPlay(48000,512);reference.sound[20]->setValueNotifyingHost(.4f);double expected=render(reference),actual=render(dual);require(expected>.01&&std::abs(actual-expected)<.00001,"independent modulation curves combine on the same native destination without base drift");require(dual.sound[20]->get()==0,"combined modulation preserves base value");
        std::puts("PASS: real function units, stepped controls, two independent curves, summed native routes and old/new layout migration");
    }
    {
        ModulationCurve curve;auto initial=curve.snapshot();require(initial.count==5&&std::abs(ModulationCurve::sample(initial,.2f)-1.f)<.00001f,"MSEG interpolates default vertices");
        curve.bendPoint(0,1);require(ModulationCurve::sample(curve.snapshot(),.1f)<.05f,"outgoing segment curvature changes interpolation");curve.resetShape();int added=curve.addPoint(.4f,.3f);require(added==2&&curve.snapshot().count==6,"MSEG point insertion sorted");curve.movePoint(added,.99f,.7f);auto shape=curve.snapshot();require(shape.points[2].x<shape.points[3].x,"point drag cannot reverse order");curve.movePoint(0,.5f,.1f);curve.movePoint(shape.count-1,.5f,.2f);shape=curve.snapshot();require(shape.points[0].x==0&&shape.points[(size_t)shape.count-1].x==1,"MSEG endpoints stay anchored");curve.removePoint(0);require(curve.snapshot().count==6,"endpoint cannot be deleted");curve.removePoint(2);require(curve.snapshot().count==5,"interior vertex deletion");
        curve.resetShape();curve.enabled.store(true);curve.speed.store(0);curve.depth.store(1);curve.bipolar.store(false);curve.restart();curve.advance(480000,48000,0,false,false);require(std::abs(curve.phase.load()-.5f)<.00001f,"free-running MSEG uses sample time");
        curve.loop.store(false);curve.restart();curve.advance(1920000,48000,0,false,false);require(curve.phase.load()==1,"one-shot holds final point");curve.sync.store(true);curve.loop.store(true);curve.speed.store(15.f/127.f);curve.restart();curve.advance(512,48000,8,true,true);curve.advance(512,48000,10,true,true);require(std::abs(curve.phase.load()-.5f)<.00001f,"MSEG sync follows beats and cycle length");curve.advance(512,48000,11,false,true);require(curve.output.load()==0&&std::abs(curve.phase.load()-.5f)<.00001f,"stopped sync transport restores base modulation offset");
        curve.destination[0].store(8);curve.amount[0].store(.72f);auto saved=curve.save();ModulationCurve restored;require(restored.restore(saved)&&restored.destination[0].load()==8&&std::abs(restored.amount[0].load()-.72f)<.00001f,"MSEG curve, settings and routes round trip");auto bad=saved.clone();bad["points"][1].getDynamicObject()->setProperty("x",0);require(!restored.restore(bad),"invalid MSEG vertex ordering rejected");
        auto ownedProcessor35=std::make_unique<CompanionProcessor>();auto& dry=*ownedProcessor35;auto ownedProcessor36=std::make_unique<CompanionProcessor>();auto& modulated=*ownedProcessor36;dry.prepareToPlay(48000,512);modulated.prepareToPlay(48000,512);auto s=modulated.modulation.snapshot();for(int i=0;i<s.count;++i)modulated.modulation.movePoint(i,s.points[(size_t)i].x,0);modulated.modulation.destination[0].store(20);modulated.modulation.depth.store(1);modulated.modulation.amount[0].store(1);modulated.modulation.bipolar.store(true);modulated.modulation.enabled.store(true);
        auto dryEnergy=render(dry);auto mutedEnergy=render(modulated);require(dryEnergy>.01&&mutedEnergy<dryEnergy*.0001,"curve modulation reaches the actual track DSP level");require(std::abs(modulated.trackSound[0][20]->get()-dry.trackSound[0][20]->get())<.000001f,"modulation leaves base parameter and automation value untouched");modulated.modulation.enabled.store(false);require(render(modulated)>.01,"disabling MSEG restores normal sound without rewriting patch");
        for(int target=0;target<4;++target)
        {
            auto ownedProcessor37=std::make_unique<CompanionProcessor>();auto& routed=*ownedProcessor37;routed.prepareToPlay(48000,512);routed.selectTrack(4);auto flat=routed.modulation.snapshot();for(int i=0;i<flat.count;++i)routed.modulation.movePoint(i,flat.points[(size_t)i].x,0);routed.modulation.destination[(size_t)target].store(20);routed.modulation.amount[(size_t)target].store(1);routed.modulation.depth.store(1);routed.modulation.enabled.store(true);
            require(render(routed,target+1)<.000001,"MSEG destination reaches each of tracks 1-4 while modulation editor selected");require(render(routed,(target+1)%4+1)>.01,"MSEG route leaves other tracks audible");
        }
        auto editor=std::make_unique<PixelEditor>(modulated);juce::File directory(juce::String::fromUTF8(argv[4]));modulated.selectTrack(4);editor->showPerformance();modulated.modulation.resetShape();modulated.modulation.destination[0].store(8);modulated.modulation.destination[1].store(24);modulated.modulation.destination[2].store(35);modulated.modulation.destination[3].store(20);
        for(int p=0;p<4;++p){modulated.setPage(p);auto image=editor->createComponentSnapshot(editor->getLocalBounds());juce::FileOutputStream out(directory.getChildFile("modulation-"+juce::String(p)+".png"));out.setPosition(0);out.truncate();juce::PNGImageFormat().writeImageToStream(image,out);}
        auto project=modulated.state(false);auto ownedProcessor38=std::make_unique<CompanionProcessor>();auto& loaded=*ownedProcessor38;require(loaded.restore(project)&&loaded.modulation.destination[2].load()==35&&loaded.track()==4,"MSEG is saved in DAW project state");
        std::puts("PASS: editable curved MSEG, vertex constraints, sample-time playback, MIDI/DAW tempo sync, one-shot, live DSP routing, base preservation and project state");
    }
    for(int format=1;format<=2;++format)
    {
        std::printf("FORMAT %d: discover\n",format);
        auto ownedProcessor39=std::make_unique<CompanionProcessor>();auto& host=*ownedProcessor39;host.hostingEnabled=true;host.prepareToPlay(48000,512);
        auto found=host.rack.discover(juce::File(juce::String::fromUTF8(argv[format])));require(!found.empty(),"exported format discovered");
        std::printf("FORMAT %d: load\n",format);
        host.selectTrack(3);auto error=host.loadPlugin(0,found[0]);if(error.isNotEmpty())std::fprintf(stderr,"load: %s\n",error.toRawUTF8());require(error.isEmpty(),"exported format loads in standalone rack");
        host.selectTrack(3);require(render(host,4)>.0001,"exported format renders through hosted instrument slot");
        host.setPage(1);host.assignMacro(0,0,0);host.setControl(0,.333f);
        require(std::abs(host.controlValue(0)-.333f)<.005f,"host macro controls plugin parameter");
        auto state=host.state();auto ownedProcessor40=std::make_unique<CompanionProcessor>();auto& restored=*ownedProcessor40;restored.hostingEnabled=true;restored.prepareToPlay(48000,512);require(restored.restore(state),"host project restores");
        std::printf("FORMAT %d: editor\n",format);
        require(restored.rack.name(0)==host.rack.name(0),"plugin identity restores");
        restored.setPage(1);require(std::abs(restored.controlValue(0)-.333f)<.005f,"plugin state and stable macro ID restore");
        require(render(restored,4)>.0001,"restored hosted plugin renders");
        restored.autoChannel.store(8);restored.selectTrack(3);
        require(render(restored,8)>.0001,"Auto channel reaches hosted instrument");
        restored.autoChannel.store(0);
        auto& direct=restored.modulation.lfos[0];
        auto instrument=restored.currentRack().instance(0);
        int level=restored.currentRack().parameterIndex(0,"amp.level");
        if(level<0)for(int i=0;i<instrument->getParameters().size();++i)
            if(instrument->getParameters()[i]->getName(80).containsIgnoreCase("T1 LEVEL")){level=i;break;}
        require(level>=0,"hosted level found");
        auto base=instrument->getParameters()[level]->getValue();
        direct.trigger.store(0);direct.wave.store(3);direct.amount.store(.5f);direct.engineAmount.store(-1.f);
        direct.engineTarget.store((ModulationCurve::Lfo::sourceBase+level)*4+3);
        auto quiet=render(restored,4);
        require(quiet<.0001&&instrument->getParameters()[level]->getValue()==base,"hosted direct LFO mutes level and restores base");
        direct.engineTarget.store(-1);
        std::printf("FORMAT %d: create floating\n",format);
        {
            juce::DocumentWindow owner("Test owner",juce::Colours::black,0);owner.setBounds(100,100,720,450);owner.setVisible(true);
            HostedEditorWindow floating(host.rack.instance(0),&owner);std::printf("FORMAT %d: pump floating\n",format);pump();
            require(!floating.isFullScreen()&&floating.getContentComponent()->getWidth()==floating.pluginEditor()->getWidth(),"exported plugin opens fitted floating editor");
            require(GetWindow((HWND)floating.getPeer()->getNativeHandle(),GW_OWNER)==(HWND)owner.getPeer()->getNativeHandle(),"floating editor owned by Companion window");
            require(floating.pluginEditor()->getWidth()==PixelEditor::defaultWidth&&floating.pluginEditor()->getHeight()==PixelEditor::defaultHeight,"exported native editor size preserved");
            const auto& displays=juce::Desktop::getInstance().getDisplays();
            for(const auto& display:displays.displays)
            {
                const auto area=display.userArea;
                if(area.getWidth()<400||area.getHeight()<300)continue;
                floating.setTopLeftPosition(area.getCentre().translated(-floating.getWidth()/2,-floating.getHeight()/2));
                pump(150);
                require(area.contains(floating.getScreenBounds()),"floating plugin fits the monitor it was moved onto");
                std::printf("Floating format %d: display scale %.2f, peer scale %.2f\n",format,display.scale,floating.getPeer()->getPlatformScaleFactor());
            }
        }
        require(host.rack.instance(0)->getActiveEditor()==nullptr,"closing exported editor clears active editor");
        std::printf("FORMAT %d: reopen\n",format);
        {HostedEditorWindow reopened(host.rack.instance(0),nullptr);pump();require(reopened.pluginEditor()!=nullptr,"exported editor reopens after close");}
        auto unavailable=host.state();auto rackState=unavailable["tracks"][3]["rack"];
        auto* array=rackState.getArray();(*array)[0].getDynamicObject()->setProperty("path","C:\\missing-dtx-test-plugin.clap");
        if(format==1)
        {
            auto ownedProcessor41=std::make_unique<CompanionProcessor>();auto& missing=*ownedProcessor41;missing.hostingEnabled=true;require(missing.restore(unavailable),"missing plugin keeps project readable");
            require(missing.lastError.isNotEmpty(),"missing plugin reports an error");
            auto retained=missing.state()["tracks"][3]["rack"];require((*retained.getArray())[0].getProperty("path",{}).toString()=="C:\\missing-dtx-test-plugin.clap","missing plugin identity/state survives re-save");
        }
        if(format==2)
        {
            auto effects=host.rack.discover(juce::File(juce::String::fromUTF8(argv[3])));
            for(int slot=1;slot<=4;++slot)require(host.loadPlugin(slot,effects[0]).isEmpty(),"populate HOST chain");
        }
        auto editor=std::make_unique<PixelEditor>(host);host.setPage(0);editor->showPerformance();
        auto image=editor->createComponentSnapshot(editor->getLocalBounds());juce::FileOutputStream out(juce::File(juce::String::fromUTF8(argv[4])).getChildFile(format==1?"clap-chain.png":"vst3-chain.png"));out.setPosition(0);out.truncate();juce::PNGImageFormat().writeImageToStream(image,out);
        if(format==1)require(!editor->findChildWithID("open-plugin-1")->isVisible(),"empty insert has no editor button");
        clickInterface(*editor,host,0);
        auto* active=host.currentRack().instance(0)->getActiveEditor();
        auto* window=active->findParentComponentOfClass<HostedEditorWindow>();
        require(window!=nullptr,"direct open uses the owned floating window");
        if(format==1)
        {
            auto shot=window->createComponentSnapshot(window->getLocalBounds());
            juce::FileOutputStream stream(juce::File(juce::String::fromUTF8(argv[4])).getChildFile("host-window.png"));
            stream.setPosition(0);stream.truncate();juce::PNGImageFormat().writeImageToStream(shot,stream);
        }
        window->closeButtonPressed();
        editor->setSize(756,450);
        for(int page:{1,2})
        {
            host.setPage(page);editor->showPerformance();clickInterface(*editor,host,0);
            require(active==host.currentRack().instance(0)->getActiveEditor(),"source shortcut reuses the same editor");
            if(format==2)
            {
                auto shot=editor->createComponentSnapshot(editor->getLocalBounds());
                juce::FileOutputStream stream(juce::File(juce::String::fromUTF8(argv[4])).getChildFile(page==1?"host-param.png":"host-mix.png"));
                stream.setPosition(0);stream.truncate();juce::PNGImageFormat().writeImageToStream(shot,stream);
            }
        }
        editor->closeHostedEditors();
        require(!host.currentRack().instance(0)->getActiveEditor(),"closing shortcut window releases its processor editor");
        editor->returnToRecorder();require(!editor->findChildWithID("open-plugin-0")->isVisible(),"host buttons stay off REC");
        host.releaseResources();restored.releaseResources();
        std::printf("PASS: %s instrument discovery, MIDI render, parameter mapping, state restore\n",format==1?"CLAP":"VST3");
    }
    {
        HardwareMidi hardware;require(hardware.takeMessages().isEmpty(),"hardware starts without transmitting");
        for(int p=0;p<4;++p)for(int s=0;s<8;++s)hardware.edit(p,s,(p*8+s)/127.f);
        auto messages=hardware.takeMessages();require(messages.getNumEvents()==32,"all FX and track-send controls emit once");
        int i=0;for(auto e:messages){auto m=e.getMessage();int p=i/8,s=i%8;require(m.getChannel()==(p<2?16:s+1),"Digitakt FX and per-track channels");require(m.getControllerNumber()==(p==0?85+s:p==1?24+s:p==2?82:83),"Digitakt I delay/reverb/send CC map");require(m.getControllerValue()==i+(i==0?1:0),"hardware exact MIDI value including delay calibration");++i;}
        require(hardware.takeMessages().isEmpty(),"drained hardware values are not resent");
        hardware.fxChannel.store(12);hardware.edit(0,0,.2f);hardware.edit(0,0,.5f);messages=hardware.takeMessages();require(messages.getNumEvents()==1,"hardware rapid edits coalesce");
        auto m=(*messages.begin()).getMessage();require(m.getChannel()==12&&m.getControllerValue()==64,"custom FX channel and latest value");
        hardware.trackChannels[0].store(4);hardware.edit(2,0,1.f);messages=hardware.takeMessages();require((*messages.begin()).getMessage().getChannel()==4,"custom track send channel");
        hardware.trackChannels[1].store(0);hardware.edit(2,1,1.f);require(hardware.takeMessages().isEmpty(),"disabled hardware track channel");
        auto saved=hardware.save();HardwareMidi restored;restored.restore(saved);require(restored.takeMessages().isEmpty()&&restored.value(0,0)==63&&restored.isKnown(0,0)&&restored.fxChannel.load()==12,"restoring hardware settings never transmits");
        std::puts("PASS: Digitakt I 32 controls, exact CC/channels, coalescing, disabled channels and silent restore");
    }
    {
        HardwareMidi h;h.edit(0,0,41.f/126.f);auto wire=h.takeMessages();require(h.value(0,0)==41&&wire.getNumEvents()==1&&(*wire.begin()).getMessage().getControllerValue()==42,"reported delay off-by-one corrected on the wire while displaying the requested value");h.setOffset(0,0,0);require(h.takeMessages().isEmpty()&&h.value(0,0)==42,"calibration change preserves last wire value without transmitting");h.setOffset(0,0,1);h.edit(0,0,1);wire=h.takeMessages();require(h.value(0,0)==126&&(*wire.begin()).getMessage().getControllerValue()==127,"calibrated endpoint stays representable in a MIDI byte");
        auto state=h.save();HardwareMidi restored;restored.restore(state);require(restored.offset(0,0)==1&&restored.value(0,0)==126&&restored.takeMessages().isEmpty(),"hardware calibration/value state restores without output");
        std::puts("PASS: delay display calibration, exact wire values, endpoints and silent calibration restore");
    }
    {
        auto ownedProcessor42=std::make_unique<CompanionProcessor>();auto& p=*ownedProcessor42;p.hostingEnabled=true;p.prepareToPlay(48000,512);auto effects=p.rack.discover(juce::File(juce::String::fromUTF8(argv[3])));
        p.selectTrack(0);require(p.loadPlugin(1,effects[0]).isEmpty(),"synth independent FX1 loads");p.setPage(0);juce::AudioBuffer<float> fxAudio(2,512);juce::MidiBuffer fxMidi;fxMidi.addEvent(juce::MidiMessage::controllerEvent(1,72,83),0);p.processBlock(fxAudio,fxMidi);p.setPage(3);require(std::abs(p.controlValue(0)-83.f/127)<.00001f,"fixed insert CC reaches FX parameter while the oscillator page is visible");p.setControl(0,.65f);p.setFxWet(1,.25f);p.setFxBypass(1,true);
        p.selectTrack(1);require(!p.currentRack().instance(1)&&p.mixValues()[1]==1.f&&p.mixValues()[5]==0.f,"metallic has independent empty FX/mix");require(p.loadPlugin(2,effects[0]).isEmpty(),"metallic independent FX2 loads");
        p.selectTrack(2);require(!p.currentRack().instance(1)&&!p.currentRack().instance(2),"FM has its own inserts");
        require(!p.rack.instance(1)&&!p.rack.instance(2),"plugin host insert chain stays separate");
        auto state=p.state();auto ownedProcessor43=std::make_unique<CompanionProcessor>();auto& restored=*ownedProcessor43;restored.hostingEnabled=true;restored.prepareToPlay(48000,512);require(restored.restore(state),"per-source FX state restores");
        restored.selectTrack(0);restored.setPage(3);require(std::abs(restored.controlValue(0)-.65f)<.0001f&&restored.mixValues()[1]==.25f&&restored.mixValues()[5]==1.f,"synth insert parameter/wet/bypass restored");
        restored.selectTrack(1);require(!restored.currentRack().instance(1)&&restored.currentRack().instance(2)!=nullptr,"metallic insert placement restored");
        {
            auto plugin=std::dynamic_pointer_cast<ClapProcessor>(p.synthRacks[0].instance(1));require(plugin!=nullptr,"CLAP fixture processor");
            juce::DocumentWindow owner("Test owner",juce::Colours::black,0);owner.setBounds(100,100,720,450);owner.setVisible(true);
            HostedEditorWindow floating(plugin,&owner);pump();
            auto* ptr=static_cast<const HWND*>(plugin->nativePlugin()->get_extension(plugin->nativePlugin(),"org.dtx.test.gui-window"));require(ptr&&IsWindow(*ptr),"native CLAP GUI created");
            auto parent=GetParent(*ptr);auto root=(HWND)floating.getPeer()->getNativeHandle();
            require(parent&&parent!=root&&GetParent(parent)==root,"CLAP editor gets dedicated native child container");
            double scale=floating.getPeer()->getPlatformScaleFactor();
            require(floating.getContentComponent()->getWidth()==juce::roundToInt(320/scale)&&floating.getContentComponent()->getHeight()==juce::roundToInt(200/scale),"small plugin fits floating client with no black surround");
            RECT client{},container{};GetClientRect(*ptr,&client);GetClientRect(parent,&container);require(std::abs(client.right-container.right)<=1&&std::abs(client.bottom-container.bottom)<=1,"native GUI and container fit in physical pixels at display DPI");
            plugin->nativeGui()->set_size(plugin->nativePlugin(),480,280);plugin->requestedWidth.store(480);plugin->requestedHeight.store(280);pump();require(floating.getContentComponent()->getWidth()==juce::roundToInt(480/scale)&&floating.getContentComponent()->getHeight()==juce::roundToInt(280/scale),"plugin resize request fits floating window");
        }
        auto editor=std::make_unique<PixelEditor>(p);p.selectTrack(0);p.setPage(3);editor->showPerformance();
        auto snapshot=[&](const juce::String& name){auto image=editor->createComponentSnapshot(editor->getLocalBounds());juce::FileOutputStream out(juce::File(juce::String::fromUTF8(argv[4])).getChildFile(name));out.setPosition(0);out.truncate();juce::PNGImageFormat().writeImageToStream(image,out);};
        snapshot("synth-inserts.png");clickInterface(*editor,p,1);
        editor->closeHostedEditors();
        for(int s:{3,4})require(p.loadPlugin(s,effects[0]).isEmpty(),"second insert bank loads");
        fxMidi.clear();fxMidi.addEvent(juce::MidiMessage::controllerEvent(1,102,83),0);
        fxMidi.addEvent(juce::MidiMessage::controllerEvent(1,106,65),0);p.processBlock(fxAudio,fxMidi);
        auto clickFX=[&]{
            auto pos=editor->coreToView({415,282});auto now=juce::Time::getCurrentTime();
            juce::MouseEvent e(juce::Desktop::getInstance().getMainMouseSource(),pos,juce::ModifierKeys::leftButtonModifier,1,0,0,0,0,editor.get(),editor.get(),now,pos,now,1,false);
            editor->mouseDown(e);editor->mouseUp(e);editor->showPerformance();
        };
        clickFX();
        require(p.fxFirst()==3&&p.controlCC(0)==102&&p.controlCC(7)==109,"FX tab opens second insert bank");
        require(std::abs(p.controlValue(0)-83.f/127)<.00001f&&std::abs(p.controlValue(4)-65.f/127)<.00001f,"second insert bank responds off-page");
        require(p.currentRack().assignFx(3,2,0)&&p.controlParameter(2)&&!p.controlParameter(0),"FX knob swaps avoid duplicate parameter routing");
        fxMidi.clear();fxMidi.addEvent(juce::MidiMessage::controllerEvent(1,104,75),0);p.processBlock(fxAudio,fxMidi);
        require(std::abs(p.controlValue(2)-75.f/127)<.00001f&&p.controlModulationDestination(0,p.page.load(),2)==inserts::destination(3,2),"CC and modulation follow the reassigned insert knob");
        require(restored.restore(p.state())&&restored.currentRack().fxIndex(3,2)==0,"FX mapping survives project restore");
        {PluginRack fresh;require(fresh.load(1,effects[0]).isEmpty()&&fresh.fxIndex(1,2)==0,"new project recalls plugin knob defaults");}
        require(p.currentRack().assignFx(3,0,0),"return gain to first knob");
        p.setFxWet(3,.75f);p.setFxBypass(4,true);p.assignMacro(2,4,0);
        editor->setSize(756,450);snapshot("synth-inserts-34.png");
        clickInterface(*editor,p,3);clickInterface(*editor,p,4);
        require(restored.restore(p.state())&&restored.fxFirst()==3&&restored.mixValues()[8]==.75f&&restored.mixValues()[11]==1.f&&restored.macroSlot[0][2]==4,"second insert bank and macro restore");
        state.getDynamicObject()->setProperty("layoutVersion",11);
        for(auto tr:*state["tracks"].getArray()){tr.getDynamicObject()->removeProperty("extraFx");tr["rack"].getArray()->removeRange(3,2);}
        require(restored.restore(state),"legacy two-insert project opens");
        restored.selectTrack(0);
        require(restored.currentRack().loaded(1)&&!restored.currentRack().loaded(3)&&!restored.currentRack().loaded(4)&&restored.mixValues()[8]==1.f&&restored.mixValues()[11]==0.f,"legacy project clears additional slots");
        clickFX();require(p.fxFirst()==1,"FX tab returns to first pair");
        clickInterface(*editor,p,1);editor->setSize(1008,600);
        p.selectTrack(1);p.setPage(3);editor->showPerformance();
        require(!editor->findChildWithID("open-plugin-1")->isVisible(),"empty slot button disappears on track switch");
        clickInterface(*editor,p,2);
        require(p.synthRacks[0].instance(1)->getActiveEditor()==nullptr,"switching effects retires the previous editor");
        editor->closeHostedEditors();p.setTrackEngine(1,3);editor->showPerformance();
        clickInterface(*editor,p,2);
        editor->closeHostedEditors();p.removePlugin(2);editor->showPerformance();
        require(!editor->findChildWithID("open-plugin-2")->isVisible(),"removed effect has no stale shortcut");
        p.setTrackEngine(1,1);p.selectTrack(0);editor->showHome();snapshot("tracks-standalone.png");
        for(int page=0;page<4;++page){editor->showHardwarePage(page);snapshot("digitakt-"+juce::String(page)+".png");}
        p.selectTrack(3);p.selectTrack(7);juce::AudioBuffer<float> audio(2,512);juce::MidiBuffer midi;midi.addEvent(juce::MidiMessage::controllerEvent(15,40,77),117);p.processBlock(audio,midi);auto messages=midi;require(messages.getNumEvents()==1&&(*messages.begin()).samplePosition==117&&(*messages.begin()).getMessage().getControllerNumber()==82&&(*messages.begin()).getMessage().getControllerValue()==77,"track 7 hardware page encoder CC routes even when host source selected");
        std::puts("PASS: per-synth FX isolation/state, owned floating editors, native CLAP parenting/sizing and hardware pages");
    }
    {
        auto ownedProcessor44=std::make_unique<CompanionProcessor>();auto& p=*ownedProcessor44;p.hostingEnabled=true;p.prepareToPlay(48000,512);auto effects=p.rack.discover(juce::File(juce::String::fromUTF8(argv[3])));
        for(int t=0;t<4;++t)for(int slot=1;slot<=4;++slot)require(p.loadPlugin(slot,effects[0],t).isEmpty(),"FX modulation fixture on every track/insert");
        p.selectTrack(0);p.setPage(3);require(p.controlText(0)=="0.500"&&p.modulationTargetName(0,40)=="FX1 GAIN","FX values use plugin function range and destination includes slot/name");
        // Each curve reaches either insert's displayed parameter on every sound track.
        for(int curve=0;curve<2;++curve)for(int target=0;target<4;++target)for(int slot=1;slot<=4;++slot)
        {
            p.modulation.enabled.store(false);p.modulation2.enabled.store(false);p.selectTrack(4+curve);auto& mod=p.currentModulation();auto shape=mod.snapshot();for(int i=0;i<shape.count;++i)mod.movePoint(i,shape.points[(size_t)i].x,0);
            for(int t=0;t<4;++t)mod.destination[(size_t)t].store(-1);mod.destination[(size_t)target].store(inserts::destination(slot,0));mod.amount[(size_t)target].store(1);mod.depth.store(1);mod.bipolar.store(true);mod.enabled.store(true);
            require(render(p,target+1)<.000001,"either curve modulates all four inserts on any sound track");require(render(p,(target+1)%4+1)>.001,"FX modulation preserves other sound tracks");
            require(std::abs(p.rackForTrack(target).instance(slot)->getParameters()[0]->getValue()-.25f)<.000001,"FX base knob restored after each audio buffer");
            auto saved=p.state();auto ownedProcessor45=std::make_unique<CompanionProcessor>();auto& restored=*ownedProcessor45;restored.hostingEnabled=true;restored.prepareToPlay(48000,512);require(restored.restore(saved)&&restored.currentModulation().destination[(size_t)target].load()==inserts::destination(slot,0),"FX modulation destinations and plugin base states restore");
            restored.modulation.enabled.store(false);restored.modulation2.enabled.store(false);require(render(restored,target+1)>.001,"saved plugin base survives enabled modulation and resumes after disable");
        }
        p.selectTrack(5);p.setPage(2);auto editor=std::make_unique<PixelEditor>(p);editor->showPerformance();auto image=editor->createComponentSnapshot(editor->getLocalBounds());juce::FileOutputStream out(juce::File(juce::String::fromUTF8(argv[4])).getChildFile("modulation-2-fx.png"));out.setPosition(0);out.truncate();juce::PNGImageFormat().writeImageToStream(image,out);
        std::puts("PASS: both MSEGs modulate each of four inserts on all four tracks, audible isolation, base restoration and project round trip");
    }
    {
        PluginRack rack;rack.prepare(48000,512);auto effects=rack.discover(juce::File(juce::String::fromUTF8(argv[3])));require(effects.size()==1,"CLAP effect discovery");
        require(rack.load(1,effects[0]).isEmpty(),"CLAP effect loads in FX slot");
        juce::AudioBuffer<float> buffer(2,512);juce::MidiBuffer midi;PluginRack::Mix mix{2.f/3.f,1,1,1,.5f,0,0,8.f/15.f,1,1,0,0};
        auto process=[&]{for(int c=0;c<2;++c)for(int i=0;i<512;++i)buffer.setSample(c,i,1.f);rack.process(buffer,midi,false,mix,nullptr);};
        process();require(std::abs(buffer.getSample(0,400)-.5f)<.0001f,"serial FX processes audio");
        mix[1]=0;process();require(std::abs(buffer.getSample(0,400)-1.f)<.0001f,"FX dry blend");
        mix[1]=1;rack.control(1,0,.75f);process();require(std::abs(buffer.getSample(0,400)-1.5f)<.0001f,"CLAP parameter events reach effect");
        auto state=rack.save();PluginRack restored;restored.prepare(48000,512);require(restored.restore(state).isEmpty(),"FX state restores");
        require(std::abs(restored.instance(1)->getParameters()[0]->getValue()-.75f)<.0001f,"effect parameter state retained");
        require(rack.load(2,effects[0]).isEmpty(),"second FX slot loads");process();require(std::abs(buffer.getSample(0,400)-.75f)<.0001f,"two serial effect slots");
        require(rack.load(3,effects[0]).isEmpty()&&rack.load(4,effects[0]).isEmpty(),"extra FX slots load");
        process();require(std::abs(buffer.getSample(0,400)-.1875f)<.0001f,"four serial effects");
        mix[10]=1;process();require(std::abs(buffer.getSample(0,400)-.375f)<.0001f,"FX 3 bypass");
        mix[9]=.5f;process();require(std::abs(buffer.getSample(0,400)-.5625f)<.0001f,"FX 4 blend");
        std::puts("PASS: CLAP serial effects, wet/dry mix, parameter events, four FX slots, state restore");
    }
    std::puts("PASS: synth automation/state and pixel UI snapshots");
}





