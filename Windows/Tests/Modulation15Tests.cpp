#include "Processor.h"
#include "PixelEditor.h"
#include <cstdio>
#include <cstdlib>

namespace {
void check(bool value,const char* message){if(!value){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}}
float oneHz(){return (float)(std::log(50.)/std::log(1000.));}
void linear(ModulationCurve& m){auto shape=m.snapshot();for(int i=0;i<shape.count;++i)m.movePoint(i,shape.points[(size_t)i].x,shape.points[(size_t)i].x);m.depth.store(1);m.bipolar.store(false);m.speed.store(0);}
void save(PixelEditor& editor,const juce::File& folder,const juce::String& name){auto image=editor.createComponentSnapshot(editor.getLocalBounds());juce::FileOutputStream out(folder.getChildFile(name));check(out.openedOk(),"new modulation preview opens");out.setPosition(0);out.truncate();juce::PNGImageFormat().writeImageToStream(image,out);}
}
void runModulation15Tests(const juce::File& folder)
{
    {
        auto owned=std::make_unique<ModulationCurve>();auto& m=*owned;
        for(int k=0;k<4;++k){auto& l=m.lfos[(size_t)k];l.target.store(4);l.amount.store(1);l.wave.store(2);l.speed.store(oneHz());l.trigger.store(k==0?0:k==1?1:2);}
        m.advance(12000,48000,0,false,false);check(std::abs(m.lfoOutput[0].load()+.5f)<.00002f&&std::abs(m.lfoOutput[1].load()+.5f)<.00002f&&m.lfoOutput[2].load()==0&&m.lfoOutput[3].load()==0,"four LFOs run independently and note-triggered sources wait for a note");
        m.transportStart();m.advance(12000,48000,0,true,true);check(std::abs(m.lfoOutput[0].load())<.00002f&&std::abs(m.lfoOutput[1].load()+.5f)<.00002f&&m.lfoOutput[2].load()==0,"transport start resets transport LFOs while free phase continues");
        m.noteOn(6000);m.advance(12000,48000,.5,true,true);check(std::abs(m.lfoOutput[2].load()+.75f)<.00002f&&std::abs(m.lfoOutput[3].load()+.75f)<.00002f,"MIDI note retriggers both assigned sources with the event's within-block offset");
        m.transportStart();m.advance(12000,48000,0,true,true);check(std::abs(m.lfoOutput[2].load()+.25f)<.00002f&&std::abs(m.lfoOutput[1].load()+.5f)<.00002f,"MIDI-triggered phase survives a transport restart");
        m.lfos[0].trigger.store(2);m.advance(512,48000,0,false,false);check(m.lfoOutput[0].load()==0,"entering MIDI-note mode disarms old phase until a fresh note");
        m.lfos[0].trigger.store(0);m.lfos[0].sync.store(true);m.lfos[0].speed.store(3.f/127);m.lfos[0].multiplier.store(8.f/14);m.restart();m.advance(4800,48000,100,false,false,90);check(std::abs(m.lfoOutput[0].load()+.1f)<.00002f,"free-trigger BPM LFO uses tempo/multiplier while transport is stopped");
        m.lfos[1].sync.store(true);m.lfos[1].speed.store(11.f/127);m.lfos[1].multiplier.store(6.f/14);m.restart();m.advance(256,48000,10,true,true);m.advance(256,48000,11.5,true,true);check(std::abs(m.lfoOutput[1].load())<.00002f,"transport BPM mode retains exact beat alignment");
        auto base=m.snapshot();for(int i=0;i<base.count;++i)m.movePoint(i,base.points[(size_t)i].x,.4f);for(auto& l:m.lfos){l.trigger.store(0);l.sync.store(false);l.wave.store(3);l.amount.store(.05f);l.target.store(4);}m.restart();m.advance(512,48000,0,false,false);check(std::abs(m.effectiveSnapshot().points[1].y-.6f)<.00002f&&m.snapshot().points[1].y==.4f,"all four LFO offsets sum on one stable vertex without modifying base geometry");m.removePoint(1);for(auto& l:m.lfos)check(l.target.load()==-1,"vertex deletion disconnects all four sources");
    }
    {
        auto owned=std::make_unique<ModulationCurve>();auto& m=*owned;linear(m);m.advance(480000,48000,0,false,false);check(std::abs(m.phase.load()-.5f)<.00001f,"forward reference reaches halfway");m.reverse.store(true);m.advance(48000,48000,0,false,false);check(std::abs(m.phase.load()-.45f)<.00001f&&std::abs(m.output.load()-.45f)<.00001f,"direction change moves left from current position without a mirrored jump");m.reverse.store(false);m.advance(48000,48000,0,false,false);check(std::abs(m.phase.load()-.5f)<.00001f,"forward resumes from the same location");
        m.reverse.store(true);m.loop.store(false);m.restart();m.advance(48000,48000,0,false,false);check(std::abs(m.phase.load()-.95f)<.00001f,"reverse restart begins at the right");m.advance(1920000,48000,0,false,false);check(m.phase.load()==0&&m.output.load()==0,"reverse one-shot holds the left endpoint");m.reverse.store(false);m.advance(48000,48000,0,false,false);check(std::abs(m.phase.load()-.05f)<.00001f,"changing direction can leave a held one-shot endpoint");
        m.reverse.store(true);m.loop.store(true);m.sync.store(true);m.speed.store(11.f/127);m.restart();m.advance(256,48000,8,true,true);m.advance(256,48000,9.5,true,true);check(std::abs(m.phase.load()-.5f)<.00001f,"reverse synced curve follows the selected beat duration");m.advance(256,48000,11,true,true);m.advance(256,48000,11.3,true,true);check(std::abs(m.phase.load()-.9f)<.00001f,"reverse loop wraps and continues leftward");
    }
    {
        auto m=std::make_unique<ModulationCurve>();linear(*m);m->advance(3360000,48000,0,false,false);check(std::abs(m->phase.load()-.5f)<.00001f,"legacy forward reference loops through several cycles");m->loop.store(false);m->advance(48000,48000,0,false,false);check(m->phase.load()==1,"existing forward one-shot lock keeps its old endpoint behavior after looping");m->loop.store(true);m->advance(48000,48000,0,false,false);check(std::abs(m->phase.load()-.6f)<.00001f,"existing forward loop lock resumes the original elapsed-time position");
    }
    {
        auto p=std::make_unique<CompanionProcessor>();p->prepareToPlay(48000,512);p->selectTrack(7);juce::AudioBuffer<float> audio(2,512);juce::MidiBuffer midi;
        for(auto* m:{&p->modulation,&p->modulation2})for(int k:{2,3}){auto& l=m->lfos[(size_t)k];l.trigger.store(2);l.amount.store(1);l.target.store(4);l.wave.store(2);l.speed.store(oneHz());}
        midi.addEvent(juce::MidiMessage::noteOn(1,60,(juce::uint8)100),0);midi.addEvent(juce::MidiMessage::noteOn(13,60,(juce::uint8)0),0);p->processBlock(audio,midi);check(p->modulation.lfoOutput[2].load()==0,"other channels and velocity-zero notes do not trigger curve LFOs");midi.clear();midi.addEvent(juce::MidiMessage::noteOn(13,60,(juce::uint8)100),256);p->processBlock(audio,midi);check(std::abs(p->modulation.lfoOutput[2].load()-(-1+2*256.f/48000))<.00002f&&p->modulation2.lfoOutput[2].load()==0,"off-page MIDI note triggers only its curve channel and observes event offset");
        midi.clear();for(auto pair:{std::pair<int,int>{14,3},{13,11}})midi.addEvent(juce::MidiMessage::controllerEvent(pair.first,pair.second,127),0);midi.addEvent(juce::MidiMessage::controllerEvent(14,38,127),0);midi.addEvent(juce::MidiMessage::controllerEvent(13,100,0),0);p->processBlock(audio,midi);check(p->modulation2.lfos[2].amount.load()==1&&p->modulation.lfos[3].amount.load()==1&&p->modulation2.reverse.load()&&!p->modulation.reverse.load()&&p->modulation.lfos[0].trigger.load()==0,"new LFO/trigger/direction CCs work on either curve off-page");
        std::array<bool,120> used {};for(int bank=0;bank<11;++bank)for(int slot=0;slot<8;++slot){int cc=companion::midi::modCC(bank,slot);if(cc>=0){check(cc<120&&!used[(size_t)cc],"all old/new modulation function banks have unique CCs");used[(size_t)cc]=true;}}for(int id=0;id<8;++id)for(int d=0;d<3;++d){int cc=companion::midi::vertexCC(id,d);check(!used[(size_t)cc],"four LFO banks never collide with vertex CCs");used[(size_t)cc]=true;}
        auto saved=p->state(false);p->selectTrack(4);p->setPage(8);saved=p->state(false);auto restored=std::make_unique<CompanionProcessor>();check(restored->restore(saved)&&restored->page.load()==8&&restored->modulation.lfos[3].trigger.load()==2&&restored->modulation2.reverse.load(),"four sources, trigger modes, direction and LFO4 page round trip");auto invalid=saved.clone();invalid["modulation"]["lfos"][3].getDynamicObject()->setProperty("trigger",3);auto unchanged=juce::JSON::toString(restored->state(false));check(!restored->restore(invalid)&&juce::JSON::toString(restored->state(false))==unchanged,"invalid new trigger rejects before partial mutation");
        auto old=p->modulation.save();old.getDynamicObject()->removeProperty("lfoVersion");old.getDynamicObject()->removeProperty("reverse");old["lfos"].getArray()->removeRange(2,2);for(auto& l:*old["lfos"].getArray())l.getDynamicObject()->removeProperty("trigger");auto legacy=std::make_unique<ModulationCurve>();check(legacy->restore(old)&&legacy->lfos[0].trigger.load()==1&&legacy->lfos[2].amount.load()==0&&legacy->lfos[3].target.load()==-1&&!legacy->reverse.load(),"two-LFO projects migrate with new sources unassigned and forward playback");
    }
    {
        auto p=std::make_unique<CompanionProcessor>();p->hostingEnabled=true;p->prepareToPlay(48000,512);auto editor=std::make_unique<PixelEditor>(*p);editor->showPerformance();p->selectTrack(4);p->setPage(4);editor->resized();
        auto event=[&](int x,int y){auto pos=editor->coreToView({(float)x,(float)y});auto time=juce::Time::getCurrentTime();return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(),pos,juce::ModifierKeys::leftButtonModifier,1,0,0,0,0,editor.get(),editor.get(),time,pos,time,1,false);};auto click=[&](int x,int y){auto e=event(x,y);editor->mouseDown(e);editor->mouseUp(e);};
        for(int k=0;k<4;++k){check(companion::modui::lfoIndex(p->page.load())==k&&editor->sectionLabel(2)=="LFO "+juce::String(k+1)+"/4","repeated section clicks visit all four sources with visible counters");check(p->controlName(3)=="VERTEX"&&p->controlName(7)=="AMOUNT"&&p->controlName(6)=="TRIGGER"&&p->controlEnabled(4)&&p->controlName(4)=="ENGINE","LFO layout places amount below destination and trigger in old smooth position");for(int mode=0;mode<3;++mode){p->setControl(6,mode/2.f);check(p->modulation.lfos[(size_t)k].trigger.load()==mode,"trigger knob exposes all three actual modes");}p->setControl(7,1);check(p->modulation.lfos[(size_t)k].amount.load()==1,"right-bottom knob edits the selected source amount");auto down=event(416,190);editor->mouseDoubleClick(down);check(p->modulation.lfos[(size_t)k].amount.load()==0,"amount reset targets each of the four sources");save(*editor,folder,"lfo-four-"+juce::String(k+1)+".png");click(299,282);}check(p->page.load()==4,"four-source section wraps to LFO1");
        auto& l=p->modulation.lfos[0];
        l.engineTarget.store(8*4);l.target.store(4);l.trigger.store(0);l.amount.store(-.2f);l.engineAmount.store(.3f);l.wave.store(3);
        check(p->controlText(4)=="T1 CUTOFF","engine menu label");
        save(*editor,folder,"lfo-engine.png");
        ModulationCurve restored;
        check(restored.restore(p->modulation.save())&&restored.lfos[0].engineAmount.load()==.3f&&restored.lfos[0].amount.load()==-.2f&&restored.lfos[0].engineTarget.load()==32&&restored.lfos[0].target.load()==4,"vertex and engine destinations round trip");
        auto previous=p->modulation.save();
        for(auto& item:*previous["lfos"].getArray())item.getDynamicObject()->removeProperty("engineAmount");
        check(restored.restore(previous)&&restored.lfos[0].engineAmount.load()==-.2f,"old shared depth migrates to both targets");
        restored.applySettings(p->modulation.settings());
        check(restored.lfos[0].engineTarget.load()==32,"part retains engine target");
        p->modulation2.lfos[0].engineTarget.store(32);
        p->selectTrack(0);p->setPage(1);p->setControl(4,.25f);
        juce::AudioBuffer<float> block(2,512);juce::MidiBuffer in;p->processBlock(block,in);
        check(std::abs(p->effectiveControlValue(4)-.55f)<.001f&&p->controlValue(4)==.25f,"direct LFO sums into cutoff without moving base");
        for(int k=0;k<2;++k)
        {
            p->selectTrack(0);p->setPage(1);
            editor->createComponentSnapshot(editor->getLocalBounds());
            click(k?111:18,258);
            check(p->track()==4+k&&p->page.load()==0,"M badge opens matching curve designer");
        }
        p->selectTrack(4);
        p->setPage(1);check(p->controlName(5)=="DIRECTION"&&p->controlCC(5)==38,"curve setup exposes reverse with its unique CC");click(182,190);check(p->modulation.reverse.load()&&p->controlText(5)=="REVERSE","direction knob toggles with a click");save(*editor,folder,"curve-reverse-page.png");
        for(int source:{0,1}){p->transport.source.store(source);p->transport.reset();juce::AudioBuffer<float> audio(2,512);juce::MidiBuffer midi;p->processBlock(audio,midi);editor->showHome();click(430,22);midi.clear();p->processBlock(audio,midi);bool start=false,clock=false;for(auto e:midi){start|=e.getMessage().isMidiStart();clock|=e.getMessage().isMidiClock();}check(start&&p->playing.load()&&(source==1||!clock),"home corner starts transport in either clock mode without generating slave clock");editor->showPerformance();click(450,22);midi.clear();p->processBlock(audio,midi);bool stop=false;for(auto e:midi)stop|=e.getMessage().isMidiStop();check(stop&&!p->playing.load(),"performance corner stops transport");}
        p->hostingEnabled=false;click(450,22);check(!p->toggleTransport(),"DAW transport remains host-owned");save(*editor,folder,"transport-corner.png");
    }
    std::puts("PASS: four LFOs, trigger phase rules, MIDI channels/offsets, unique CCs, reverse continuity/loop/one-shot, migration, four-page clicks and transport corners");
}
