#include "Processor.h"
#include "PixelEditor.h"
#include "FilterGraphic.h"
#include <cstdio>
#include <cstdlib>
#include <complex>

namespace {
void check(bool ok,const char* message){if(!ok){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}}
void snapshot(PixelEditor& editor,const juce::File& folder,const juce::String& name){auto image=editor.createComponentSnapshot(editor.getLocalBounds());juce::FileOutputStream out(folder.getChildFile(name));check(out.openedOk(),"new editor preview opens");out.setPosition(0);out.truncate();juce::PNGImageFormat().writeImageToStream(image,out);}
bool menuAction(const juce::PopupMenu& menu,int id,bool enabled=true){juce::PopupMenu::MenuItemIterator iterator(menu,true);while(iterator.next()){auto& item=iterator.getItem();if(item.itemID==id)return item.isEnabled==enabled;}return false;}
}
void runEditorActionsTests(const juce::File& folder)
{
    folder.createDirectory();
    {
        auto p=std::make_unique<CompanionProcessor>();p->hostingEnabled=true;
        p->prepareToPlay(48000,512);p->selectTrack(0);
        PixelEditor editor(*p);editor.showPerformance();
        for(int page:{0,1,2})
        {
            p->setPage(page);
            if(page!=0)for(int slot=0;slot<4;++slot)p->setControl(slot,.35f+slot*.1f);
            for(int width:{756,1008,2016})
            {
                editor.setSize(width,width*300/504);
                auto image=editor.createComponentSnapshot(editor.getLocalBounds());
                const juce::Image::BitmapData pixels(image,juce::Image::BitmapData::readOnly);
                auto start=editor.coreToView({40,54}).roundToInt(),end=editor.coreToView({90,101}).roundToInt();
                int intermediate=0,lit=0;
                for(int y=start.y;y<end.y;++y)for(int x=start.x;x<end.x;++x)
                {
                    int r=pixels.getPixelColour(x,y).getRed();
                    if(r>140&&r<companion::display::yellow.getRed()-4)++intermediate;
                    if(r==companion::display::yellow.getRed())++lit;
                }
                if(page==0)check(intermediate==0&&lit>60,"pixel dial draws a hard-edged active arc and pointer at each size");
                else check(intermediate>10,"envelopes retain smooth coverage at each window size");
                snapshot(editor,folder,"controls-"+juce::String(page)+"-"+juce::String(width)+".png");
            }
        }
    }
    for(int stages=1;stages<=4;++stages)for(double morph:{0.,1.,2.}){
        auto c=dtx_filter_coefficients(2000,.18,48000),extra=dtx_filter_extra_section(c);std::array<double,4> a {},b {};std::array<std::complex<double>,3> measured {};std::array<double,3> probes={500,2000,8000};
        for(int n=0;n<48000;++n){double y=dtx_filter_process(n==0?1.:0.,&a[0],&b[0],&c,morph);for(int k=1;k<stages;++k)y=dtx_filter_process(y,&a[(size_t)k],&b[(size_t)k],&extra,morph)*dtx_filter_extra_morph_gain(morph);for(size_t k=0;k<3;++k)measured[k]+=y*std::polar(1.,-juce::MathConstants<double>::twoPi*probes[k]*n/48000.);}
        for(size_t k=0;k<3;++k)check(std::abs(20*std::log10(std::abs(measured[k]))-companion::FilterGraphic::gainDb(c,morph,probes[k],48000,stages))<.001,"every slope response graphic matches independently transformed production-core impulses");
    }
    auto lowered=companion::FilterGraphic::make(1,0,0,48000,{18,169,211,43});check(lowered.points[0].y>189&&lowered.points[0].y<192,"neutral filter passband is visibly lower in the plot");
    {
        auto p=std::make_unique<CompanionProcessor>(),reference=std::make_unique<CompanionProcessor>();for(auto* synth:{p.get(),reference.get()}){synth->prepareToPlay(48000,512);synth->trackSound[0][8]->setValueNotifyingHost(.4f);}
        auto flat=p->modulation.snapshot();for(int i=0;i<flat.count;++i)p->modulation.movePoint(i,flat.points[(size_t)i].x,1);p->modulation.depth.store(1);p->modulation.bipolar.store(false);p->modulation.destination[0].store(48);p->modulation.amount[0].store(1);reference->filterStages[0]->setValueNotifyingHost(1);
        for(int test=0;test<2;++test){if(test){p->reset();reference->reset();p->modulation.destination[0].store(49);for(auto* synth:{p.get(),reference.get()}){synth->mono[0]->setValueNotifyingHost(1);synth->filterStages[0]->setValueNotifyingHost(0);}reference->glide[0]->setValueNotifyingHost(1);}
            juce::AudioBuffer<float> actual(2,512),expected(2,512);double energy=0;for(int block=0;block<12;++block){juce::MidiBuffer midi;if(block==0||block==4)midi.addEvent(juce::MidiMessage::noteOn(1,block?72:60,(juce::uint8)100),0);auto copy=midi;p->processBlock(actual,midi);reference->processBlock(expected,copy);for(int c=0;c<2;++c)for(int i=0;i<512;++i){check(std::abs(actual.getSample(c,i)-expected.getSample(c,i))<.000001f,"slope/glide modulation routes render identically to effective reference controls");energy+=actual.getSample(c,i)*actual.getSample(c,i);}}check(energy>.0001,"new modulation routes are tested with audible audio");}
        check(p->filterStages[0]->getIndex()==0&&p->glide[0]->get()==0,"slope/glide modulation preserves stored base automation values");
    }
    for(bool standalone:{false,true}){
        auto owned=std::make_unique<CompanionProcessor>();auto& p=*owned;p.hostingEnabled=standalone;p.prepareToPlay(48000,512);p.selectTrack(0);auto editor=std::make_unique<PixelEditor>(p);editor->showPerformance();editor->resized();
        auto event=[&](int x,int y,int modifier=0){auto position=editor->coreToView({(float)x,(float)y});auto time=juce::Time::getCurrentTime();return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(),position,juce::ModifierKeys::leftButtonModifier|modifier,1,0,0,0,0,editor.get(),editor.get(),time,position,time,1,false);};
        auto click=[&](int x){auto e=event(x,282);editor->mouseDown(e);editor->mouseUp(e);};int osc=standalone?65:80,filter=standalone?182:240,amp=standalone?299:395;
        check(editor->sectionLabel(0)=="OSC 1/2"&&editor->sectionLabel(1)=="FILT 1/2","native footer shows initial paired page numbers");click(osc);check(p.isVoicePage()&&p.nativeSection(0,p.page.load())==0&&editor->sectionLabel(0)=="OSC 2/2","reclick OSC opens voice/glide and updates its footer counter");p.setControl(0,1);p.setControl(1,.4f);check(p.controlCC(0)==70&&p.controlCC(1)==71,"OSC two retains voice/glide CCs");snapshot(*editor,folder,standalone?"osc-voice-standalone.png":"osc-voice-daw.png");
        click(filter);check(p.page.load()==1,"FILT first click opens its envelope and main controls");click(filter);check(p.isFilterDetailPage()&&p.controlCC(0)==68&&!p.controlEnabled(1),"reclick FILT opens slope page with only valid controls enabled");int slopePage=p.page.load();
        for(int choice=0;choice<4;++choice){p.setControl(0,choice/3.f);check(p.filterStages[0]->getIndex()==choice&&p.controlText(0)==juce::String((choice+1)*12)+" DB/OCT","all four actual filter slope choices display units");snapshot(*editor,folder,"filter-slope-"+juce::String(standalone?1:0)+"-"+juce::String(choice)+".png");}
        p.setControl(0,0);auto down=event(65,190),up=event(65,60);editor->mouseDown(down);editor->mouseDrag(up);editor->mouseUp(up);check(p.filterStages[0]->getIndex()==3,"slope control accepts vertical gestures in its lower-left column");editor->mouseDoubleClick(down);check(p.filterStages[0]->getIndex()==0,"double click resets slope to twelve dB");
        click(amp);check(editor->sectionLabel(0)=="OSC 2/2"&&editor->sectionLabel(1)=="FILT 2/2"&&editor->sectionLabel(2)=="AMP 1/2","inactive native footers keep remembered counters and single pages stay concise");click(filter);check(p.page.load()==slopePage,"FILT remembers its last subpage");click(osc);check(p.isVoicePage()&&p.mono[0]->get()&&p.glide[0]->get()==.4f,"OSC remembers voice subpage without changing values");click(osc);check(p.page.load()==0,"reclick OSC returns to oscillator controls");
        click(amp);click(amp);
        check(p.isAmpDetailPage(0,p.page.load()),"second AMP page opens envelope timing");
        auto toggle=event(240,126);editor->mouseDown(toggle);editor->mouseUp(toggle);
        click(amp);
        check(p.envelopeSync[0][1].load()&&p.controlText(0).endsWith(" BEAT")&&p.controlCC(0)==56,
            "amp sync changes timing units while preserving the original attack CC");
        p.envelopeSync[0][1].store(false);
        p.selectTrack(1);click(filter);check(p.page.load()==1,"track has independent filter subpage memory");click(filter);check(p.isFilterDetailPage(),"metallic engine also has a slope page");
        p.selectTrack(0);p.setPage(1);p.setControl(4,.1f);check(menuAction(editor->controlMenu(4),1)&&menuAction(editor->controlMenu(4),10)&&menuAction(editor->controlMenu(4),11),"knob menu offers reset and both curves on native parameters");
        editor->performControlAction(0,1,4,10);check(p.modulation.destination[0].load()==8&&p.modulation.targetTrack[0].load()==0&&p.modulation.amount[0].load()==.25f,"menu Add curve one creates the actual cutoff route at positive quarter amount");p.modulation.amount[0].store(-.7f);editor->performControlAction(0,1,4,10);check(p.modulation.destination[1].load()==-1&&p.modulation.amount[0].load()==-.7f,"repeat add preserves the existing route and amount");
        editor->performControlAction(0,1,5,11);check(p.modulation2.destination[0].load()==9,"curve two routes independently to resonance");check(menuAction(editor->controlMenu(4),40)&&menuAction(editor->controlMenu(4),20),"assigned menu offers edit and remove");editor->performControlAction(0,1,4,40);check(p.track()==4&&p.page.load()==2,"edit action opens the correct curve assignment page");
        p.selectTrack(1);p.setPage(0);editor->performControlAction(0,1,4,1);check(p.track()==1&&std::abs(p.trackSound[0][8]->get()-.62f)<.00001f,"captured menu reset targets original track/page without changing navigation");editor->performControlAction(0,1,4,20);check(p.modulation.destination[0].load()==-1&&p.modulation.amount[0].load()==0&&p.modulation2.destination[0].load()==9,"remove clears matching routes only");
        for(int r=0;r<8;++r){p.modulation.destination[(size_t)r].store(20+r);p.modulation.targetTrack[(size_t)r].store(2);}auto full=juce::JSON::toString(p.modulation.save());p.selectTrack(0);p.setPage(1);check(menuAction(editor->controlMenu(4),10,false)&&p.addControlModulation(0,1,4,0)<0&&juce::JSON::toString(p.modulation.save())==full,"full matrix disables add and never overwrites an existing route");
        p.modulation.destination[7].store(-1);int slope=p.filterDetailPage(0);check(p.addControlModulation(0,slope,0,0)==7&&p.modulation.destination[7].load()==48,"new slope is assignable from the context menu");
        p.modulation2.destination[7].store(-1);check(p.addControlModulation(0,standalone?4:3,1,1)>=0,"glide is also assignable while mode is not");check(p.controlModulationDestination(0,standalone?4:3,0)<0,"discrete voice mode cannot be accidentally modulated");
        p.setPage(slope);p.setControl(0,1);auto saved=p.state(false);auto copy=std::make_unique<CompanionProcessor>();copy->hostingEnabled=standalone;check(copy->restore(saved)&&copy->filterStages[0]->getIndex()==3&&copy->isFilterDetailPage()&&copy->modulation.destination[7].load()==48,"slope, navigation and new route destination round trip");auto malformed=saved.clone();malformed["tracks"][0].getDynamicObject()->setProperty("filterStages",5);check(!copy->restore(malformed)&&copy->filterStages[0]->getIndex()==3,"invalid slope rejects before any partial project mutation");auto old=saved.clone();old.getDynamicObject()->setProperty("layoutVersion",8);check(copy->restore(old)&&copy->filterStages[0]->getIndex()==0,"old projects restore original twelve dB slope");
        p.selectTrack(7);juce::AudioBuffer<float> audio(2,512);juce::MidiBuffer midi;midi.addEvent(juce::MidiMessage::controllerEvent(p.channel(0),68,85),0);p.processBlock(audio,midi);check(p.filterStages[0]->getIndex()==2&&p.filterStages[1]->getIndex()==0,"slope fixed CC works away from its page and respects track channel");
        check(p.getParameters().size()==213&&p.getParameters()[204]==p.masterLevel&&p.getParameters()[205]==p.filterStages[0],"four slope parameters append after all existing host ordinals");
        p.selectTrack(4);p.setPage(4);p.setControl(7,1);auto amountEvent=event(416,190);editor->mouseDoubleClick(amountEvent);check(p.modulation.lfos[0].amount.load()==0,"double click also resets modulation amount knobs");
        p.setPage(0);auto shape=p.modulation.snapshot();int id=shape.points[1].id;p.modulation.selectedPoint.store(1);p.modulation.movePoint(1,.2f,.1f);p.modulation.selectedPoint.store(2);check(p.resetControl(4,0,2,id)&&p.modulation.snapshot().points[1].y==1,"captured vertex reset uses stable identity even after selection changes");
        auto vertex=event(111,51);auto moved=event(146,76);
        editor->mouseDown(vertex);editor->mouseDrag(moved);editor->mouseUp(moved);
        auto point=p.modulation.snapshot().points[1];
        check(point.x==.25f&&point.y==.75f,"vertex drag snaps both coordinates to the visible grid");
        auto snappedVertex=event(133,76),free=event(146,79,juce::ModifierKeys::altModifier);
        editor->mouseDown(snappedVertex);editor->mouseDrag(free);editor->mouseUp(free);
        point=p.modulation.snapshot().points[1];
        check(std::abs(point.x-.28f)<.01f&&std::abs(point.y-.72f)<.02f&&point.x!=.25f,"Alt drag temporarily bypasses snapping");
        p.curveGrid[0].store(2);
        editor->mouseDoubleClick(event(186,102));
        auto added=p.modulation.snapshot();
        check(added.count==6&&added.points[2].x==.375f&&added.points[2].y==.5f,"double click adds a snapped point on the selected grid");
        p.curveGrid[1].store(0);
        check(copy->restore(p.state(false))&&copy->curveGrid[0].load()==2&&copy->curveGrid[1].load()==0,"grid preferences round trip independently");
        p.setPage(1);p.modulation.sync.store(true);p.modulation.speed.store(15.f/127);
        auto rateDown=event(65,100,juce::ModifierKeys::ctrlModifier),rateUp=event(65,92,juce::ModifierKeys::ctrlModifier);
        editor->mouseDown(rateDown);editor->mouseDrag(rateUp);editor->mouseUp(rateUp);
        check(p.modulation.cycleBeats()==6,"Ctrl drag steps from four to six beats on synced curve rate");
        p.setPage(0);
        p.modulation.speed.store(19.f/127);
        p.modulation.multiplier.store(7.f/14);
        p.curveBeatGrid[0].store(3);
        check(p.modulation.cycleBeats()==2.5&&companion::modui::timeGrid(p.modulation,2,3)==7.5,
              "synced grid applies the rate multiplier without rounding a partial subdivision");
        auto tripletStart=event(146,79),tripletEnd=event(174,79);
        editor->mouseDown(tripletStart);editor->mouseDrag(tripletEnd);editor->mouseUp(tripletEnd);
        check(std::abs(p.modulation.snapshot().points[1].x-2.f/7.5f)<.00001f,
              "triplet dragging stays on a beat line when the adjacent point blocks the closest line");
        editor->mouseDoubleClick(event(262,128));
        check(std::abs(p.modulation.snapshot().points[3].x-4.f/7.5f)<.00001f,
              "inserting a vertex snaps to a triplet based on the effective cycle length");
        check(copy->restore(p.state(false))&&copy->curveBeatGrid[0].load()==3&&copy->curveBeatGrid[1].load()==0,
              "beat divisions save per curve");
        auto legacyGrid=p.state(false);
        legacyGrid.getDynamicObject()->removeProperty("curveBeatGrid");
        check(copy->restore(legacyGrid)&&copy->curveBeatGrid[0].load()==0&&copy->curveGrid[0].load()==2,
              "older projects keep their grid density and default to beat snapping in sync mode");
        p.setPage(4);p.modulation.lfos[0].sync.store(true);p.modulation.lfos[0].speed.store(7.f/127);
        editor->mouseDown(rateDown);editor->mouseDrag(rateUp);editor->mouseUp(rateUp);
        check(p.modulation.lfoCycleBeats(0)==3,"Ctrl drag steps from two to three beats on synced LFO rate");
        int utilityOpens=0;editor->onUtility=[&]{++utilityOpens;};
        check(editor->keyPressed(juce::KeyPress(',',juce::ModifierKeys::ctrlModifier,0))&&utilityOpens==1,"Ctrl comma opens Utility without relying on a text character");
        p.selectTrack(7);p.setPage(0);p.monitorGain.store(.1f);check(p.resetControl(7,0,4)&&p.monitorGain.load()==1,"monitor knob resets to app's unity default");check(!p.canResetControl(6,0,0),"hardware defaults are never invented");
        p.selectTrack(4);p.setPage(5);auto original=juce::JSON::toString(p.modulation.save());check(editor->sectionLabel(2)=="LFO 2/4","footer follows a programmatically selected active subpage");click(182);click(182);check(editor->sectionLabel(1)=="ASSIGN 2/2"&&editor->sectionLabel(2)=="LFO 2/4","modulation footers show current and remembered subpages");click(65);auto footerBefore=editor->createComponentSnapshot(editor->getLocalBounds());click(65);auto footerAfter=editor->createComponentSnapshot(editor->getLocalBounds());auto footerStart=editor->coreToView({7,271}).roundToInt(),footerEnd=editor->coreToView({123,293}).roundToInt();int footerPixels=0;for(int y=footerStart.y;y<footerEnd.y;++y)for(int x=footerStart.x;x<footerEnd.x;++x)footerPixels+=footerBefore.getPixelAt(x,y)!=footerAfter.getPixelAt(x,y);check(footerPixels>10,"rendered bottom counter changes when the active section toggles");check(editor->sectionLabel(0)=="CURVE 2/2","curve footer counter toggles with actual section clicks");snapshot(*editor,folder,standalone?"footer-pages-standalone.png":"footer-pages-daw.png");click(416);check(editor->sectionLabel(0)=="CURVE 2/2"&&editor->sectionLabel(3)=="MIDI"&&juce::JSON::toString(p.modulation.save())==original,"footer navigation does not change modulation settings");p.selectTrack(5);p.setPage(0);check(editor->sectionLabel(0)=="CURVE 1/2"&&editor->sectionLabel(1)=="ASSIGN 1/2"&&editor->sectionLabel(2)=="LFO 1/4","each curve retains independent footer page state");
        p.selectTrack(0);for(int page:{1,2}){p.setPage(page);p.setControl(0,.4f);p.setControl(2,.6f);p.setControl(3,.7f);p.setControl(1,0);auto shortDecay=editor->createComponentSnapshot(editor->getLocalBounds());snapshot(*editor,folder,"adsr-decay-short-"+juce::String(standalone?1:0)+"-"+juce::String(page)+".png");p.setControl(1,1);auto longDecay=editor->createComponentSnapshot(editor->getLocalBounds());snapshot(*editor,folder,"adsr-decay-long-"+juce::String(standalone?1:0)+"-"+juce::String(page)+".png");int changed=0;for(int y=110;y<208;++y){for(int x=50;x<150;++x)check(shortDecay.getPixelAt(x+2*PixelEditor::bezelWidth,y+2*PixelEditor::railHeight)==longDecay.getPixelAt(x+2*PixelEditor::bezelWidth,y+2*PixelEditor::railHeight),"rendered attack remains pixel-identical after decay sweep");for(int x=700;x<912;++x)check(shortDecay.getPixelAt(x+2*PixelEditor::bezelWidth,y+2*PixelEditor::railHeight)==longDecay.getPixelAt(x+2*PixelEditor::bezelWidth,y+2*PixelEditor::railHeight),"rendered release remains pixel-identical after decay sweep");for(int x=180;x<370;++x)changed+=shortDecay.getPixelAt(x+2*PixelEditor::bezelWidth,y+2*PixelEditor::railHeight)!=longDecay.getPixelAt(x+2*PixelEditor::bezelWidth,y+2*PixelEditor::railHeight);}check(changed>100,"decay sweep visibly changes its own graph segment");}
    }
    std::puts("PASS: paired OSC/FILT clicks and memory, slope UI/CC/state/ordinals, reset gestures, captured context targets and safe add/edit/remove modulation");
}
