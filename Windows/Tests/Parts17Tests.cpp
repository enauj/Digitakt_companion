#include "Processor.h"
#include "PixelEditor.h"
#include "PartSettings.h"
#include <cstdio>
#include <cstdlib>
#include <thread>

namespace {
void check(bool ok,const char* message){if(!ok){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}}
void save(PixelEditor& editor,const juce::File& folder,const char* name){auto image=editor.createComponentSnapshot(editor.getLocalBounds());juce::FileOutputStream out(folder.getChildFile(name));check(out.openedOk(),"part preview opens");out.setPosition(0);out.truncate();juce::PNGImageFormat().writeImageToStream(image,out);}
void tick(CompanionProcessor& p,juce::AudioBuffer<float>& audio){audio.clear();juce::MidiBuffer midi;p.processBlock(audio,midi);}
}
void runParts17Tests(const juce::File& folder)
{
    {
        auto q=std::make_unique<ProjectParts>();q->mode.store(ProjectParts::aligned);q->length.store(4);q->request(1,3.999);check(q->target()==1,"Part selector sees the requested target before the audio callback");check(q->ready(4.01,true,true)==1&&q->dueBeat.load()==4,"request timestamp retains a boundary crossed before the next callback");q->pending.store(-1);q->length.store(3);q->request(2,4.2);check(q->ready(4.3,true,true)==-1&&q->dueBeat.load()==6&&q->ready(5.99,true,true)==-1&&q->ready(6,true,true)==2,"uneven three-beat alignment waits for the next grid");
        q->request(2,6.01);check(q->ready(6.02,true,true)==2&&q->dueBeat.load()==6,"repeated queued selection cannot postpone its boundary");
        q->mode.store(ProjectParts::afterBeats);q->length.store(5);q->request(3,2.25);check(q->ready(2.3,true,true)==-1&&q->dueBeat.load()==7.25&&q->ready(7.24,true,true)==-1&&q->ready(7.25,true,true)==3,"relative five-beat delay preserves fractional request position");q->request(4,7.3);q->request(5,7.4);check(q->ready(7.5,true,true)==-1&&q->pending.load()==5&&std::abs(q->dueBeat.load()-12.4)<.000001,"latest pending request wins");q->request(0);check(q->ready(8,true,true)==-1&&q->pending.load()==-1,"active part cancels pending transition");
        q->request(2);check(q->ready(0,false,true)==2,"stopped transport applies a queued part immediately");q->request(3);check(q->ready(0,true,false)==3,"missing clock does not leave part selection stuck");q->request(4,20);q->ready(20,true,true);q->ready(1,true,true);check(q->dueBeat.load()==6,"host loop or backward seek reschedules relative wait");q->reset();q->programChannel.store(10);q->programBase.store(32);check(!q->program(9,32)&&!q->program(10,31)&&!q->program(10,48)&&q->program(10,47)&&q->ready(0,false,false)==15,"PC channel, offset and inclusive sixteen-part range are exact");q->programChannel.store(0);check(!q->program(10,32),"PC can be disabled");
    }
    {
        auto p=std::make_unique<CompanionProcessor>();p->prepareToPlay(48000,512);p->parts->mode.store(ProjectParts::immediate);juce::AudioBuffer<float> audio(2,512);p->trackSound[0][18]->setValueNotifyingHost(.8f);auto original=p->partSettings();auto alternate=original;for(int t=0;t<4;++t){alternate.engines[(size_t)t].engine=(t+1)%3;alternate.engines[(size_t)t].parameters[8]=.2f+.1f*t;}alternate.engines[1].parameters[24]=.513f;alternate.engines[0].indexDecay=.4f;alternate.engines[0].filterEnvSync=true;alternate.curves[0].depth=.9f;alternate.curves[1].reverse=true;alternate.curves[1].lfos[3].target=4;alternate.curves[1].lfos[3].amount=-.3f;{const juce::ScopedLock lock(p->parts->mutex);p->parts->slots[1]={alternate,true};}
        juce::MidiBuffer midi;midi.addEvent(juce::MidiMessage::noteOn(1,60,(juce::uint8)110),0);p->processBlock(audio,midi);for(int i=0;i<8;++i)tick(*p,audio);float last=audio.getSample(0,511);p->requestPart(1);tick(*p,audio);check(p->parts->current.load()==1&&std::abs(audio.getSample(0,0)-last)<.000001f,"part switch preserves the previous boundary sample with the short transition ramp");for(int t=0;t<4;++t)check(p->engine(t)==(t+1)%3&&p->trackSound[(size_t)t][8]->get()==alternate.engines[(size_t)t].parameters[8],"all four engines change together");check(p->envelopeSync[0][0].load()&&!p->envelopeSync[0][1].load(),"Part recall preserves independent envelope timing modes");check(p->trackSound[1][24]->get()==.513f,"Part recall preserves fractional Metal Tune");check(p->fmIndexDecay[0]->get()==.4f,"Part recall applies FM index decay");check(p->modulation.depth.load()==.9f&&p->modulation2.reverse.load()&&p->modulation2.lfos[3].amount.load()==-.3f,"both complete curve configurations switch together");for(int i=0;i<4;++i)tick(*p,audio);check(p->trackPeaks[0].load()>.000001f,"held note keeps sounding after a native engine part switch");
        p->trackSound[2][8]->setValueNotifyingHost(.88f);p->modulation2.queueVertexControl(1,1,.33f);p->requestPart(0);tick(*p,audio);check(p->parts->current.load()==0&&p->trackSound[2][8]->get()==original.engines[2].parameters[8]&&p->modulation2.reverse.load()==original.curves[1].reverse,"returning restores outgoing settings");p->requestPart(1);tick(*p,audio);check(p->trackSound[2][8]->get()==.88f&&std::abs(p->modulation2.snapshot().points[1].y-.33f)<.00001f,"edits including queued MIDI vertices stay with their part automatically");
        p->parts->rename(1,"  Copper Bells  ");p->parts->rename(15,"Night Relay");
        auto project=p->state(false);auto restored=std::make_unique<CompanionProcessor>();check(restored->restore(project)&&restored->fmIndexDecay[0]->get()==.4f&&restored->envelopeSync[0][0].load()&&restored->parts->current.load()==1&&restored->parts->used(0)&&restored->parts->used(1),"part bank, active slot and settings round trip in project state");check(restored->parts->name(1)=="Copper Bells"&&restored->parts->name(15)=="Night Relay"&&!restored->parts->used(15),"names round trip for active and unused parts");auto unnamed=project.clone();unnamed["parts"].getDynamicObject()->removeProperty("names");check(restored->restore(unnamed)&&restored->parts->name(1).isEmpty(),"older banks load with empty names");restored->prepareToPlay(48000,512);restored->requestPart(0);tick(*restored,audio);check(restored->trackSound[2][8]->get()==original.engines[2].parameters[8],"inactive part remains available after reopen");
        auto bad=project.clone();bad["parts"]["slots"][0]["curves"][0]["points"][1].getDynamicObject()->setProperty("x",0);auto before=juce::JSON::toString(restored->state(false));check(!restored->restore(bad)&&juce::JSON::toString(restored->state(false))==before,"malformed inactive part is rejected without partial project mutation");auto old=project.clone();old.getDynamicObject()->setProperty("layoutVersion",10);old.getDynamicObject()->removeProperty("parts");old["tracks"][0].getDynamicObject()->removeProperty("fmIndexDecay");check(restored->restore(old)&&restored->fmIndexDecay[0]->get()==0.f&&restored->parts->current.load()==0&&!restored->parts->used(1)&&restored->trackSound[2][8]->get()==.88f,"older projects become part one without losing the live sound");
        auto preset=p->enginePreset(2,"My metallic bell");preset["sound"].getDynamicObject()->setProperty("engine",1);check(restored->loadEnginePreset(0,preset)&&restored->engine(0)==1&&restored->trackSound[0][8]->get()==.88f&&restored->channel(0)==1,"named engine preset can load on any sound track while preserving MIDI assignment");auto presetFile=folder.getChildFile("My metallic bell.json");check(presetFile.replaceWithText(juce::JSON::toString(preset))&&restored->loadEnginePreset(1,juce::JSON::parse(presetFile)),"named engine preset saves and reloads from disk");preset["sound"].getDynamicObject()->setProperty("glide",2.);auto sound=restored->enginePreset(1,"Before");check(!restored->loadEnginePreset(1,preset)&&juce::JSON::toString(restored->enginePreset(1,"Before"))==juce::JSON::toString(sound),"malformed preset leaves sound intact");
    }
    {
        auto p=std::make_unique<CompanionProcessor>();p->prepareToPlay(48000,512);p->parts->mode.store(ProjectParts::aligned);p->parts->length.store(6);p->playing.store(true);p->clockActive.store(true);p->beats.store(5.9);p->requestPart(1);juce::AudioBuffer<float> audio(2,512);tick(*p,audio);check(p->parts->pending.load()==1&&p->parts->current.load()==0,"live processor holds queued part before grid");p->beats.store(6);tick(*p,audio);check(p->parts->current.load()==1,"live processor switches on six-beat boundary");p->playing.store(false);p->parts->programChannel.store(11);p->parts->programBase.store(64);juce::MidiBuffer midi;midi.addEvent(juce::MidiMessage::programChange(10,65),0);p->processBlock(audio,midi);check(p->parts->current.load()==1,"off-channel PC is ignored");midi.clear();midi.addEvent(juce::MidiMessage::programChange(11,79),0);p->processBlock(audio,midi);check(p->parts->current.load()==15,"incoming PC selects correct part at configured offset");p->setCurrentProgram(7);tick(*p,audio);check(p->getNumPrograms()==16&&p->getCurrentProgram()==7&&p->getProgramName(7)=="Part 08","DAW program API selects the same sixteen parts");
        float sourceCutoff=p->trackSound[0][8]->get();auto& lfo=p->modulation.lfos[0];lfo.target.store(4);lfo.amount.store(1);lfo.wave.store(3);lfo.trigger.store(ModulationCurve::midiNoteTrigger);midi.clear();midi.addEvent(juce::MidiMessage::programChange(11,66),0);midi.addEvent(juce::MidiMessage::controllerEvent(1,48,17),0);midi.addEvent(juce::MidiMessage::noteOn(13,60,(juce::uint8)100),128);p->processBlock(audio,midi);check(p->parts->current.load()==2&&std::abs(p->trackSound[0][8]->get()-17.f/127)<.00001f&&p->modulation.lfoOutput[0].load()>.99f,"downbeat program/note/CC packet applies first-step locks and MIDI LFO trigger to the new part");p->requestPart(7);tick(*p,audio);check(p->trackSound[0][8]->get()==sourceCutoff,"downbeat locks do not leak into the outgoing part");
        auto editor=std::make_unique<PixelEditor>(*p);editor->showHome();editor->resized();p->requestPart(15);tick(*p,audio);save(*editor,folder,"parts-home.png");p->parts->rename(15,"Night Pad");editor->showPerformance();save(*editor,folder,"named-part-header.png");editor->showHome();p->playing.store(true);p->clockActive.store(true);p->beats.store(6.2);p->requestPart(3);tick(*p,audio);save(*editor,folder,"parts-queued.png");p->parts->rename(3,"Copper Bells");editor->showPerformance();save(*editor,folder,"queued-part-header.png");p->beats.store(p->parts->dueBeat.load());tick(*p,audio);check((p->parts->lastSwitch.load()&255)==0xf3,"committed switch records the outgoing and incoming Part");editor->resized();save(*editor,folder,"part-switch-flash.png");PartSettingsPanel panel(*p);auto image=panel.createComponentSnapshot(panel.getLocalBounds());juce::FileOutputStream out(folder.getChildFile("parts-settings.png"));juce::PNGImageFormat().writeImageToStream(image,out);
    }
    {
        auto p=std::make_unique<CompanionProcessor>();p->prepareToPlay(48000,512);p->parts->mode.store(ProjectParts::immediate);juce::WaitableEvent entered,release;std::thread edit([&]{const juce::ScopedLock lock(p->modulation2.settingsMutex());entered.signal();release.wait(2000);});check(entered.wait(2000),"curve editor contention starts");juce::AudioBuffer<float> audio(2,512);p->requestPart(1);tick(*p,audio);check(p->parts->current.load()==0&&p->parts->pending.load()==1,"contended curve defers the entire part instead of partially applying or blocking audio");release.signal();edit.join();tick(*p,audio);check(p->parts->current.load()==1,"deferred part completes once the curve edit releases");
    }
    {
        auto p=std::make_unique<CompanionProcessor>();p->hostingEnabled=true;RecorderDevice device;device.connected=true;device.backend="Test";device.name="DT multi input";device.inputs.add("Main L");device.inputs.add("Main R");RecorderRouting::Plan plan;for(int i=0;i<8;++i){device.inputs.add("DT "+juce::String(i+1));device.enabledInputs.setBit(i+2);}for(int i=0;i<8;++i){RecorderLane lane;lane.name="DT "+juce::String(i+1);lane.bind(0,i+2,device);plan.lanes.push_back(lane);}p->setRecorderDevice(device);p->recorderRouting.replace(plan);p->setPlayConfigDetails(8,2,48000,512);p->prepareToPlay(48000,512);
        juce::AudioBuffer<float> audio(8,512);audio.clear();for(int c=0;c<8;++c)for(int i=0;i<512;++i)audio.setSample(c,i,(c+1)*.05f);juce::MidiBuffer midi;for(int ch=1;ch<=4;++ch)midi.addEvent(juce::MidiMessage::noteOn(ch,60,(juce::uint8)100),0);p->processBlock(audio,midi);check(p->inputMeters.level[0]==0&&p->inputMeters.level[1]==0,"disabled main inputs never inherit compacted track meters");for(int c=0;c<8;++c)check(std::abs(p->inputMeters.level[(size_t)c+2].load()-(c+1)*.05f)<.000001f,"all eight hardware meters retain physical input mapping");for(int i=0;i<4;++i)check(p->activityMeters.level[(size_t)i].load()>0,"all four Companion stem meters are active");
        p->selectTrack(7);p->setPage(2);auto editor=std::make_unique<PixelEditor>(*p);editor->showPerformance();
        save(*editor,folder,"recorder-twelve-meters.png");
        auto pixel=[&](const juce::Image& image,int x,int y)
        {
            auto pos=editor->coreToView({x+.5f,y+.5f});
            return image.getPixelAt((int)pos.x,(int)pos.y);
        };
        auto image=editor->createComponentSnapshot(editor->getLocalBounds());
        int previous=0;
        for(int i=0;i<12;++i)
        {
            int x=i<8?42+i*30:350+(i-8)*35;
            int lit=0;
            for(int y=150;y<222;++y)lit+=pixel(image,x,y)==companion::display::yellow;
            check(lit>0&&pixel(image,x,219)==companion::display::yellow,"all twelve meter bars grow up from a common baseline");
            if(i<8){check(lit>=previous,"ordered input levels fill progressively higher bars");previous=lit;}
        }
        check(pixel(image,291,219)!=companion::display::yellow&&pixel(image,315,219)!=companion::display::yellow,
            "disabled Main channels do not show track levels");
        device.enabledInputs.setRange(0,2,true);
        p->setRecorderDevice(device);
        p->setPlayConfigDetails(10,2,48000,512);
        p->prepareToPlay(48000,512);
        juce::AudioBuffer<float> mainAudio(10,512);mainAudio.clear();
        for(int i=0;i<512;++i){mainAudio.setSample(0,i,.6f);mainAudio.setSample(1,i,.02f);}
        midi.clear();p->processBlock(mainAudio,midi);
        auto click=editor->coreToView({297.f,73.f});
        auto now=juce::Time::getCurrentTime();
        editor->mouseDown(juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(),click,
            juce::ModifierKeys::leftButtonModifier,1,0,0,0,0,editor.get(),editor.get(),now,click,now,1,false));
        check(p->recorderRouting.snapshot().recordMain,"REC Main button arms the separate stereo take");
        auto mainImage=editor->createComponentSnapshot(editor->getLocalBounds());
        check(pixel(mainImage,291,187)==companion::display::yellow&&pixel(mainImage,315,187)!=companion::display::yellow
              &&pixel(mainImage,315,219)==companion::display::yellow,"Main L and R show separate levels");
        save(*editor,folder,"recorder-main-lr.png");
        device.enabledInputs.setRange(0,2,false);
        p->setRecorderDevice(device);
        p->setPlayConfigDetails(8,2,48000,512);
        p->prepareToPlay(48000,512);
        audio.clear();for(int c=0;c<8;++c)for(int i=0;i<512;++i)audio.setSample(c,i,(c+1)*.05f);
        midi.clear();p->processBlock(audio,midi);
        auto stereo=plan.lanes.front();stereo.stereo=true;stereo.bind(1,9,device);
        stereo.name="Very long stereo overheads";p->recorderRouting.edit(0,stereo);
        auto stereoImage=editor->createComponentSnapshot(editor->getLocalBounds());
        for(int y=150;y<222;++y)check(pixel(stereoImage,42,y)==pixel(image,252,y),"stereo meter follows the louder physical channel including its held peak");
        stereo.bind(1,1,device);p->recorderRouting.edit(0,stereo);
        auto offline=editor->createComponentSnapshot(editor->getLocalBounds());
        check(pixel(offline,42,219)!=companion::display::yellow,"unavailable right input disables the entire lane meter");
        p->recorderRouting.replace(plan);
        editor->setSize(756,450);save(*editor,folder,"recorder-minimum.png");
        editor->setSize(1008,600);
        auto event=[&](int x,int y,bool fine=false)
        {
            auto pos=editor->coreToView({(float)x,(float)y});auto time=juce::Time::getCurrentTime();
            return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(),pos,juce::ModifierKeys::leftButtonModifier|(fine?juce::ModifierKeys::shiftModifier:0),1,0,0,0,0,editor.get(),editor.get(),time,pos,time,1,false);
        };
        auto drag=[&](int x,int y,int delta,bool fine=false)
        {
            auto start=event(x,y,fine),end=event(x,y-delta,fine);
            editor->mouseDown(start);editor->mouseDrag(end);editor->mouseUp(end);
        };
        auto state=juce::JSON::toString(p->state(false));
        editor->mouseMove(event(42,160));save(*editor,folder,"recorder-hover.png");drag(42,160,20);
        check(state==juce::JSON::toString(p->state(false)),"recorder bars are read-only");
        p->setPage(0);editor->showPerformance();
        for(int i=0;i<6;++i)p->setControl(i,.4f);
        for(int i=0;i<6;++i)
        {
            const int x=i<4?46+i*84:370+(i-4)*60;
            drag(x,164,13);
            for(int k=0;k<6;++k)check(std::abs(p->controlValue(k)-(k<=i?.5f:.4f))<.00001f,"each mixer strip edits its own gain");
            drag(x,151,9,true);check(std::abs(p->controlValue(i)-.51f)<.00001f,"Shift drag keeps fine adjustment");
            p->setControl(i,.5f);
        }
        editor->mouseDoubleClick(event(42,151));check(p->controlValue(0)==1,"track fader resets to unity");
        p->setControl(4,.3f);editor->mouseDoubleClick(event(370,151));check(p->monitorGain.load()==1,"return resets to unity halfway up its rail");
        p->setControl(1,.74f);p->setControl(2,.62f);p->setControl(3,.83f);p->setControl(5,.92f);
        save(*editor,folder,"comp-mixer.png");
        p->setPage(1);editor->showPerformance();save(*editor,folder,"dt-mixer-unknown.png");
        editor->mouseDown(event(37,156));editor->mouseDrag(event(39,156));editor->mouseUp(event(39,156));
        check(!p->hardware.levelKnown[0].load(),"horizontal movement does not guess an unset hardware gain");
        check(p->hardware.takeMessages().isEmpty(),"opening DT mixer emits no hardware changes");
        for(int i=0;i<8;++i)
        {
            int x=37+58*i;
            drag(x,190-10*i,13);
            auto sent=p->hardware.takeMessages();
            check(sent.getNumEvents()==1,"one hardware message per edited strip");
            auto message=(*sent.begin()).getMessage();
            check(message.getChannel()==i+1&&message.getControllerNumber()==95&&message.getControllerValue()==juce::roundToInt((39+10*i)*127.f/130),"DT drag follows the displayed rail on its own CC95 channel");
            editor->mouseDoubleClick(event(x,160));check(p->hardware.takeMessages().isEmpty(),"DT double-click never invents a hardware default");
        }
        save(*editor,folder,"dt-mixer.png");
        editor->setSize(756,450);save(*editor,folder,"dt-mixer-minimum.png");p->setPage(0);editor->showPerformance();save(*editor,folder,"comp-mixer-minimum.png");
        p->setPage(2);editor->showPerformance();
        auto takes=folder.getChildFile("parts-recording");check(p->startRecording(takes).wasOk(),"recording starts with eight routed inputs");p->parts->mode.store(ProjectParts::immediate);p->requestPart(4);audio.clear();midi.clear();p->processBlock(audio,midi);check(p->parts->current.load()==4&&p->recorder.isRecording()&&p->recorder.samples()==512,"part switching preserves active recording and sample counter");
        save(*editor,folder,"recorder-running.png");
        editor->mouseDown(event(240,75));editor->mouseUp(event(240,75));
        check(p->recorder.isRecording(),"gap between stop and folder cannot end a take");
        p->recorder.stop();p->releaseResources();check(p->inputMeters.level[2]==0,"hardware meter state clears when device stops");
    }
    std::puts("PASS: sixteen persistent project parts, timestamped beat scheduling, PC mapping, held notes and transition smoothing, engine presets, twelve recorder meters and uninterrupted capture");
}
