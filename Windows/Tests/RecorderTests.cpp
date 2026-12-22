#include "Processor.h"
#include "PixelEditor.h"
#include "RecorderSettings.h"
#include <cstdio>
#include <cstdlib>

static void require(bool ok,const char* message){if(!ok){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}}
static float beatSpeed(double beats){return (float)((beats*4-1)/127);}
int main(int argc,char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;require(argc==2,"test output folder argument");juce::File root(juce::String::fromUTF8(argv[1]));require(root.createDirectory().wasOk(),"test output directory");
    {
        ModulationCurve m;m.sync.store(true);for(double beats:{3.,5.,6.}){m.speed.store(beatSpeed(beats));m.restart();m.advance(256,48000,4,true,true);m.advance(256,48000,4+beats*.25,true,true);require(std::abs(m.phase.load()-.25)<.00001,"odd beat counts control actual curve phase");require(m.cycleBeats()==beats,"exact integer beat length");}
        m.setControl(6,1,7.f/14);require(m.cycleBeats()==3,"X2 halves six-beat curve duration");m.restart();m.advance(256,48000,0,true,true);m.advance(256,48000,1.5,true,true);require(std::abs(m.phase.load()-.5)<.00001,"curve multiplier changes running phase");
        for(int k=0;k<2;++k){auto& l=m.lfos[(size_t)k];l.sync.store(true);l.speed.store(beatSpeed(k==0?3:5));l.multiplier.store(k==0?7.f/14:6.f/14);l.amount.store(1);l.target.store(4);m.restart();m.advance(256,48000,0,true,true);double period=m.lfoCycleBeats(k);m.advance(256,48000,period*.25,true,true);require(std::abs(m.lfoOutput[(size_t)k].load()-1)<.00001,"each odd-rate LFO and multiplier follows its own beat period");}
        ModulationCurve free;free.speed.store(0);free.multiplier.store(7.f/14);free.advance(48000,48000,0,false,false);require(std::abs(free.phase.load()-.1)<.00001,"multiplier also scales free Hz");
        auto old=m.save();old.getDynamicObject()->removeProperty("rateVersion");old.getDynamicObject()->setProperty("speed",4.f/7);for(auto& l:*old["lfos"].getArray()){l.getDynamicObject()->setProperty("speed",5.f/7);l.getDynamicObject()->setProperty("sync",true);}ModulationCurve migrated;require(migrated.restore(old)&&migrated.cycleBeats()==4&&migrated.lfoCycleBeats(0)==8,"0.7 synchronized rates migrate without changing duration");auto state=m.save();ModulationCurve copy;require(copy.restore(state)&&copy.cycleBeats()==m.cycleBeats()&&copy.lfoCycleBeats(1)==m.lfoCycleBeats(1),"rates and multipliers persist");
        auto selected=m.selectedPoint.load();m.setControl(1,4,1);require(m.selectedPoint.load()==selected&&m.controlName(1,4).isEmpty()&&companion::midi::modCC(1,4)==-1,"redundant setup vertex selector retired");
    }
    {
        auto linkedProcessor=std::make_unique<CompanionProcessor>();
        auto& linked=*linkedProcessor;
        linked.hostingEnabled=true;
        linked.prepareToPlay(48000,512);
        linked.transport.source.store(TransportClock::companion);
        require(linked.startRecording(root,true).wasOk()&&linked.recorder.isArmed(),"transport recording arms before play");
        juce::AudioBuffer<float> linkAudio(2,512);
        juce::MidiBuffer linkMidi;
        linkAudio.clear();linked.processBlock(linkAudio,linkMidi);
        require(linked.recorder.samples()==0,"armed recorder ignores stopped audio");
        linked.transport.requestStart();
        linkAudio.clear();linkMidi.clear();linked.processBlock(linkAudio,linkMidi);
        require(linked.recorder.isRecording()&&linked.recorder.samples()==512,"transport start captures the first playing block");
        linked.transport.requestStop();
        linkAudio.clear();linkMidi.clear();linked.processBlock(linkAudio,linkMidi);
        require(!linked.recorder.isRecording()&&linked.recorder.samples()==512,"transport stop excludes the stopped block");
        linked.recorder.stop();
        require(linked.recorder.folder().getChildFile("Recording.json").existsAsFile(),"transport take finalizes normally");
        CompanionProcessor p;p.hostingEnabled=true;require(p.startRecording(root).failed(),"unprepared audio device cannot start an empty take");p.prepareToPlay(48000,512);p.selectTrack(0);juce::AudioBuffer<float> audio(2,512);juce::MidiBuffer midi;
        midi.addEvent(juce::MidiMessage::controllerEvent(13,96,64),0);midi.addEvent(juce::MidiMessage::controllerEvent(14,98,127),0);p.processBlock(audio,midi);require(p.modulation.multiplier.load()==64.f/127&&p.modulation2.lfos[1].multiplier.load()==1,"multiplier CCs address either curve off-page");
        p.modulation.midiEnabled.store(true);p.modulation.midiChannel.store(11);p.modulation.midiCC.store(74);p.modulation.depth.store(0);int events=0;for(int i=0;i<6;++i){midi.clear();p.processBlock(audio,midi);for(auto e:midi)if(e.getMessage().isController()){++events;require(e.getMessage().getChannel()==11&&e.getMessage().getControllerNumber()==74&&e.getMessage().getControllerValue()==64,"curve bipolar center maps to outgoing CC64 on chosen address");}}require(events==1,"unchanged live CC values are coalesced at fifty Hz");
        p.modulation.midiEnabled.store(false);midi.clear();p.processBlock(audio,midi);require(midi.isEmpty(),"live CC off stops output without echoing input");
        p.selectTrack(7);p.setPage(0);p.setControl(2,.3f);require(p.trackMix[2][3]->get()==.3f&&p.controlCC(2)==18,"mixer controls actual Companion track level");p.setControl(5,.4f);p.setPage(1);p.setControl(4,23.f/127);auto sent=p.hardware.takeMessages();require(sent.getNumEvents()==1&&(*sent.begin()).getMessage().getChannel()==5&&(*sent.begin()).getMessage().getControllerNumber()==95&&(*sent.begin()).getMessage().getControllerValue()==23,"Digitakt mixer emits documented CC95 on individual track channel");
        p.selectTrack(0);midi.clear();midi.addEvent(juce::MidiMessage::controllerEvent(16,24,77),0);p.processBlock(audio,midi);require(midi.getNumEvents()==1&&(*midi.begin()).getMessage().getControllerNumber()==95&&(*midi.begin()).getMessage().getControllerValue()==77,"mixer CC bank remains functional off-page");
        p.monitorInputs[0].store(6);auto state=p.state(false);CompanionProcessor restored;restored.hostingEnabled=true;require(restored.restore(state)&&restored.masterLevel->get()==.4f&&restored.monitorInputs[0].load()==6&&restored.hardware.levels[4].load()==23,"mixer levels and routing round trip without retransmission");require(restored.hardware.takeMessages().isEmpty(),"restore emits no hardware level edits");
        auto editor=std::make_unique<PixelEditor>(p);editor->showPerformance();auto snapshot=[&](const juce::String& name){auto image=editor->createComponentSnapshot(editor->getLocalBounds());juce::FileOutputStream out(root.getChildFile(name));juce::PNGImageFormat().writeImageToStream(image,out);};p.selectTrack(4);p.setPage(1);snapshot("rates.png");p.setPage(6);snapshot("curve-midi.png");p.selectTrack(7);for(int page=0;page<3;++page){p.setPage(page);snapshot("mixer-"+juce::String(page)+".png");}
        RecorderSettings settings(p);auto image=settings.createComponentSnapshot(settings.getLocalBounds());juce::FileOutputStream out(root.getChildFile("recorder-inputs.png"));juce::PNGImageFormat().writeImageToStream(image,out);
    }
    {
        CompanionProcessor p;p.hostingEnabled=true;for(int t=0;t<4;++t)p.setTrackChannel(t,9+t);
        RecorderDevice device;device.name="Any multichannel interface";device.backend="Test ASIO";device.connected=true;for(int i=0;i<42;++i){device.inputs.add(i>=40?(i==40?"External In L":"External In R"):"Input "+juce::String(i+1));device.enabledInputs.setBit(i);}device.outputs.add("Main L");device.outputs.add("Main R");device.outputs.add("Spare L");device.outputs.add("Spare R");device.enabledOutputs.setRange(0,2,true);p.setRecorderDevice(device);p.recorderRouting.assignAll(device,true);auto plan=p.recorderRouting.snapshot();for(size_t i=0;i<plan.lanes.size();++i)plan.lanes[i].name="Lane-"+juce::String((int)i+1);plan.lanes[20].name="External-In";plan.recordMix=true;p.recorderRouting.replace(plan);
        p.setPlayConfigDetails(42,2,48000,512);p.prepareToPlay(48000,512);p.masterLevel->setValueNotifyingHost(0);p.transport.source.store(TransportClock::companion);p.transport.setTempo(120);
        auto status=p.startRecording(root);require(status.wasOk(),"twenty-six-stem generic recorder starts");auto take=p.recorder.folder();juce::AudioBuffer<float> audio(42,512);juce::MidiBuffer midi;constexpr int blocks=100;
        for(int b=0;b<blocks;++b){for(int c=0;c<42;++c)for(int i=0;i<512;++i)audio.setSample(c,i,(c+1)*.01f);midi.clear();if(b==0)for(int t=0;t<4;++t)midi.addEvent(juce::MidiMessage::noteOn(9+t,60+t*3,(juce::uint8)100),0);if(b==50)p.transport.setTempo(90);p.processBlock(audio,midi);if(b>1)require(audio.getMagnitude(0,512)==0,"master mute affects monitor mix");juce::Thread::sleep(1);}
        p.recorder.stop();require(!p.recorder.hasError()&&p.recorder.samples()==blocks*512,"recording flushes complete frame count without overrun");juce::AudioFormatManager formats;formats.registerBasicFormats();
        for(int t=0;t<26;++t){auto filename=t<21?juce::String(t+1).paddedLeft('0',2)+"-"+(t==20?juce::String("External-In"):"Lane-"+juce::String(t+1))+".wav":t<25?"Companion-"+juce::String(t-20)+".wav":juce::String("Companion-Mix.wav");std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(take.getChildFile(filename)));require(reader&&reader->lengthInSamples==blocks*512&&reader->numChannels==2&&reader->sampleRate==48000,"generic stereo stems have identical sample lengths and layouts");juce::AudioBuffer<float> decoded(2,blocks*512);reader->read(&decoded,0,blocks*512,0,true,true);if(t<21)require(std::abs(decoded.getSample(0,100)-(2*t+1)*.01f)<.000001&&std::abs(decoded.getSample(1,100)-(2*t+2)*.01f)<.000001,"all 42 input channels including external L/R remain isolated in stereo lanes");else if(t<25)require(decoded.getMagnitude(0,blocks*512)>.001,"Companion stems precede master mute");else require(decoded.getMagnitude(1024,blocks*512-1024)==0,"optional Companion mix records post-master output after the smoothed mute");}
        juce::FileInputStream stream(take.getChildFile("Modulation.mid"));juce::MidiFile file;require(file.readFrom(stream)&&file.getNumTracks()==3,"MIDI take contains tempo and two separate curve lanes");file.convertTimestampTicksToSeconds();require(std::abs(file.getLastTimestamp()-blocks*512/48000.)<.0001,"MIDI end markers match full audio take length across tempo changes");for(int lane=1;lane<=2;++lane){int count=0;double last=0;for(int i=0;i<file.getTrack(lane)->getNumEvents();++i){auto m=file.getTrack(lane)->getEventPointer(i)->message;if(m.isController()){if(count==0)require(m.getTimeStamp()==0,"both CC lanes start exactly with audio");require(m.getChannel()==12&&m.getControllerNumber()==19+lane,"recorded curves retain their configured channel and distinct CCs");last=m.getTimeStamp();++count;}}require(count>=53&&count<=54&&std::abs(last-1.06)<.001,"recorded MIDI follows audio duration through a tempo change");}
        auto manifest=juce::JSON::parse(take.getChildFile("Recording.json"));require((bool)manifest["complete"]&&(int)manifest["samples"]==blocks*512&&manifest["lanes"].size()==26,"take manifest records generic assignments and full driver input/output inventory");
        require(p.startRecording(root).wasOk(),"back-to-back take starts without an intervening audio callback");auto next=p.recorder.folder();audio.clear();midi.clear();p.processBlock(audio,midi);p.recorder.stop();juce::FileInputStream nextStream(next.getChildFile("Modulation.mid"));juce::MidiFile nextMidi;require(nextMidi.readFrom(nextStream),"second take MIDI readable");for(int lane=1;lane<=2;++lane){int count=0;for(int i=0;i<nextMidi.getTrack(lane)->getNumEvents();++i){auto event=nextMidi.getTrack(lane)->getEventPointer(i)->message;if(event.isController()){++count;require(event.getTimeStamp()==0,"back-to-back take resets both CC lanes to sample zero");}}require(count==1,"first short block records both curve lanes");}
        p.releaseResources();
    }
    {
        SessionRecorder recorder;RecorderRouting::Plan plan;RecorderLane lane;lane.name="Missing";lane.left=0;lane.deviceKey="Other device";plan.lanes.push_back(lane);RecorderDevice device;device.name="Stereo interface";device.backend="Test";device.connected=true;device.inputs.add("Left");device.inputs.add("Right");device.enabledInputs.setRange(0,2,true);require(recorder.start(root,48000,plan,device).wasOk(),"generic recorder starts with unavailable assignments");auto take=recorder.folder();juce::AudioBuffer<float> audio(2,512);audio.clear();std::array<juce::AudioBuffer<float>,4> companion;for(auto& a:companion){a.setSize(2,512);a.clear();}std::array<juce::MidiBuffer,2> midi;recorder.capture(audio,2,companion,audio,512,midi,120);recorder.stop();require(take.findChildFiles(juce::File::findFiles,false,"*.wav").size()==4,"different-device assignments are omitted rather than silently retargeted");
        require(recorder.start(root,48000,plan,device).wasOk(),"second unique take starts");recorder.capture(audio,2,companion,audio,SessionRecorder::capacity+1,midi,120);require(!recorder.isRecording()&&recorder.hasError(),"overflow stops explicitly instead of silently dropping blocks");recorder.stop();require(!(bool)juce::JSON::parse(recorder.folder().getChildFile("Recording.json"))["complete"],"overflow take is marked incomplete");
    }
    {
        RecorderDevice device;device.name="Generic interface";device.backend="ASIO test";device.connected=true;for(int i=0;i<12;++i)device.inputs.add("Physical "+juce::String(i+1));for(int i:{0,4,7,11})device.enabledInputs.setBit(i);device.outputs.add("Out1");device.outputs.add("Out2");device.enabledOutputs.setRange(0,2,true);
        RecorderLane stereo;stereo.name="Ext input";stereo.stereo=true;stereo.bind(0,7,device);stereo.bind(1,11,device);RecorderRouting::Plan plan;plan.lanes.push_back(stereo);auto mono=stereo;mono.name="Mono hardware";mono.stereo=false;mono.bind(0,4,device);plan.lanes.push_back(mono);CompanionProcessor p;p.hostingEnabled=true;p.setRecorderDevice(device);p.recorderRouting.replace(plan);
        auto run=[&](const RecorderDevice& inventory){p.setRecorderDevice(inventory);p.setPlayConfigDetails(inventory.enabledInputs.countNumberOfSetBits(),2,48000,512);p.prepareToPlay(48000,512);require(p.startRecording(root).wasOk(),"sparse-device take starts");auto take=p.recorder.folder();juce::AudioBuffer<float> audio(juce::jmax(2,inventory.enabledInputs.countNumberOfSetBits()),512);audio.clear();for(int c=0;c<inventory.inputs.size();++c){int at=inventory.activeInput(c);if(at>=0)for(int i=0;i<512;++i)audio.setSample(at,i,(c+1)*.01f);}juce::MidiBuffer midi;p.processBlock(audio,midi);p.recorder.stop();juce::AudioFormatManager formats;formats.registerBasicFormats();std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(take.getChildFile("01-Ext input.wav")));require(reader&&reader->numChannels==2,"named non-adjacent stereo lane written");juce::AudioBuffer<float> decoded(2,512);reader->read(&decoded,0,512,0,true,true);require(std::abs(decoded.getSample(0,100)-.08f)<.000001&&std::abs(decoded.getSample(1,100)-.12f)<.000001,"physical assignments survive active channel compaction");std::unique_ptr<juce::AudioFormatReader> monoReader(formats.createReaderFor(take.getChildFile("02-Mono hardware.wav")));require(monoReader&&monoReader->numChannels==1,"mono lane creates one-channel WAV");juce::AudioBuffer<float> monoAudio(1,512);monoReader->read(&monoAudio,0,512,0,true,false);require(std::abs(monoAudio.getSample(0,100)-.05f)<.000001,"mono lane uses selected physical input");};run(device);device.enabledInputs.clearBit(0);run(device);
        auto saved=p.state(false);CompanionProcessor copy;copy.hostingEnabled=true;require(copy.restore(saved)&&copy.recorderRouting.snapshot().lanes[0].leftName=="Physical 8","named input assignments persist independently of selected device");auto invalid=saved.clone();invalid["recorderRouting"]["lanes"][0].getDynamicObject()->setProperty("left",64);require(!copy.restore(invalid),"invalid generic recorder route rejected before project application");
        auto reordered=device;auto channelName=reordered.inputs[7];reordered.inputs.set(7,reordered.inputs[4]);reordered.inputs.set(4,channelName);require(stereo.physical(0,reordered)==4,"unique saved channel names survive device channel reordering");auto other=device;other.name="Different interface";require(stereo.physical(0,other)==-1,"same index on another device never replaces the assigned source");
        auto legacy=saved.clone();legacy.getDynamicObject()->setProperty("layoutVersion",6);juce::Array<juce::var> old;for(int i=0;i<10;++i)old.add(i<3?i:-1);legacy["mixer"].getDynamicObject()->setProperty("inputs",old);copy.setRecorderDevice(device);require(copy.restore(legacy)&&copy.recorderRouting.snapshot().lanes.size()==9&&copy.recorderRouting.snapshot().lanes[2].left==11,"0.8 enabled-input ordinals migrate to the corresponding physical channels");
        RecorderRouting routing;for(int i=0;i<70;++i)routing.add();require(routing.snapshot().lanes.size()==64,"recorder supports sixty-four configurable device lanes");RecorderRouting restored;require(restored.restore(routing.save())&&restored.snapshot().lanes.size()==64,"maximum-size lane plan round trips");
        auto editor=std::make_unique<PixelEditor>(p);p.selectTrack(7);p.setPage(2);editor->showPerformance();auto image=editor->createComponentSnapshot(editor->getLocalBounds());juce::FileOutputStream out(root.getChildFile("device-recorder.png"));juce::PNGImageFormat().writeImageToStream(image,out);RecorderSettings settings(p);auto panel=settings.createComponentSnapshot(settings.getLocalBounds());juce::FileOutputStream panelOut(root.getChildFile("device-lanes.png"));juce::PNGImageFormat().writeImageToStream(panel,panelOut);
    }
    {
        RecorderDevice device;
        device.name="Digitakt";
        device.connected=true;
        device.inputs={"Unused","Digitakt Main Right","Track 1","Disabled","Main L"};
        for(int channel:{1,2,4})device.enabledInputs.setBit(channel);
        auto processor=std::make_unique<CompanionProcessor>();
        auto& p=*processor;
        p.hostingEnabled=true;
        p.setRecorderDevice(device);
        RecorderRouting::Plan plan;
        RecorderLane track;
        track.name="DT 1";
        track.bind(0,2,device);
        plan.lanes.push_back(track);
        plan.recordMain=true;
        p.recorderRouting.replace(plan);
        RecorderRouting restored;
        auto settings=p.recorderRouting.save();
        require(restored.restore(settings)&&restored.snapshot().recordMain,"Main take switch is saved");
        settings.getDynamicObject()->removeProperty("recordMain");
        require(restored.restore(settings)&&!restored.snapshot().recordMain,"older projects retain their recording setup");

        auto record=[&](bool rightEnabled,bool recordMain)
        {
            device.enabledInputs.setBit(1,rightEnabled);
            p.setRecorderDevice(device);
            p.setPlayConfigDetails(device.enabledInputs.countNumberOfSetBits(),2,48000,512);
            p.prepareToPlay(48000,512);
            plan.recordMain=recordMain;
            p.recorderRouting.replace(plan);
            require(p.startRecording(root).wasOk(),"Main recording setup can start alongside tracks");
            juce::AudioBuffer<float> audio(p.getTotalNumInputChannels(),512);
            for(int i=0;i<512;++i)
            {
                if(rightEnabled)audio.setSample(device.activeInput(1),i,-.2f);
                audio.setSample(device.activeInput(2),i,.1f);
                audio.setSample(device.activeInput(4),i,.35f);
            }
            juce::MidiBuffer midi;
            p.processBlock(audio,midi);
            p.recorder.stop();
            return p.recorder.folder();
        };
        auto take=record(true,true);
        juce::AudioFormatManager formats;
        formats.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> main(formats.createReaderFor(take.getChildFile("DT-Main.wav")));
        std::unique_ptr<juce::AudioFormatReader> stem(formats.createReaderFor(take.getChildFile("01-DT 1.wav")));
        require(main&&stem&&main->numChannels==2&&main->bitsPerSample==24&&main->lengthInSamples==512
                &&stem->numChannels==1&&stem->lengthInSamples==main->lengthInSamples,"Main and track WAVs share the same sample count");
        juce::AudioBuffer<float> stereo(2,512);
        require(main->read(&stereo,0,512,0,true,true)
                &&std::abs(stereo.getSample(0,100)-.35f)<.000001f
                &&std::abs(stereo.getSample(1,100)+.2f)<.000001f,"Main WAV preserves the direct input pair and stereo order");
        take=record(false,true);
        auto manifest=juce::JSON::parse(take.getChildFile("Recording.json"));
        require(!take.getChildFile("DT-Main.wav").existsAsFile()&&take.getChildFile("01-DT 1.wav").existsAsFile()
                &&(bool)manifest["complete"]&&manifest["lanes"][1]["name"].toString()=="DT Main L/R"
                &&!(bool)manifest["lanes"][1]["available"],"missing Main input is reported while available tracks still record");
        take=record(true,false);
        require(!take.getChildFile("DT-Main.wav").existsAsFile(),"Main OFF preserves the original take contents");
    }
    {
        CompanionProcessor p;p.hostingEnabled=true;
        RecorderDevice device;device.connected=true;device.name="Simulated Digitakt";
        device.inputs={"Main L","Main R"};device.enabledInputs.setRange(0,2,true);
        p.setRecorderDevice(device);p.setPlayConfigDetails(2,2,48000,512);p.prepareToPlay(48000,512);
        p.hardware.outputReady.store(true);
        require(p.startReturnCalibration(3,60).wasOk(),"calibration accepts a configured MIDI and audio path");
        int elapsed=0,hitAt=-1,hitCount=0,offs=0;
        p.sendMidiBlock=[&](juce::MidiBuffer& data,const juce::MidiBuffer&,double)
        {
            for(auto event:data)
            {
                if(event.getMessage().isNoteOn())
                {
                    require(event.getMessage().getChannel()==3&&event.getMessage().getNoteNumber()==60,"calibration uses selected MIDI trigger");
                    hitAt=elapsed+event.samplePosition+600+hitCount++*4;
                }
                else if(event.getMessage().isNoteOff())++offs;
            }
        };
        juce::AudioBuffer<float> audio(2,512);
        juce::MidiBuffer midi;
        auto block=[&]{
            audio.clear();
            if(hitAt>=elapsed&&hitAt<elapsed+512)audio.setSample(0,hitAt-elapsed,.5f);
            p.processBlock(audio,midi);elapsed+=512;
        };
        for(int i=0;i<300;++i)block();
        const auto result=p.returnCalibrationStatus();
        require(result.state==CompanionProcessor::CalibrationState::ready&&hitCount==5&&offs==5,"calibration completes five balanced triggers");
        require(std::abs(result.milliseconds-608.f/48)<.00001f&&p.alignmentMs.load()==0,"median round-trip is measured on the sample clock without changing settings");
        require(p.applyReturnCalibration()&&std::abs(p.alignmentMs.load()-result.milliseconds)<.00001f,"apply updates the saved alignment");
        require(p.startReturnCalibration(3,60).wasOk(),"another calibration can start");
        hitAt=-1;p.sendMidiBlock={};
        for(int i=0;i<40;++i)block();
        require(p.returnCalibrationStatus().state==CompanionProcessor::CalibrationState::noSignal&&!p.applyReturnCalibration(),"silent return preserves previous alignment");
    }
    std::puts("PASS: recorder routing, stereo takes, MIDI lanes and measured Digitakt return calibration");return 0;
}
