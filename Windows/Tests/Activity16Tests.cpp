#include "Processor.h"
#include "PixelEditor.h"
#include <cstdio>
#include <cstdlib>
#include <limits>

namespace {
void check(bool ok,const char* message){if(!ok){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}}
void save(PixelEditor& editor,const juce::File& folder,const char* name){auto image=editor.createComponentSnapshot(editor.getLocalBounds());juce::FileOutputStream out(folder.getChildFile(name));check(out.openedOk(),"activity preview opens");out.setPosition(0);out.truncate();juce::PNGImageFormat().writeImageToStream(image,out);}
}
void runActivity16Tests(const juce::File& folder)
{
    {
        companion::ActivityMeters m;m.publish(0,.8f,.01);check(m.level[0]==.8f&&m.peak[0]==.8f&&m.level[1]==0,"meter attack is immediate and tracks independent");
        for(int i=0;i<10;++i)m.publish(0,0,.01);check(m.level[0]>.4f&&m.level[0]<.8f&&m.peak[0]==.8f,"meter falls smoothly while peak holds");
        for(int i=0;i<300;++i)m.publish(0,0,.01);check(m.level[0]==0&&m.peak[0]<.001f,"silence clears the meter and peak falls after hold");
        m.publish(1,std::numeric_limits<float>::quiet_NaN(),.01);check(m.level[1]==0&&companion::ActivityMeters::height(2)==1&&companion::ActivityMeters::height(-1)==0&&companion::ActivityMeters::height(.1f)>.1f,"nonfinite audio and display bounds are safe with perceptual scaling");
        m.publish(3,1,.01);m.reset();check(m.level[3]==0&&m.peak[3]==0,"device stop/reset clears activity");
        companion::ActivityVisuals v;v.context(0);v.control(0,.4f,.4f,false,1);check(v.flash(0,1)==0,"initial page has no false flash");
        v.control(0,.6f,.6f,false,1.01);check(v.flash(0,1.01)>.99f&&v.flash(0,1.12)==0,"external parameter changes flash briefly and expire");
        v.control(0,.7f,.7f,true,1.2);check(v.flash(0,1.2)==0,"manual gestures suppress flash");v.context(1);v.control(0,.1f,.1f,false,1.3);check(v.flash(0,1.3)==0,"page change re-seeds displayed controls");
        v.control(0,.1f,.2f,false,1.4);check(v.flash(0,1.4)>.99f,"effective modulation change flashes without moving base");v.control(0,.1f,.3f,false,1.51);check(v.flash(0,1.51)==0,"continuous modulation flashes at a restrained cadence");v.control(0,.1f,.4f,false,1.66);check(v.flash(0,1.66)>.99f,"modulation pulse can recur");
        v.beat(true,true,2.1,2);check(v.pulse(2)>.99f,"playing clock pulses at beat/start");v.beat(true,true,2.8,2.2);check(v.pulse(2.2)==0,"same beat does not repeat");v.beat(true,true,3.01,2.3);check(v.pulse(2.3)>.99f,"new beat pulses");v.beat(false,true,3.01,2.31);check(v.pulse(2.31)==0,"stopped clock has no beat pulse");v.beat(true,false,4,2.4);check(v.pulse(2.4)==0,"unavailable clock cannot invent a pulse");
    }
    {
        auto p=std::make_unique<CompanionProcessor>(),reference=std::make_unique<CompanionProcessor>();p->prepareToPlay(48000,512);reference->prepareToPlay(48000,512);p->selectTrack(0);p->setPage(1);reference->selectTrack(0);reference->setPage(1);
        auto editor=std::make_unique<PixelEditor>(*p);editor->showPerformance();editor->resized();editor->refreshIndicators();
        juce::AudioBuffer<float> audio(2,512),expected(2,512);juce::MidiBuffer midi;p->processBlock(audio,midi);check(p->activityMeters.level[0]==0,"silent engine meter is dark");reference->processBlock(expected,midi);
        midi.clear();midi.addEvent(juce::MidiMessage::noteOn(1,60,(juce::uint8)100),0);midi.addEvent(juce::MidiMessage::controllerEvent(1,48,41),0);
        for(int block=0;block<12;++block){auto copy=midi;p->processBlock(audio,midi);reference->processBlock(expected,copy);midi.clear();for(int c=0;c<2;++c)for(int s=0;s<512;++s)check(std::abs(audio.getSample(c,s)-expected.getSample(c,s))<.000001f,"rendering activity leaves audio identical to unopened editor");}
        editor->refreshIndicators();check(editor->controlFlash(4)>.9f&&p->activityMeters.level[0]>0&&p->activityMeters.level[1]==0,"real fixed CC flashes cutoff and sounding track alone meters");
        auto state=juce::JSON::toString(p->state(false));for(int i=0;i<3;++i)editor->createComponentSnapshot(editor->getLocalBounds());check(juce::JSON::toString(p->state(false))==state,"paint and activity reads preserve stored project values");
        p->masterLevel->setValueNotifyingHost(0);for(int i=0;i<15;++i)p->processBlock(audio,midi);check(p->activityMeters.level[0]>0,"track meter is measured before the master level");
        p->trackMix[0][3]->setValueNotifyingHost(0);for(int i=0;i<300;++i)p->processBlock(audio,midi);check(p->activityMeters.level[0]==0,"track meter follows individual output level and decays to silence");
        p->releaseResources();check(p->activityMeters.peak[0]==0,"resource release clears peak hold");
    }
    {
        auto p=std::make_unique<CompanionProcessor>();
        p->hostingEnabled=true;
        p->prepareToPlay(48000,512);
        auto editor=std::make_unique<PixelEditor>(*p);
        p->selectTrack(0);p->setPage(0);
        editor->showPerformance();editor->resized();
        auto route=[](ModulationCurve& curve,int r,int d,float amount){
            curve.targetTrack[r].store(0);curve.destination[r].store(d);curve.amount[r].store(amount);
        };
        auto& m1=p->modulation;auto& m2=p->modulation2;
        p->setControl(3,.5f);
        route(m1,0,3,.5f);route(m2,0,3,-.25f);
        m1.output.store(.75f);m2.output.store(.5f);
        CompanionProcessor::ModulationDisplay mod;
        check(p->effectiveControlValue(3,&mod)==.75f&&mod.assigned==3&&mod.active==3,"M1 and M2 sum to the live position");
        m2.enabled.store(false);
        check(p->effectiveControlValue(3,&mod)==.875f&&mod.assigned==3&&mod.active==1,"bypassed M2 retains its marker without movement");
        m2.enabled.store(true);
        route(m1,1,3,-.5f);
        check(p->effectiveControlValue(3,&mod)==.375f&&mod.assigned==3&&mod.active==2,"duplicate M1 routes can cancel");
        route(m1,1,0,.68f);route(m1,2,8,.55f);route(m1,3,14,.60f);
        route(m2,1,6,-.72f);route(m2,2,9,.55f);route(m2,3,12,.46f);
        route(m2,4,10,.5f);route(m2,5,49,0.f);
        const auto stored=juce::JSON::toString(p->state(false));
        auto image=editor->createComponentSnapshot(editor->getLocalBounds());
        auto pixel=[&](int x,int y){return image.getPixelAt((x+PixelEditor::bezelWidth)*2,(y+PixelEditor::railHeight)*2);};
        check(pixel(65-55,254)==companion::display::yellow&&pixel(65+38,254)==companion::display::yellow,"both curve badges appear beside OSC MIX");
        check(pixel(65+24,190-10)==companion::display::highlight,"modulation arc ends at the combined position");
        save(*editor,folder,"modulated-osc.png");
        m1.enabled.store(false);
        image=editor->createComponentSnapshot(editor->getLocalBounds());
        check(pixel(65-55,254)!=companion::display::yellow&&pixel(65+38,254)==companion::display::yellow,"bypassed curve badge dims independently");
        m1.enabled.store(true);
        check(juce::JSON::toString(p->state(false))==stored&&p->controlValue(3)==.5f,"rendering modulation preserves base parameters and routes");
        p->selectTrack(1);p->effectiveControlValue(3,&mod);
        check(mod.assigned==0&&mod.active==0,"curve markers stay on the destination track");
        p->selectTrack(0);p->setPage(1);p->setControl(4,.3f);
        save(*editor,folder,"modulated-filter.png");
        editor->setSize(756,450);editor->resized();
        save(*editor,folder,"modulated-filter-small.png");
        editor->setSize(1008,600);editor->resized();
        p->selectTrack(4);p->setPage(2);save(*editor,folder,"modulated-routes.png");
        std::puts("PASS: curve badges, combined arc, bypass, cancellation, track isolation and unchanged base state");
    }
    for(bool standalone:{false,true}){
        auto p=std::make_unique<CompanionProcessor>();p->hostingEnabled=standalone;p->prepareToPlay(48000,512);p->selectTrack(0);p->setPage(1);p->setControl(4,.35f);auto editor=std::make_unique<PixelEditor>(*p);editor->showPerformance();editor->resized();editor->refreshIndicators();
        p->modulation.targetTrack[0].store(0);p->modulation.destination[0].store(8);p->modulation.amount[0].store(.5f);p->modulation.output.store(.6f);editor->refreshIndicators();check(editor->controlFlash(4)>.9f&&std::abs(p->effectiveControlValue(4)-.65f)<.00001f&&p->controlValue(4)==.35f,"native modulation activity uses effective value and retains base");
        for(int t=0;t<4;++t)p->activityMeters.publish(t,.12f+(float)t*.22f,.01);p->modulation.output.store(-.7f);p->modulation2.output.store(.4f);p->playing.store(true);p->clockActive.store(true);p->beats.store(8.01);
        auto image=editor->createComponentSnapshot(editor->getLocalBounds());check(image.getWidth()==1008&&image.getHeight()==PixelEditor::defaultHeight,"expanded bezel preserves the core at default scale");
        auto pixel=[&](int x,int y){return image.getPixelAt(x*2,y*2);};check(pixel(4,75)==companion::display::yellow&&pixel(498,121)==companion::display::yellow&&pixel(498,211)==companion::display::yellow,"audio segments and signed modulation markers render at physical edges");check(pixel(475,21+PixelEditor::railHeight)==companion::display::yellow&&pixel(441,21+PixelEditor::railHeight)==juce::Colours::black,"beat pulse renders separately from the header counter");
        save(*editor,folder,standalone?"activity-filter-standalone.png":"activity-filter-daw.png");editor->showHome();save(*editor,folder,standalone?"activity-home-standalone.png":"activity-home-daw.png");p->selectTrack(4);p->setPage(0);editor->showPerformance();save(*editor,folder,standalone?"activity-curve-standalone.png":"activity-curve-daw.png");
        p->modulation.enabled.store(false);auto bypass=editor->createComponentSnapshot(editor->getLocalBounds());check(bypass.getPixelAt(498*2,85*2)==juce::Colour(0xff7b6a0b)&&bypass.getPixelAt(498*2,121*2)!=companion::display::yellow,"bypassed curve rail dims and returns to zero");p->modulation.enabled.store(true);
        auto event=[&](juce::Point<float> pos){auto time=juce::Time::getCurrentTime();return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(),pos,juce::ModifierKeys::leftButtonModifier,1,0,0,0,0,editor.get(),editor.get(),time,pos,time,1,false);};
        auto state=juce::JSON::toString(p->state(false));for(float x:{-8.f,486.f}){auto e=event(editor->coreToView({x,90}));editor->mouseDown(e);editor->mouseDoubleClick(e);editor->mouseUp(e);}check(juce::JSON::toString(p->state(false))==state,"bezel clicks never edit vertices, knobs or navigation");
        p->modulation.movePoint(1,.2f,.5f);p->modulation.lfos[0].target.store(4);p->modulation.lfos[0].amount.store(.5f);editor->refreshIndicators();p->modulation.lfoOutput[0].store(.2f);editor->refreshIndicators();check(editor->controlFlash(2)>.9f&&p->controlValue(2)==.5f&&std::abs(p->effectiveControlValue(2)-.7f)<.00001f,"selected stable vertex flashes on LFO movement while stored Y stays unchanged");save(*editor,folder,standalone?"activity-vertex-standalone.png":"activity-vertex-daw.png");
        p->selectTrack(0);p->setPage(1);for(auto size:{juce::Point<int>(756,450),juce::Point<int>(1512,900),juce::Point<int>(960,600)}){editor->setSize(size.x,size.y);editor->resized();p->setControl(4,.3f);auto down=event(editor->coreToView({65,190})),up=event(editor->coreToView({65,177}));editor->mouseDown(down);editor->mouseDrag(up);editor->refreshIndicators();check(std::abs(p->controlValue(4)-.4f)<.00001f&&editor->controlFlash(4)==0,"resized and letterboxed knob gestures map correctly and suppress manual flash");editor->mouseUp(up);}
    }
    std::puts("PASS: edge audio/modulation meters, clock pulse, MIDI/modulation value flashes, nonintrusive rendering and resized interaction");
}
