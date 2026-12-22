#include "Processor.h"
#include "PixelEditor.h"
#include "AdventureArt.h"
#include "AdventureStory.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace
{
void require(bool ok,const char* message){if(!ok){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}}
bool near(double a,double b,double tolerance=1e-6){return std::abs(a-b)<tolerance;}
template<typename Predicate> void until(Predicate predicate,const char* message)
{
    auto end=juce::Time::getMillisecondCounter()+8000;while(!predicate()&&juce::Time::getMillisecondCounter()<end)juce::Thread::sleep(10);require(predicate(),message);
}
std::shared_ptr<copperwild::Service> serviceAt(const juce::File& root)
{
    auto s=std::make_shared<copperwild::Service>(root);until([&]{return s->revision()>0;},"profile loads on background worker");return s;
}
void manifest(const juce::File& take,const juce::String& id,const copperwild::Stats& stats,bool complete=true,const juce::var& context={})
{
    require(take.createDirectory().wasOk(),"take folder");auto* d=new juce::DynamicObject();d->setProperty("rules",context.isObject()?copperwild::rulesVersion:1);d->setProperty("context",context);d->setProperty("stats",copperwild::saveStats(stats));auto* m=new juce::DynamicObject();m->setProperty("takeId",id);m->setProperty("recordedAt","2026-10-30T12:00:00Z");m->setProperty("complete",complete);m->setProperty("adventure",juce::var(d));require(take.getChildFile("Recording.json").replaceWithText(juce::JSON::toString(juce::var(m))),"test manifest");
}
void snapshot(juce::Component& c,const juce::File& root,const juce::String& name)
{
    juce::FileOutputStream stream(root.getChildFile(name+".png"));require(stream.openedOk(),"preview opens");require(juce::PNGImageFormat().writeImageToStream(c.createComponentSnapshot(c.getLocalBounds()),stream),"preview saved");
}
void equipmentInfoClick(copperwild::AdventureView& view,copperwild::ItemButton& item,bool recording)
{
    view.setVisible(true);
    struct VisibilityProbe : juce::ComponentListener {int changes=0;void componentVisibilityChanged(juce::Component&) override{++changes;}} probe;item.addComponentListener(&probe);
    auto position=view.getLocalPoint(&item.info,item.info.getLocalBounds().getCentre());auto* target=dynamic_cast<juce::Button*>(view.getComponentAt(position));
    require(target==&item.info,"pointer over lowercase i targets the independent description button");
    auto point=target->getLocalBounds().getCentre().toFloat();auto now=juce::Time::getCurrentTime();
    juce::MouseEvent down(juce::Desktop::getInstance().getMainMouseSource(),point,juce::ModifierKeys::leftButtonModifier,1,0,0,0,0,target,target,now,point,now,1,false);
    static_cast<juce::Component*>(target)->mouseDown(down);require(target->isDown(),"equipment info accepts mouse-down");
    for(int tick=0;tick<3;++tick)view.refresh(recording,20);
    require(target->isDown()&&probe.changes==0,"equipment-info press survives refreshes without hiding its parent");item.removeComponentListener(&probe);
    juce::MouseEvent up(juce::Desktop::getInstance().getMainMouseSource(),point,juce::ModifierKeys(),1,0,0,0,0,target,target,now,point,now,1,false);static_cast<juce::Component*>(target)->mouseUp(up);
}
void rulesChecks()
{
    copperwild::Activity a;a.active[0]=a.active[1]=true;a.engines={0,1,2,3};a.curves={true,true};a.midiChanged=true;
    for(double rate:{44100.,48000.,96000.})for(int block:{64,512,2048})
    {
        copperwild::Telemetry t;int64_t remaining=(int64_t)rate*60;
        while(remaining>0){int frames=(int)std::min<int64_t>(block,remaining);t.add(frames,rate,a);remaining-=frames;}
        auto r=copperwild::reward(t.stats);require(near(r.xp,3)&&near(r.skills[0],1)&&near(r.skills[1],1),"time and activity caps independent of rate and buffer size");require(near(r.engines[0],.5)&&near(r.engines[1],.5)&&near(r.slots[0],.2),"engine and slot budgets shared between sounding tracks");
    }
    copperwild::Telemetry quiet;quiet.add(48000*60,48000,{});require(near(copperwild::reward(quiet.stats).xp,2),"quiet recording earns full base XP");
    auto s=quiet.stats;s.seconds=-1;require(copperwild::reward(s).xp==0,"invalid stats cannot create rewards");s=quiet.stats;s.curveSeconds[0]=1000;require(!copperwild::valid(s),"out-of-range stats rejected");
    copperwild::Telemetry whole,left,right;for(int i=0;i<2000;++i){whole.add(512,48000,a);(i<1000?left:right).add(512,48000,a);}require(near(copperwild::reward(whole.stats).xp,copperwild::reward(left.stats).xp+copperwild::reward(right.stats).xp),"splitting takes adds no completion or rounding bonus");
    require(copperwild::level(9.99)==1&&copperwild::level(10)==2&&copperwild::level(45)==3&&copperwild::level(105)==4,"gentle first level with increasing later costs");require(copperwild::lootIndex(123,0)==copperwild::lootIndex(123,0),"loot opportunities deterministic");
    using namespace copperwild;
    require(salvage(119.99,0).rolls==0&&salvage(120,0).rolls==1&&salvage(300,0).rolls==2&&salvage(600,0).rolls==3&&salvage(1200,0).rolls==4&&salvage(3000,0).rolls==5,"opening finds at two, five, ten and twenty minutes then thirty-minute intervals");
    require(salvage(1799,0,3).rolls==0&&salvage(1800,0,3).rolls==1,"pending preview-20 takes retain their original salvage cadence");
    int64_t rolls=0;double carry=0;for(int i=0;i<2000;++i){auto r=salvage(carry+4.75,rolls);rolls+=r.rolls;carry=r.carry;}auto merged=salvage(9500,0);require(rolls==merged.rolls&&near(carry,merged.carry)&&salvage(carry,rolls).rolls==0,"short takes carry early finds without extra splitting or completion bonuses");
    copperwild::Telemetry bench;auto start=std::chrono::steady_clock::now();for(int i=0;i<1000000;++i)bench.add(512,48000,a);auto ns=std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-start).count()/1000000.;require(bench.stats.seconds>10000,"telemetry benchmark is evaluated");std::printf("PERF: bounded telemetry %.1f ns/block\n",ns);
}
void persistenceChecks(const juce::File& root)
{
    auto profile=root.getChildFile("profile"),take=root.getChildFile("receipt-retry");auto service=serviceAt(profile);auto id=juce::Uuid().toString();copperwild::Stats stats;stats.seconds=480;stats.curveSeconds[0]=480;
    service->registerTake(id,take);manifest(take,id,stats);require(take.getChildFile("Adventure.json").createDirectory().wasOk(),"simulate receipt write failure");service->completed();
    until([&]{return service->snapshot()["journal"].size()==1;},"awards commit even when receipt must retry");auto first=service->snapshot();require(near((double)first["xp"],80)&&first["owned"].size()==4,"XP and eight-minute loot milestone committed together");
    auto sightings=first["journal"][0]["sightings"];require(sightings.isArray()&&sightings.size()==2&&(int)sightings[0]==0&&(int)sightings[1]==1,"completed journal records crawler and wisp sightings without a live combat view");
    service.reset();require(take.getChildFile("Adventure.json").deleteFile(),"clear simulated receipt failure");service=serviceAt(profile);until([&]{return take.getChildFile("Adventure.json").existsAsFile();},"pending receipt recovers on startup");require(service->snapshot()["journal"].size()==1&&near((double)service->snapshot()["xp"],80),"recovery never repeats an applied award");
    service->registerTake(id,take);service->completed();require(service->waitForIdle(),"duplicate completion settles");require(service->snapshot()["journal"].size()==1,"repeated stop and copied take UUID deduplicated");
    auto item=(int)service->snapshot()["owned"][3];service->equip(copperwild::items[(size_t)item].slot,item);require(service->waitForIdle(),"equipment persists");require((int)service->snapshot()["equipped"][copperwild::items[(size_t)item].slot]==item,"owned item equipped");
    service->setEnabled(false);require(service->waitForIdle(),"disable setting persists");service.reset();service=serviceAt(profile);require(!service->enabled(),"background disabled state survives restart");service->setEnabled(true);require(service->waitForIdle(),"re-enable progresses");
    // Independent workers share one profile and serialize complete transactions.
    auto other=serviceAt(profile);for(int i=0;i<2;++i){auto t=root.getChildFile("concurrent-"+juce::String(i));auto uuid=juce::Uuid().toString();manifest(t,uuid,stats);(i?other:service)->registerTake(uuid,t);}(other)->completed();service->completed();
    until([&]{auto p=juce::JSON::parse(profile.getChildFile("Profile.json"));return p["journal"].size()==3;},"concurrent writers preserve both awards");other.reset();service->setReducedMotion(false);require(service->waitForIdle(),"backup includes latest ledger");service.reset();
    require(profile.getChildFile("Profile.json").replaceWithText("{broken"),"simulate corrupt profile");service=serviceAt(profile);require(service->snapshot()["journal"].size()==3,"corrupt profile recovers valid backup");service.reset();
    auto future=juce::JSON::parse(profile.getChildFile("Profile.json"));future.getDynamicObject()->setProperty("schema",999);auto futureText=juce::JSON::toString(future);require(profile.getChildFile("Profile.json").replaceWithText(futureText),"future profile fixture");{copperwild::Service unavailable(profile);require(!unavailable.waitForIdle(150),"future schema is not loaded");}require(profile.getChildFile("Profile.json").loadFileAsString()==futureText,"future schema preserved without reset");
}
void recordingChecks(const juce::File& root,const juce::File& effect)
{
    auto service=serviceAt(root.getChildFile("recording-profile"));auto p=std::make_unique<CompanionProcessor>(),reference=std::make_unique<CompanionProcessor>();p->hostingEnabled=reference->hostingEnabled=true;p->recorder.setAdventureService(service);
    auto disabledService=serviceAt(root.getChildFile("reference-disabled"));disabledService->setEnabled(false);require(disabledService->waitForIdle(),"reference disables progression");reference->recorder.setAdventureService(disabledService);
    for(auto* q:{p.get(),reference.get()}){auto effects=q->rackForTrack(0).discover(effect);require(effects.size()==1&&q->loadPlugin(1,effects[0],0).isEmpty(),"audio identity insert fixture loads");q->prepareToPlay(48000,512);q->selectTrack(7);q->setPage(2);q->modulation.destination[0].store(8);q->modulation.targetTrack[0].store(0);q->modulation.amount[0].store(.3f);q->modulation2.midiEnabled.store(true);q->modulation2.destination[0].store(40);q->modulation2.targetTrack[0].store(0);q->modulation2.amount[0].store(.2f);require(q->startRecording(root.getChildFile("audio-takes")).wasOk(),"recording starts");}
    auto take=p->recorder.folder();auto editor=std::make_unique<PixelEditor>(*p);editor->showPerformance();require(!editor->adventureIsOpen(),"RPG starts closed");
    juce::AudioBuffer<float> audio(2,512),expected(2,512);juce::MidiBuffer midi;std::array<double,2> timings {};
    for(int block=0;block<128;++block)
    {
        midi.clear();if(block==0)midi.addEvent(juce::MidiMessage::noteOn(1,60,(juce::uint8)100),0);if(block%8==0)midi.addEvent(juce::MidiMessage::controllerEvent(1,48,20+block/2),0);
        if(block==64){editor->openAdventure();require(editor->adventureIsOpen(),"hidden view opens while recording");}
        if(block==16)editor->openSoundSlot(2);if(block==24)editor->returnToRecorder();
        if(block==32)editor->openCurveEditor(0);if(block==40)editor->returnToRecorder();
        if(block==48)editor->openCurveEditor(1);if(block==56)editor->returnToRecorder();
        if(block==80)editor->openSoundSlot(1);if(block==88){editor->returnToRecorder();require(!editor->adventureIsOpen(),"return to recorder keeps the RPG hidden until its rune is clicked");}
        if(block==96)editor->toggleAdventure();
        if(block==104)editor->showHardwarePage(2);
        if(block==112)editor->toggleAdventure();
        if(block==120){editor->toggleAdventure();require(p->track()==6&&p->page.load()==2&&!editor->adventureIsOpen(),"RPG cannot open from SEND while recording");}

        auto copy=midi;auto start=std::chrono::steady_clock::now();reference->processBlock(expected,copy);auto middle=std::chrono::steady_clock::now();p->processBlock(audio,midi);auto end=std::chrono::steady_clock::now();timings[0]+=std::chrono::duration<double,std::micro>(middle-start).count();timings[1]+=std::chrono::duration<double,std::micro>(end-middle).count();
        for(int c=0;c<2;++c)require(std::memcmp(audio.getReadPointer(c),expected.getReadPointer(c),512*sizeof(float))==0,"game leaves every rendered audio sample identical");
        require(midi.getNumEvents()==copy.getNumEvents(),"game leaves outgoing MIDI count unchanged");auto it=copy.begin();for(auto event:midi){auto e=*it++;require(event.samplePosition==e.samplePosition&&event.numBytes==e.numBytes&&std::memcmp(event.data,e.data,(size_t)e.numBytes)==0,"game leaves outgoing MIDI bytes and timing identical");}
    }
    editor->returnToRecorder();p->recorder.stop();p->recorder.stop();reference->recorder.stop();service->completed();until([&]{return service->snapshot()["journal"].size()==1;},"saved take awarded without a game claim");
    auto data=juce::JSON::parse(take.getChildFile("Recording.json"));copperwild::Stats stats;require(copperwild::readStats(data["adventure"]["stats"],stats)&&near(stats.seconds,128*512/48000.),"stats match accepted audio frames");require(stats.curveSeconds[0]>0&&stats.curveSeconds[1]>0&&stats.midiSeconds>0&&stats.engineSeconds[0]>0,"both curves, incoming CC and native engine earn distinct skills");require(!p->state(false).hasProperty("adventure"),"character excluded from project state");
    std::printf("PERF: recorder callback baseline %.1f us; background RPG %.1f us (includes capture; informational)\n",timings[0]/128,timings[1]/128);
    auto* view=dynamic_cast<copperwild::AdventureView*>(editor->getChildComponent(1));require(view!=nullptr,"native accessible game component exists");
    for(auto size:{juce::Point<int>(756,450),juce::Point<int>(PixelEditor::defaultWidth,PixelEditor::defaultHeight),juce::Point<int>(2016,1200)})
    {
        editor->setSize(size.x,size.y);editor->resized();editor->closeAdventure();snapshot(*editor,root,"recorder-closed-"+juce::String(size.x));editor->openAdventure();
        for(int page=0;page<4;++page){view->setPage(page);view->refresh(false,p->recorder.seconds());snapshot(*editor,root,"adventure-"+juce::String(page)+"-"+juce::String(size.x));}
    }
    editor->showHome();require(!editor->adventureIsOpen(),"navigation closes game without affecting progression");editor.reset();
    require(p->startRecording(root.getChildFile("audio-takes")).wasOk(),"editor-free recording starts");midi.clear();p->processBlock(audio,midi);p->releaseResources();until([&]{return service->snapshot()["journal"].size()==2;},"resource release finalizes and awards without an editor");
    // Automatic error finalization also operates without the editor's timer.
    SessionRecorder recorder;recorder.setAdventureService(service);RecorderDevice device;RecorderRouting::Plan plan;require(recorder.start(root.getChildFile("errors"),48000,plan,device).wasOk(),"error fixture starts");std::array<juce::AudioBuffer<float>,4> stems;std::array<juce::MidiBuffer,2> curves;recorder.capture(audio,0,stems,audio,SessionRecorder::capacity+1,curves,120);until([&]{return !recorder.pendingFinalization();},"failed take finalizes automatically");recorder.stop();require(!(bool)juce::JSON::parse(recorder.folder().getChildFile("Recording.json"))["complete"],"failed take marked incomplete");service->completed();require(service->waitForIdle(),"incomplete take settles");require(service->snapshot()["journal"].size()==2,"failed recording grants no phantom rewards");
    CompanionProcessor plugin;require(!plugin.recorder.adventureService(),"plugin builds do not attach a profile service");
}
void attributionChecks(const juce::File& root,const juce::File& effect)
{
    auto service=serviceAt(root.getChildFile("attribution-profile"));
    enum Case {duplicate,slowCC,unmapped,emptyInsert,unusedEngine,disabledCurve,zeroDepth,heldCurve,clippedCurve,wrongEngineCurve,insertCurve,bypassedInsert,offline,engineSwitch};
    for(int test=duplicate;test<=engineSwitch;++test)
    {
        // These fixtures measure attribution, independently of the previous
        // take's asynchronous reward/storage transaction.
        require(service->waitForIdle(),"previous attribution award settles before next fixture");
        auto p=std::make_unique<CompanionProcessor>();p->hostingEnabled=true;p->recorder.setAdventureService(service);p->modulation.enabled.store(false);p->modulation2.enabled.store(false);
        if(test>=disabledCurve&&test<=bypassedInsert)
        {
            auto& m=p->modulation;m.enabled.store(test!=disabledCurve);m.depth.store(test==zeroDepth?0.f:1.f);m.bipolar.store(false);auto shape=m.snapshot();for(int i=0;i<shape.count;++i)m.movePoint(i,shape.points[(size_t)i].x,.75f);m.destination[0].store(test==wrongEngineCurve?24:test>=insertCurve?40:8);m.targetTrack[0].store(0);m.amount[0].store(.5f);
            if(test==clippedCurve)p->trackSound[0][8]->setValueNotifyingHost(1.f);
            if(test>=insertCurve){auto effects=p->rackForTrack(0).discover(effect);require(effects.size()==1&&p->loadPlugin(1,effects[0],0).isEmpty(),"insert effect fixture loads");if(test==bypassedInsert)p->trackMix[0][5]->setValueNotifyingHost(1);}
        }
        if(test==offline)p->setNonRealtime(true);
        p->prepareToPlay(48000,512);require(p->startRecording(root.getChildFile("attribution-takes")).wasOk(),"attribution take starts");auto folder=p->recorder.folder();juce::AudioBuffer<float> audio(2,512);juce::MidiBuffer midi;
        for(int block=0;block<64;++block)
        {
            midi.clear();if(block==0||test==engineSwitch&&block==32)midi.addEvent(juce::MidiMessage::noteOn(1,60,(juce::uint8)100),0);
            if(test==engineSwitch&&block==32)p->setTrackEngine(0,1);
            if(test<=unusedEngine){int cc=test==unmapped?119:test==emptyInsert?72:test==unusedEngine?24:48;int value=test==duplicate?40:20+block;midi.addEvent(juce::MidiMessage::controllerEvent(1,cc,value),0);}
            p->processBlock(audio,midi);
        }
        p->recorder.stop();require(!p->recorder.hasError(),"attribution recording completes");auto data=juce::JSON::parse(folder.getChildFile("Recording.json"));copperwild::Stats s;require(copperwild::readStats(data["adventure"]["stats"],s),"attribution stats valid");
        if(test==duplicate||test==unmapped||test==emptyInsert||test==unusedEngine)require(s.midiSeconds==0,"duplicate, unmapped and unapplied CC messages give no XP");
        if(test==slowCC)require(s.midiSeconds>.5,"slow one-step CC ramps accumulate meaningful movement");
        if(test==disabledCurve||test==zeroDepth||test==clippedCurve||test==wrongEngineCurve||test==bypassedInsert)require(s.curveSeconds[0]==0,"disabled, clipped, inactive-engine or bypassed curve destinations give no XP");
        if(test==heldCurve||test==insertCurve)require(s.curveSeconds[0]>.5,"held native and active insert modulation earn curve XP");
        if(test==offline)require(s.seconds==0,"offline processing never earns recording XP");
        if(test==engineSwitch)require(s.engineSeconds[0]>.2&&s.engineSeconds[1]>.2,"engine changes split mastery within the same take");
        p->releaseResources();
    }
    service->setEnabled(false);require(service->waitForIdle(),"fully disabled setting ready");
    CompanionProcessor disabled;disabled.hostingEnabled=true;disabled.recorder.setAdventureService(service);disabled.prepareToPlay(48000,512);require(disabled.startRecording(root.getChildFile("disabled-takes")).wasOk(),"disabled RPG still permits recording");juce::AudioBuffer<float> audio(2,512);juce::MidiBuffer midi;disabled.processBlock(audio,midi);disabled.recorder.stop();auto data=juce::JSON::parse(disabled.recorder.folder().getChildFile("Recording.json"));require((bool)data["complete"]&&!data.hasProperty("adventure"),"disabled mode adds no progression metadata");
}
void expansionRules(const juce::File& root)
{
    using namespace copperwild;Stats quiet;quiet.seconds=120;Context c;
    require(near(reward(quiet).xp,4)&&encounter(combatProgress(c,quiet,0,{},{},{})).defeated==0,"short sparse recording gives slow partial progress");
    require(encounter(40).creature==1&&encounter(100).creature==2&&encounter(300).bosses==1,"encounter boundaries do not skip creatures or bosses");
    require(encounter(depthDistance(10000)).bosses==10000&&encounter(depthDistance(10000)).hp>encounter(0).hp&&skillRank(1.e6)>skillRank(1000),"depths and skill ranks continue without a final victory state");
    Stats first=quiet,second;second.seconds=180;second.bonusSeconds=90;second.curveSeconds={180,180};second.engineSeconds[2]=180;second.midiSeconds=180;second.slotSeconds[0]=180;
    Stats whole=second;whole.seconds+=first.seconds;auto a=reward(first);
    for(int role=0;role<3;++role)for(double startingXP:{0.,1995.,3000.})
    {
        c.profession=role;double merged=combatProgress(c,whole,startingXP,{},{},{});double split=combatProgress(c,first,startingXP,{},{},{})+combatProgress(c,second,startingXP+a.xp,a.skills,a.engines,a.slots);require(near(merged,split),"classes and capped strength give identical whole/split combat for changing activity");
    }
    c={};auto weak=combatProgress(c,whole,0,{},{},{});c.equipmentPower=15;require(combatProgress(c,whole,0,{},{},{})>weak,"better equipment advances encounters");require(combatProgress(c,whole,500,{},{},{})>combatProgress(c,whole,0,{},{},{}),"character progression increases combat strength");
    require(unlockedRegions(7199)==1&&unlockedRegions(7200)==2&&unlockedRegions(28800)==3&&unlockedRegions(0,3)==3,"slow region unlocks preserve previously visited places");
    juce::String report="# Copperwild balance fixtures\n\n| Session | Character XP | Encounters cleared |\n| --- | ---: | ---: |\n";
    for(int fixture=0;fixture<4;++fixture)
    {
        Stats s;s.seconds=fixture==0?120:fixture==3?1200:300;if(fixture==1){s.bonusSeconds=150;s.curveSeconds={300,300};s.engineSeconds[0]=300;}if(fixture==2){s.midiSeconds=300;s.bonusSeconds=75;}
        const char* names[]={"2 min sparse drone","5 min modulated performance","5 min CC-heavy take","20 min quiet jam"};auto r=reward(s);auto e=encounter(combatProgress({},s,0,{},{},{}));report+="| "+juce::String(names[fixture])+" | "+juce::String(r.xp,1)+" | "+juce::String(e.defeated)+" |\n";require(r.xp>=s.seconds/30.&&r.xp<=s.seconds/20.+1e-6,"balance preserves base XP and 50 percent activity ceiling");
    }
    require(root.getChildFile("Balance.md").replaceWithText(report),"balance fixture report written");
}
void migrationAndDiscovery(const juce::File& root)
{
    // Preview 0.19's direct schema-2 path must preserve unlocked travel and
    // encounter phase, even though the new region thresholds are much later.
    {
        auto folder=root.getChildFile("schema-two-profile");auto s=serviceAt(folder);auto p=s->snapshot();s.reset();auto* o=p.getDynamicObject();o->setProperty("schema",2);o->setProperty("seconds",1200.);o->setProperty("xp",200.);o->setProperty("class",2);o->setProperty("region",2);
        juce::Array<juce::var> counts,progress;for(int i=0;i<12;++i)counts.add(i<3?1:0);for(double v:{120.,60.,100.})progress.add(v);o->setProperty("counts",counts);o->setProperty("regionProgress",progress);for(auto key:{"name","grades","legacyRegions","lootRoll","lootCarry","characters"})o->removeProperty(key);
        require(folder.getChildFile("Profile.json").replaceWithText(juce::JSON::toString(p)),"direct schema-two fixture saved");s=serviceAt(folder);auto next=s->snapshot();require((int)next["schema"]==4&&(int)next["class"]==2&&(int)next["region"]==2&&(int)next["legacyRegions"]==3&&near((double)next["xp"],200),"schema-two upgrade retains calling, region access and XP");require(near((double)next["regionProgress"][0],300)&&near((double)next["regionProgress"][1],150)&&near((double)next["regionProgress"][2],250)&&near((double)next["lootCarry"],900)&&folder.getChildFile("Profile-v2.json").existsAsFile(),"schema-two upgrade preserves encounter phase, partial salvage and original backup");
    }
    using namespace copperwild;auto folder=root.getChildFile("legacy-profile");auto service=serviceAt(folder);auto old=service->snapshot();service.reset();auto* p=old.getDynamicObject();p->setProperty("schema",1);p->setProperty("xp",125.);p->setProperty("seconds",480.);p->setProperty("boss",100.);for(auto key:{"class","region","counts","regionProgress","discoveredParts"})p->removeProperty(key);
    old["owned"].getArray()->add(9);old["equipped"].getArray()->set(2,9);auto* journal=new juce::DynamicObject();journal->setProperty("id",juce::Uuid().toString());journal->setProperty("xp",80.);journal->setProperty("seconds",480.);juce::Array<juce::var> finds;finds.add(9);finds.add(9);journal->setProperty("loot",finds);old["journal"].getArray()->add(juce::var(journal));require(folder.getChildFile("Profile.json").replaceWithText(juce::JSON::toString(old)),"legacy profile fixture");
    service=serviceAt(folder);auto current=service->snapshot();require((int)current["schema"]==4&&current["id"]==old["id"]&&near((double)current["xp"],125)&&current["journal"].size()==1,"migration preserves character identity, XP and ledger");require((int)current["counts"][9]==2&&near((double)current["regionProgress"][0],300)&&folder.getChildFile("Profile-v1.json").existsAsFile(),"migration retains duplicate finds, boss history and original backup");
    service->selectRegion(2);require(service->waitForIdle(),"locked travel request settles");require((int)service->snapshot()["region"]==0,"locked region selection rejected");service->selectClass(2);service->selectRegion(1);require(service->waitForIdle(),"class and unlocked region persist");
    auto q=std::make_unique<CompanionProcessor>();q->recorder.setAdventureService(service);q->prepareToPlay(48000,512);q->parts->mode.store(ProjectParts::immediate);require(q->startRecording(root.getChildFile("discovery-takes")).wasOk(),"discovery recording starts");auto take=q->recorder.folder();
    service->selectClass(1);service->selectRegion(0);service->equip(2,2);require(service->waitForIdle(),"changes during recording settle for next take");
    juce::AudioBuffer<float> audio(2,512);juce::MidiBuffer midi;q->processBlock(audio,midi);q->requestPart(3);q->processBlock(audio,midi);q->requestPart(3);q->processBlock(audio,midi);q->recorder.stop();
    until([&]{return service->snapshot()["journal"].size()==2;},"discovery take awards without an open view");current=service->snapshot();auto entry=current["journal"][1];auto takeManifest=juce::JSON::parse(take.getChildFile("Recording.json"));require((int)entry["class"]==2&&(int)entry["region"]==1&&(int)takeManifest["adventure"]["context"]["equipmentPower"]==5,"class, region and gear are frozen at take start");require((int)entry["discoveries"]==9&&(int)current["discoveredParts"]==9,"actual visited parts discover rooms once, ignoring repeated requests");q.reset();
    // Generate all class/region views after naturally earning enough recorded time.
    Stats jam;jam.seconds=1200;auto id=juce::Uuid().toString();auto t=root.getChildFile("art-unlocks");manifest(t,id,jam);service->registerTake(id,t);service->completed();until([&]{return service->snapshot()["journal"].size()==3;},"twenty-minute fixture unlocks all art regions");
    AdventureView view(service);view.setSize(928,246);service->setReducedMotion(false);require(service->waitForIdle(),"animation preference enabled");
    for(int role=0;role<3;++role)for(int region=0;region<3;++region)
    {
        service->selectClass(role);service->selectRegion(region);require(service->waitForIdle(),"art selection persists");view.setPage(0);view.refresh(true,32);
        snapshot(view,root,"world-class-"+juce::String(role)+"-region-"+juce::String(region));
        auto world=view.createComponentSnapshot(view.getLocalBounds());juce::Image scenery(juce::Image::RGB,196,100,true);{juce::Graphics g(scenery);art::landscape(g,region,0,false);}
        for(int y=23;y<99;++y)for(int x=0;x<196;++x)for(int dy=0;dy<2;++dy)for(int dx=0;dx<2;++dx)
            require(world.getPixelAt(x*2+dx,y*2+dy)==scenery.getPixelAt(x,y),"world shows only the background, with no traveller, creature or companion overlays");
        view.setPage(1);snapshot(view,root,"character-class-"+juce::String(role)+"-region-"+juce::String(region));
    }
    juce::Image atlas(juce::Image::RGB,760,400,true);{juce::Graphics g(atlas);g.fillAll(juce::Colours::black);for(int role=0;role<3;++role)for(int frame=0;frame<4;++frame)art::character(g,20+frame*82,role*126+10,3,role,{3,7,10},frame,true);for(int kind=0;kind<9;++kind)art::creature(g,430+(kind%3)*100,10+(kind/3)*126,3,kind,2);}juce::FileOutputStream out(root.getChildFile("sprite-atlas.png"));require(juce::PNGImageFormat().writeImageToStream(atlas,out),"sprite atlas rendered");
    const auto& approved=copperwild::assets::traveller(0,false);require(approved.isValid()&&approved.getWidth()==art::travellerWidth&&approved.getHeight()==art::travellerHeight,"embedded approved artwork produces a small cached sprite");
    {const juce::Image::BitmapData pixels(approved,juce::Image::BitmapData::readOnly);int yellow=0,copper=0,opaqueBlack=0;double eyeX=0,eyeY=0;
    require(pixels.getPixelColour(0,0).getAlpha()==0,"outer black sheet matte is transparent for scene compositing");
    for(int y=0;y<pixels.height;++y)for(int x=0;x<pixels.width;++x){auto c=pixels.getPixelColour(x,y);if(c.getAlpha()==0)continue;if(c.getRed()>180&&c.getGreen()>130&&c.getBlue()<100){++yellow;eyeX+=x;eyeY+=y;}if(x<pixels.width/3&&c.getRed()>70&&c.getRed()>c.getGreen()*1.2&&c.getRed()>c.getBlue()*1.2)++copper;if(y<pixels.height/2&&c.getRed()<20&&c.getGreen()<20&&c.getBlue()<20)++opaqueBlack;}
    require(yellow>0&&yellow<12&&eyeX/yellow>pixels.width*.5&&eyeY/yellow<pixels.height*.4,"approved right-facing eye glint survives source sampling");require(copper>=6&&opaqueBlack>0,"copper pack stays visible and enclosed black hood opening remains opaque");}
    for(int scale:{1,16}){juce::Image sprite(juce::Image::RGB,art::travellerWidth*scale,art::travellerHeight*scale,true);{juce::Graphics g(sprite);art::character(g,0,0,scale,0,{0,1,2},0,false);}juce::FileOutputStream file(root.getChildFile(scale==1?"traveller-native.png":"traveller-enlarged.png"));require(juce::PNGImageFormat().writeImageToStream(sprite,file),"approved native traveller preview written");}
    juce::Image ferrite(juce::Image::RGB,196,100,true);{juce::Graphics g(ferrite);art::landscape(g,0,0,false);}const juce::Image::BitmapData fogPixels(ferrite,juce::Image::BitmapData::readOnly);int painted=0,distant=0,foreground=0;
    for(int y=23;y<99;++y)for(int x=0;x<196;++x){auto c=fogPixels.getPixelColour(x,y);int value=juce::jmax((int)c.getRed(),(int)c.getGreen(),(int)c.getBlue());if(value>=20){++painted;if(y>=73)++foreground;}if(value>=20&&value<65)++distant;}
    require(painted>196*76/6&&painted<196*76*3/4&&foreground>300&&distant>0,"first level adds visible footing and ruin fragments while retaining dark distance");
    // The second region's waveform monuments must remain still even while
    // character animation runs: they are architecture, not live visualisers.
    juce::Image ancient(juce::Image::RGB,196,100,true),later(juce::Image::RGB,196,100,true);
    {juce::Graphics a(ancient),b(later);art::landscape(a,1,0,true);art::landscape(b,1,19,true);}
    const juce::Image::BitmapData oldPixels(ancient,juce::Image::BitmapData::readOnly),newPixels(later,juce::Image::BitmapData::readOnly);
    for(int y=0;y<100;++y)for(int x=0;x<196;++x)require(oldPixels.getPixelColour(x,y)==newPixels.getPixelColour(x,y),"fossilised waveform structures do not animate or follow live modulation");
    service->setReducedMotion(true);require(service->waitForIdle(),"reduced motion setting ready");view.setPage(0);view.refresh(true,32);auto still=view.createComponentSnapshot(view.getLocalBounds());view.refresh(true,33);auto still2=view.createComponentSnapshot(view.getLocalBounds());for(int y=23*2;y<98*2;++y)for(int x=0;x<180*2;++x)require(still.getPixelAt(x,y)==still2.getPixelAt(x,y),"world scenery remains static across refreshes and legacy motion preferences");
}
void pluginLifecycle(const juce::File& root)
{
    auto a=std::make_unique<CompanionProcessor>(),b=std::make_unique<CompanionProcessor>();juce::AudioBuffer<float> audio(2,512);juce::MidiBuffer midi;
    for(auto* p:{a.get(),b.get()}){p->prepareToPlay(48000,512);p->processBlock(audio,midi);require(!p->recorder.adventureService(),"ordinary plugin playback creates no RPG service");}
    auto shared=a->ensureAdventures();require(shared&&shared->waitUntilReady()&&b->ensureAdventures()==shared,"plugin instances share one worker and profile");auto count=shared->snapshot()["journal"].size();
    juce::MemoryBlock state;b->getStateInformation(state);for(auto* p:{a.get(),b.get()})require(p->startRecording(root.getChildFile("plugin-takes")).wasOk(),"explicit plugin recorder starts");for(auto* p:{a.get(),b.get()}){midi.clear();midi.addEvent(juce::MidiMessage::noteOn(1,60,(juce::uint8)100),0);p->processBlock(audio,midi);}
    a.reset();midi.clear();b->processBlock(audio,midi);b->setStateInformation(state.getData(),(int)state.getSize());b.reset();until([&]{return shared->snapshot()["journal"].size()==count+2;},"editor-free plugin destruction and host state restore finalize each active take exactly once");
    CompanionProcessor offline;offline.setNonRealtime(true);offline.prepareToPlay(48000,512);require(offline.startRecording(root.getChildFile("plugin-offline")).wasOk(),"offline recording fixture starts");offline.processBlock(audio,midi);offline.recorder.stop();require(!offline.recorder.adventureService(),"offline render does not initialize game service");
    CompanionProcessor visual;visual.prepareToPlay(48000,512);visual.selectTrack(7);visual.setPage(2);auto editor=std::make_unique<PixelEditor>(visual);editor->showPerformance();snapshot(*editor,root,"plugin-recorder-closed");editor->openAdventure();require(editor->adventureIsOpen(),"plugin editor exposes optional RPG view");snapshot(*editor,root,"plugin-world");editor.reset();visual.releaseResources();require(shared->waitForIdle()&&shared->snapshot()["journal"].size()==count+2,"editor recreation, offline rendering and project loading generate no extra awards");
}
void charactersAndGrades(const juce::File& root)
{
    using namespace copperwild;auto directory=root.getChildFile("character-store");auto service=serviceAt(directory);auto originalId=service->snapshot()["id"].toString();
    Stats s;s.seconds=480;auto id=juce::Uuid().toString();auto take=root.getChildFile("private-audio-location");manifest(take,id,s);service->registerTake(id,take);service->completed();until([&]{return service->snapshot()["journal"].size()==1;},"completed progress ready to save");
    service->saveCharacter("Ash courier");require(service->waitForIdle(),"named save completes");auto saved=directory.getChildFile("Characters").getChildFile(originalId+".json");require(saved.existsAsFile()&&service->snapshot()["name"].toString()=="ASH COURIER"&&service->snapshot()["characters"].size()==1,"named character appears in local library");
    auto exported=root.getChildFile("ash.copperwild.json");service->exportCharacter(exported);require(service->waitForIdle(),"export completes");auto portable=juce::JSON::parse(exported);require(portable["format"].toString()=="copperwild-character"&&portable["profile"]["id"].toString()==originalId&&near((double)portable["profile"]["xp"],80),"portable export keeps identity and earned progress");require(!portable["profile"]["journal"][0].hasProperty("folder")&&!portable["profile"].hasProperty("characters"),"portable export omits local recording and save-library paths");
    service->newCharacter("Siltling");require(service->waitForIdle(),"new scavenger created");require(service->snapshot()["id"].toString()!=originalId&&near((double)service->snapshot()["xp"],0)&&service->snapshot()["characters"].size()==2,"new scavenger keeps outgoing character saved");
    service->restoreCharacter(saved);require(service->waitForIdle(),"saved scavenger restored");require(service->snapshot()["id"].toString()==originalId&&near((double)service->snapshot()["xp"],80),"local restore keeps journal and progress");
    auto q=std::make_unique<CompanionProcessor>();q->recorder.setAdventureService(service);q->prepareToPlay(48000,512);require(q->startRecording(root.getChildFile("character-takes")).wasOk()&&q->recorder.tracksAdventure(),"character recording starts atomically");
    auto other=serviceAt(directory);other->newCharacter("Blocked");require(other->waitForIdle(),"cross-instance switch request checked");require(other->snapshot()["id"].toString()==originalId&&other->status().contains("FINISH RECORDINGS"),"another instance cannot switch characters during an active take");
    require(other->waitForIdle()&&other->status().contains("FINISH RECORDINGS"),"idle refresh retains the reason a character switch was rejected");
    service->saveCharacter("Ash courier");service->exportCharacter(root.getChildFile("during-take.json"));require(service->waitForIdle(),"saving and exporting completed progress remains allowed while recording");
    juce::AudioBuffer<float> audio(2,512);juce::MidiBuffer midi;q->processBlock(audio,midi);q->recorder.stop();until([&]{service->completed();return service->snapshot()["journal"].size()==2;},"recording awards stay with the original character");q.reset();
    service->newCharacter("Second traveller");require(service->waitForIdle(),"switch after finalization succeeds");service->importCharacter(exported);require(service->waitForIdle(),"portable import activates character");require(service->snapshot()["id"].toString()==originalId&&near((double)service->snapshot()["xp"],80)&&!service->snapshot()["journal"][0].hasProperty("folder"),"import restores portable identity without arbitrary folder links");require(directory.getChildFile("Recoveries").findChildFiles(juce::File::findFiles,false,"*.json").size()>=3,"activation/import keeps recoverable copies of outgoing progress");
    auto bad=root.getChildFile("bad-character.json");portable.getDynamicObject()->setProperty("version",999);require(bad.replaceWithText(juce::JSON::toString(portable)),"future import fixture");service->importCharacter(bad);require(service->waitForIdle(),"future import rejected");require(service->snapshot()["id"].toString()==originalId&&near((double)service->snapshot()["xp"],80)&&service->status().contains("INVALID"),"invalid import leaves active progress untouched");
    service->exportCharacter(directory.getChildFile("Profile.json"));require(service->waitForIdle(),"protected export target checked");require((int)juce::JSON::parse(directory.getChildFile("Profile.json"))["schema"]==4,"export cannot overwrite the active profile with an envelope");
    // Repeated short completed takes cross opening milestones cumulatively.
    {
        auto early=serviceAt(root.getChildFile("early-finds"));int n=0;
        for(double duration:{60.,60.,180.}){Stats shortTake;shortTake.seconds=duration;auto uuid=juce::Uuid().toString();auto folder=root.getChildFile("short-find-"+juce::String(n));manifest(folder,uuid,shortTake,true,early->takeContext());early->registerTake(uuid,folder);early->completed();++n;until([&]{return early->snapshot()["journal"].size()==n;},"short-take award settles");auto state=early->snapshot();require((juce::int64)state["lootRoll"]==n-1,"two one-minute takes earn first find, another three earn second");}
        auto state=early->snapshot();require(near((double)state["xp"],10)&&level((double)state["xp"])==2,"five quiet recorded minutes reach level two");
        early.reset();early=serviceAt(root.getChildFile("early-finds"));require((juce::int64)early->snapshot()["lootRoll"]==2&&near((double)early->snapshot()["lootCarry"],0),"opening rewards and carry survive restart");
    }
    other.reset();service->newCharacter("Long wanderer");require(service->waitForIdle(),"fresh long-running scavenger");Stats longTake;longTake.seconds=9000;id=juce::Uuid().toString();take=root.getChildFile("graded-salvage");manifest(take,id,longTake,true,service->takeContext());service->registerTake(id,take);service->completed();until([&]{return service->snapshot()["journal"].size()==1;},"graded salvage awarded");auto profile=service->snapshot();int maximum=0,total=0;for(int i=0;i<itemCount;++i){maximum=std::max(maximum,(int)profile["grades"][i]);total+=(int)profile["counts"][i];}require((juce::int64)profile["lootRoll"]==8&&total==11&&maximum==2&&near((double)profile["lootCarry"],600),"opening finds settle into thirty-minute salvage and higher attunements");
    service->saveCharacter("Long wanderer");require(service->waitForIdle(),"graded character saves");service->exportCharacter(root.getChildFile("graded.copperwild.json"));require(service->waitForIdle(),"graded export completes");require(juce::JSON::parse(root.getChildFile("graded.copperwild.json"))["profile"]["grades"].size()==itemCount,"expanded inventory and grades survive export");
}
}
void nativeNavigationAndNarrative(const juce::File& root)
{
    using namespace copperwild;
    {auto folder=root.getChildFile("schema-three-profile");auto oldService=serviceAt(folder);auto old=oldService->snapshot();oldService.reset();old.getDynamicObject()->setProperty("schema",3);old.getDynamicObject()->removeProperty("narrative");old.getDynamicObject()->removeProperty("characters");require(folder.getChildFile("Profile.json").replaceWithText(juce::JSON::toString(old)),"schema-three fixture saved");auto migrated=serviceAt(folder);auto current=migrated->snapshot();require((int)current["schema"]==4&&current["id"]==old["id"]&&current["narrative"]["introSeen"].isBool()&&folder.getChildFile("Profile-v3.json").existsAsFile(),"preview-25 character upgrades with identity and original backup");}
    auto service=serviceAt(root.getChildFile("native-story"));auto id=service->snapshot()["id"].toString();
    service->acknowledgeIntro(id);require(service->waitForIdle()&&(bool)service->snapshot()["narrative"]["introSeen"],"first-entry acknowledgement persists per character");
    Stats stats;stats.seconds=120;auto uuid=juce::Uuid().toString();auto take=root.getChildFile("first-story-take");manifest(take,uuid,stats,true,service->takeContext());service->registerTake(uuid,take);service->completed();until([&]{return service->snapshot()["journal"].size()==1;},"two recorded minutes offer a first finding");
    auto p=std::make_unique<CompanionProcessor>();p->recorder.setAdventureService(service);p->prepareToPlay(48000,512);
    require(p->startRecording(root.getChildFile("story-guard-takes")).wasOk(),"story guard recording starts");service->resolveFirstTrace(id,0);require(service->waitForIdle()&&!service->snapshot()["narrative"]["choices"]["first_trace"].isObject(),"story choices cannot mutate during an active take");
    juce::AudioBuffer<float> audio(2,512);juce::MidiBuffer midi;p->processBlock(audio,midi);p->recorder.stop();require(service->waitForIdle(),"guard recording finalizes");
    auto before=service->snapshot();service->resolveFirstTrace(id,1);require(service->waitForIdle(),"story choice commits");auto after=service->snapshot();
    require((int)after["narrative"]["choices"]["first_trace"]["choice"]==1&&after["journal"][0]["story"].isObject(),"moss-cape result is attached to the source expedition");
    require(near((double)before["xp"],(double)after["xp"])&&juce::JSON::toString(before["counts"])==juce::JSON::toString(after["counts"]),"story choice grants no extra XP or salvage");
    auto first=juce::JSON::toString(after["narrative"]["choices"]["first_trace"]);service->resolveFirstTrace(id,2);require(service->waitForIdle()&&juce::JSON::toString(service->snapshot()["narrative"]["choices"]["first_trace"])==first,"a second click cannot resolve a finding twice");
    auto portable=root.getChildFile("story.copperwild.json");service->exportCharacter(portable);require(service->waitForIdle(),"story character exports");auto exported=juce::JSON::parse(portable);require((int)exported["profile"]["schema"]==4&&exported["profile"]["narrative"]["choices"]["first_trace"].isObject(),"portable save includes narrative resolution");
    AdventureView view(service);view.setSize(928,246);view.refresh(false,120);view.setPage(1);
    for(int i=0;i<3;++i){view.showDiscipline(i);snapshot(view,root,"discipline-"+juce::String(i));view.showDiscipline(i,true);snapshot(view,root,"engine-skill-"+juce::String(i));view.showEquipment(i);snapshot(view,root,"equipment-"+juce::String(i));}
    view.showDiscipline(3,true);snapshot(view,root,"engine-skill-3");
    int found=(int)service->snapshot()["owned"][3],slot=items[(size_t)found].slot;view.setPage(1);ItemButton* gear=nullptr;
    for(auto* child:view.getChildren())if(child->getComponentID()=="equipment-cycle-"+juce::String(slot))gear=dynamic_cast<ItemButton*>(child);
    require(gear&&gear->isVisible(),"equipped item is a directly interactive character-sheet control");require(gear->getComponentAt(gear->info.getBounds().getCentre())==&gear->info,"right-hand information target owns its click area");gear->onClick();
    require(service->waitForIdle()&&(int)service->snapshot()["equipped"][slot]==found&&view.currentPage()==1,"click cycles directly to the next owned item without a menu");view.refresh(false,120);snapshot(view,root,"equipment-cycled");
    auto equipped=juce::JSON::toString(service->snapshot()["equipped"]);gear->info.onClick();
    require(juce::JSON::toString(service->snapshot()["equipped"])==equipped,"item info reads the equipped item without cycling it");
    for(auto* child:view.getChildren())if(auto* button=dynamic_cast<juce::Button*>(child);button&&button->isVisible())require(button->getButtonText()!="EQUIP","description contains no secondary equip menu");snapshot(view,root,"equipment-info");
    for(auto size:{juce::Point<int>(696,185),juce::Point<int>(928,246)})for(int selectedSlot=0;selectedSlot<3;++selectedSlot)
    {
        view.setSize(size.x,size.y);view.setPage(1);ItemButton* selected=nullptr;for(auto* child:view.getChildren())if(child->getComponentID()=="equipment-cycle-"+juce::String(selectedSlot))selected=dynamic_cast<ItemButton*>(child);require(selected&&selected->info.getButtonText()=="i","all three slots expose lowercase information controls");
        int expected=(int)service->snapshot()["equipped"][selectedSlot];auto beforeInfo=juce::JSON::toString(service->snapshot());equipmentInfoClick(view,*selected,false);
        require(view.describedEquipment()==expected&&juce::JSON::toString(service->snapshot())==beforeInfo,"mouse release opens the selected tool, wrap or relic without cycling it");snapshot(view,root,"clicked-equipment-"+juce::String(selectedSlot)+"-"+juce::String(size.x));
    }
    view.setSize(928,246);view.setPage(1);gear->onClick();require(service->waitForIdle(),"rapidly selected equipment commits between UI ticks");int latestItem=(int)service->snapshot()["equipped"][slot];gear->info.onClick();require(view.describedEquipment()==latestItem,"information reads the newly selected item even before the next refresh");view.setPage(1);gear->onStep(-1);require(service->waitForIdle(),"restore cycled gear after description check");view.refresh(false,0);
    view.setPage(1);gear->onClick();gear->onClick();require(service->waitForIdle()&&juce::JSON::toString(service->snapshot()["equipped"])==equipped,"rapid cycles wrap using worker state rather than stale UI snapshots");
    gear->onStep(-1);require(service->waitForIdle()&&(int)service->snapshot()["equipped"][slot]==slot,"reverse cycling selects the previous owned item");
    view.refresh(true,20);auto frozen=juce::JSON::toString(service->snapshot()["equipped"]);gear->onClick();require(service->waitForIdle()&&juce::JSON::toString(service->snapshot()["equipped"])==frozen,"recording prevents direct gear cycling");require(gear->info.isEnabled(),"recording leaves item information available");equipmentInfoClick(view,*gear,true);require(view.describedEquipment()==(int)service->snapshot()["equipped"][slot],"recording-time info click opens the currently packed item");snapshot(view,root,"equipment-info-recording");view.refresh(false,120);
    view.setPage(2);view.showFinding();snapshot(view,root,"finding-result");
    auto pendingService=serviceAt(root.getChildFile("unresolved-story"));auto uid=juce::Uuid().toString();auto pendingTake=root.getChildFile("unresolved-take");manifest(pendingTake,uid,stats,true,pendingService->takeContext());pendingService->registerTake(uid,pendingTake);pendingService->completed();until([&]{return pendingService->snapshot()["journal"].size()==1;},"unresolved story fixture ready");
    AdventureView pendingView(pendingService);pendingView.setSize(928,246);pendingView.refresh(false,120);pendingView.entered();snapshot(pendingView,root,"first-entry-card");pendingView.setPage(2);pendingView.showFinding();snapshot(pendingView,root,"finding-reader");
    for(auto* child:pendingView.getChildren())if(auto* button=dynamic_cast<juce::Button*>(child);button&&button->isVisible()&&button->getButtonText()=="CHOOSE AN APPROACH >")button->onClick();snapshot(pendingView,root,"finding-choices");
    SlimButton slim("CURVE 1 / EDITOR >");slim.setSize(230,SlimButton::hitHeight);auto image=slim.createComponentSnapshot(slim.getLocalBounds());int top=100,bottom=-1;for(int y=0;y<image.getHeight();++y)for(int x=0;x<image.getWidth();++x)if(image.getPixelAt(x,y).getBrightness()>.1f){top=juce::jmin(top,y);bottom=juce::jmax(bottom,y);}
    require(bottom-top+1==SlimButton::inkHeight&&SlimButton::inkHeight<=18*2/3,"musical shortcut ink remains slimmer than RPG tabs with space around the letters");
    for(int y:{2,10})for(int x=3;x<image.getWidth()-3;++x)require(image.getPixelAt(x,y).getBrightness()<.01f,"slim shortcut leaves clear pixels above and below its letters");
    PixelButton padded("A LONG LABEL THAT NEEDS TO FIT");padded.setSize(64,18);padded.setToggleState(true,juce::dontSendNotification);auto buttonImage=padded.createComponentSnapshot(padded.getLocalBounds());
    for(int x:{2,3,60,61})for(int y=3;y<15;++y)require(buttonImage.getPixelAt(x,y).getBrightness()<.01f,"bounded button text keeps clear horizontal padding inside the outline");
    p->selectTrack(0);p->setPage(1);PixelEditor editor(*p);editor.showPerformance();
    auto runeVisible=[&]{for(auto* child:editor.getChildren())if(dynamic_cast<DoorButton*>(child))return child->isVisible();return false;};
    editor.toggleAdventure();require(!editor.adventureIsOpen()&&!runeVisible()&&p->track()==0&&p->page.load()==1,"engine has no RPG entrance or navigation side effect");
    editor.showHome();snapshot(editor,root,"home-hidden-rpg");editor.toggleAdventure();require(!editor.adventureIsOpen()&&!runeVisible(),"RPG remains hidden on home");
    editor.showHardwarePage(3);snapshot(editor,root,"send-hidden-rpg");editor.toggleAdventure();require(!editor.adventureIsOpen()&&!runeVisible()&&p->track()==6&&p->page.load()==3,"SEND has no RPG entrance");
    editor.returnToRecorder();require(runeVisible()&&!editor.adventureIsOpen(),"REC alone shows the hidden rune without opening RPG");
    for(auto* child:editor.getChildren())if(dynamic_cast<DoorButton*>(child))
    {
        auto top=editor.coreToView({448.f,98.f}),bottom=editor.coreToView({472.f,122.f});
        require(child->getBounds()==juce::Rectangle<float>(top,bottom).toNearestInt(),"rune sits beside recording status on the right, below inputs and above the meters");
    }
    editor.toggleAdventure();require(editor.adventureIsOpen(),"REC rune opens RPG");editor.toggleAdventure();require(!editor.adventureIsOpen(),"REC rune closes RPG");
    for(int c=0;c<2;++c){editor.returnToRecorder();editor.openCurveEditor(c);require(p->track()==4+c&&p->page.load()==0,"curve shortcut opens the actual curve design page");snapshot(editor,root,"curve-shortcut-"+juce::String(c));}
    editor.returnToRecorder();snapshot(editor,root,"real-recorder-shortcuts");
    for(auto size:{juce::Point<int>(756,450),juce::Point<int>(PixelEditor::defaultWidth,PixelEditor::defaultHeight)})for(bool running:{false,true})
    {
        editor.setSize(size.x,size.y);p->playing.store(running);p->beats.store(4935.);editor.refreshIndicators();
        for(bool home:{false,true})
        {
            if(home)editor.showHome();else editor.openSoundSlot(0);
            auto image=editor.createComponentSnapshot(editor.getLocalBounds());
            auto dark=[&](int x,int y){auto point=editor.coreToView({x+.5f,y+.5f});return image.getPixelAt((int)point.x,(int)point.y).getBrightness()<.01f;};
            for(int y=16;y<29;++y)for(int x=home?450:426;x<(home?460:433);++x)require(dark(x,y),"transport icon, counter and pulse have separate clear space at minimum and default sizes");
            snapshot(editor,root,juce::String(home?"header-home-":"header-synth-")+juce::String(size.x)+(running?"-playing":"-stopped"));
        }
    }
    p->playing.store(false);p->beats.store(0.);editor.setSize(1008,600);editor.returnToRecorder();
    for(int i=0;i<4;++i){editor.openSoundSlot(i);require(p->track()==i&&p->page.load()==(i==0?1:0),"sound shortcut recalls the last page of each instrument");snapshot(editor,root,"slot-shortcut-"+juce::String(i));editor.returnToRecorder();}
    {juce::FileOutputStream file(root.getChildFile("app-icon.png"));require(juce::PNGImageFormat().writeImageToStream(assets::icon().rescaled(288,288,juce::Graphics::lowResamplingQuality),file),"landmark app icon preview written");}
    p->releaseResources();
}
void preparedExpeditions(const juce::File& root)
{
    using namespace copperwild;
    auto folder=root.getChildFile("prepared-expeditions");auto service=serviceAt(folder);
    {auto queued=serviceAt(root.getChildFile("queued-camp"));queued->selectClass(2);auto id=juce::Uuid().toString();auto take=root.getChildFile("queued-departure");auto context=queued->prepareTake(id,take);
    require(context.isObject()&&(int)context["class"]==2,"Record immediately after selecting a class freezes the committed camp choice");Stats empty;manifest(take,id,empty,true,context);queued->completed();require(queued->waitForIdle(),"queued camp fixture finalizes");}
    auto submit=[&](const juce::String& name,const juce::var& context,double seconds){
        Stats stats;stats.seconds=seconds;auto id=juce::Uuid().toString();auto take=root.getChildFile(name);int count=service->snapshot()["journal"].size();
        manifest(take,id,stats,true,context);service->registerTake(id,take);service->completed();until([&]{return service->snapshot()["journal"].size()==count+1;},"prepared expedition commits once");return take;
    };
    submit("prepared-introduction",service->takeContext(),120);service->resolveFirstTrace(service->snapshot()["id"].toString(),0);require(service->waitForIdle(),"opening trace resolves before calling routes");
    AdventureView view(service);view.setSize(928,246);view.refresh(false,0);view.setPage(1);view.showCallings();snapshot(view,root,"choose-calling");
    bool selected=false;for(auto* child:view.getChildren())if(auto* button=dynamic_cast<juce::Button*>(child);button&&button->isVisible()&&button->getButtonText()=="LISTENER"){button->onClick();selected=true;break;}
    require(selected&&service->waitForIdle()&&(int)service->snapshot()["class"]==2,"calling selector selects Listener without cycling past another class");
    for(int route=0;route<3;++route)
    {
        service->selectClass(route);require(service->waitForIdle(),"calling chosen at camp");
        int required=route==0?12:route==1?21:10,slot=items[(size_t)required].slot;
        // Possessing the item must never count as packing it.
        service->equip(slot,slot);require(service->waitForIdle(),"starter item selected for blocked path");
        auto context=service->takeContext();Context decoded;require(readContext(context,decoded)&&decoded.profession==route&&decoded.kit[(size_t)slot]==slot,"one item per slot is frozen with calling");
        int before=service->snapshot()["journal"].size();submit("prepared-half-"+juce::String(route),context,60);
        require(!service->snapshot()["journal"][before]["finding"].isObject(),"first half of the two-minute budget does not create an encounter early");
        auto blocked=submit("prepared-blocked-"+juce::String(route),context,60);auto profile=service->snapshot();auto finding=profile["journal"][profile["journal"].size()-1]["finding"];
        require(finding.isObject()&&!(bool)finding["resolved"]&&(int)finding["route"]==route&&(int)finding["requiredItem"]==required,"calling selects its own blocked encounter and useful item");
        require(profile["owned"].getArray()->contains(juce::var(required))&&(int)profile["equipped"][slot]==slot,"opening lead supplies an owned item without silently equipping it");
        view.refresh(false,0);view.setPage(2);view.showFinding();snapshot(view,root,"route-blocked-"+juce::String(route));
        service->equip(slot,required);require(service->waitForIdle(),"hinted item packed for next expedition");
        auto wrong=submit("prepared-still-wrong-"+juce::String(route),context,120);profile=service->snapshot();
        require(!(bool)profile["journal"][profile["journal"].size()-1]["finding"]["resolved"],"changing camp inventory after departure cannot fix the old loadout");
        auto packed=service->takeContext();double xp=(double)profile["xp"];int count=profile["journal"].size();
        service->equip(slot,slot);service->selectClass((route+1)%3);require(service->waitForIdle(),"camp changes while saved departure remains immutable");
        auto success=submit("prepared-success-"+juce::String(route),packed,120);profile=service->snapshot();auto entry=profile["journal"][profile["journal"].size()-1];
        require((bool)entry["finding"]["resolved"]&&(int)entry["class"]==route&&(int)entry["kit"][slot]==required,"return uses the class and exact carried item from departure");
        require(near((double)profile["xp"]-xp,4),"route success does not add XP beyond recorded time");
        auto stable=juce::JSON::toString(profile);auto uuid=juce::JSON::parse(success.getChildFile("Recording.json"))["takeId"].toString();service->registerTake(uuid,success);service->completed();require(service->waitForIdle()&&service->snapshot()["journal"].size()==count+1&&juce::JSON::toString(service->snapshot())==stable,"replaying completion cannot repeat a route, hint item or XP");
        view.refresh(false,0);view.setPage(2);view.showFinding();snapshot(view,root,"route-resolved-"+juce::String(route));
        auto invalid=packed.clone();invalid["kit"].getArray()->set(0,1);require(!readContext(invalid,decoded),"a wrap cannot occupy the packed tool slot");
    }
    auto exported=root.getChildFile("prepared-character.json");service->exportCharacter(exported);require(service->waitForIdle(),"prepared character exports");auto saved=juce::JSON::parse(exported)["profile"];
    for(auto key:{"broken_crossing","charged_contact","answering_hollow"})require(saved["narrative"]["choices"][key].isObject(),"all three nonexclusive calling routes remain in the character export");
}

void hostedPractice(const juce::File& root,const juce::File& instrument)
{
    using namespace copperwild;auto service=serviceAt(root.getChildFile("host-practice"));double earned=0;
    for(bool audible:{false,true})
    {
        require(service->waitForIdle(),"previous host practice settles");auto p=std::make_unique<CompanionProcessor>();p->hostingEnabled=true;p->recorder.setAdventureService(service);
        auto plugins=p->rackForTrack(0).discover(instrument);require(!plugins.empty()&&p->loadPlugin(0,plugins[0],0).isEmpty(),"real hosted instrument loads for practice");p->prepareToPlay(48000,512);
        require(p->startRecording(root.getChildFile(audible?"host-audible":"host-silent")).wasOk(),"host practice recording starts");juce::AudioBuffer<float> audio(2,512);juce::MidiBuffer midi;
        for(int block=0;block<64;++block){midi.clear();if(audible&&block==0)midi.addEvent(juce::MidiMessage::noteOn(1,60,(juce::uint8)100),0);p->processBlock(audio,midi);}
        auto take=p->recorder.folder();p->recorder.stop();Stats stats;require(readStats(juce::JSON::parse(take.getChildFile("Recording.json"))["adventure"]["stats"],stats),"host practice stats are valid");
        if(audible){require(stats.engineSeconds[3]>.5&&stats.engineSeconds[0]==0,"audible external instrument trains Host without native-engine XP");earned=reward(stats).engines[3];}
        else require(stats.engineSeconds[3]==0,"selecting a silent external instrument does not train Host");p->releaseResources();
    }
    require(service->waitForIdle()&&near((double)service->snapshot()["engines"][3],earned),"Host uses the existing persistent fourth engine counter");
    auto before=service->snapshot();AdventureView view(service);view.setSize(928,246);view.refresh(false,0);view.setPage(1);snapshot(view,root,"character-host");
    bool opened=false;for(auto* child:view.getChildren())if(auto* button=dynamic_cast<juce::Button*>(child);button&&button->isVisible()&&button->getComponentID()=="practice-3"){button->onClick();opened=true;break;}
    require(opened,"Host has a clickable skill alongside the other engine practices");snapshot(view,root,"host-presence");view.showCallings();snapshot(view,root,"host-keeps-three-callings");
    require(service->snapshot()["class"]==before["class"]&&juce::JSON::toString(service->snapshot()["narrative"])==juce::JSON::toString(before["narrative"]),"reading Host creates no fourth calling or storyline changes");
    auto file=root.getChildFile("host-character.json");service->exportCharacter(file);require(service->waitForIdle()&&near((double)juce::JSON::parse(file)["profile"]["engines"][3],earned),"existing Host XP remains portable");
}

void connectedChapter(const juce::File& root)
{
    using namespace copperwild;auto service=serviceAt(root.getChildFile("connected-chapter"));
    AdventureView view(service);view.setSize(928,246);view.refresh(false,0);
    auto browse=[&](const char* id){for(auto* child:view.getChildren())if(auto* button=dynamic_cast<juce::Button*>(child);button&&button->isVisible()&&button->getComponentID()==id){require(button->isEnabled(),"known-place arrow is enabled");button->onClick();return;}require(false,"known-place arrow exists");};
    require(view.displayedLandscape()==0&&locations::available(service->snapshot(),0).size()==1,"new scavengers see only Ferrite scenery");
    auto take=[&](const juce::String& name,double seconds,juce::var context=juce::var()){
        require(service->waitForIdle(),"previous chapter transaction settles");if(!context.isObject())context=service->takeContext();Stats stats;stats.seconds=seconds;int count=service->snapshot()["journal"].size();auto folder=root.getChildFile(name);auto id=juce::Uuid().toString();manifest(folder,id,stats,true,context);service->registerTake(id,folder);service->completed();until([&]{return service->snapshot()["journal"].size()==count+1;},"connected chapter take settles");return folder;
    };
    auto latest=[&]{auto p=service->snapshot();return p["journal"][p["journal"].size()-1];};
    auto has=[&](const char* key){return service->snapshot()["narrative"]["choices"][key].isObject();};
    take("chapter-first-trace",120);service->resolveFirstTrace(service->snapshot()["id"].toString(),0);require(service->waitForIdle(),"opening trace understood");
    take("chapter-needle-lead",120);service->equip(0,12);require(service->waitForIdle(),"loom needle prepared");take("chapter-crossing",120);require(has("broken_crossing"),"weaving branch introduction resolves");
    take("chapter-winding",540);require(has("first_winding")&&latest()["finding"]["site"].toString()=="first_winding","first winding follows an introductory insight after fifteen recorded minutes");
    view.refresh(false,0);require(view.displayedLandscape()==3,"saved winding discovery reveals its approved scenery");snapshot(view,root,"place-first-winding");
    auto windingSource=latest()["id"].toString();auto windingText=latest()["finding"]["text"].toString();
    take("chapter-cabinet",300);require(has("dry_cabinet")&&service->snapshot()["owned"].getArray()->contains(juce::var(21)),"uncharged cabinet makes insulation reachable without random loot");
    take("chapter-gardens",300);require(has("underbus_gardens")&&latest()["finding"]["approach"].toString()=="MOSS CAPE","carried moss cape reveals a living garden route");
    view.setPage(1);view.refresh(true,8);require(view.displayedLandscape()==3,"new discovery does not replace scenery during a recording");view.refresh(false,0);require(view.displayedLandscape()==3,"discovery waits while the character sheet is open");view.setPage(0);require(view.displayedLandscape()==4,"returning to World reveals the gardens");snapshot(view,root,"place-underbus-gardens");
    auto browsingBefore=juce::JSON::toString(service->snapshot());browse("place-next");require(view.displayedLandscape()==0,"known-place next arrow wraps to the region landscape");browse("place-previous");require(view.displayedLandscape()==4,"known-place previous arrow wraps back");
    require(juce::JSON::toString(service->snapshot())==browsingBefore,"browsing scenery changes no destination, kit, rewards, narrative or profile metadata");
    take("chapter-open-turn-hint",300);require(!has("open_turn")&&latest()["finding"]["site"].toString()=="open_turn"&&!(bool)latest()["finding"]["resolved"],"one insight alone leaves a helpful keeper requirement");
    take("chapter-charged-hint",300);require(!has("charged_ruins")&&(int)latest()["finding"]["requiredItem"]==21,"owning insulation is insufficient for a charged interior");
    auto oldKit=service->takeContext();service->equip(1,21);require(service->waitForIdle(),"insulation packed for a later departure");take("chapter-stale-kit",300,oldKit);require(!has("charged_ruins"),"camp changes cannot make a departed charged visit safe");
    take("chapter-charged",300);require(has("charged_ruins"),"return carrying insulation opens the charged route");
    take("chapter-open-turn",300);require(has("open_turn")&&latest()["finding"]["text"].toString().contains("You leave it open"),"two independent branch insights reveal the keeper without closing its gap");
    take("chapter-earlier-marks",300);require(has("quiet_return"),"a further recorded visit preserves the patient return route");
    take("chapter-orchard",300);require(has("memory_orchard")&&latest()["finding"]["approach"].toString()=="OLD FOOTPATH","patient orchard path remains available without skill grinding or a rare relic");
    view.refresh(false,0);require(view.displayedLandscape()==5,"orchard discovery selects its new landscape");snapshot(view,root,"place-memory-orchard");
    take("chapter-unlit",3600);require(has("unlit_return"),"two recorded hours and an actual return unlock the patient unlit path");
    bool annotated=false;auto returnProfile=service->snapshot();for(auto entry:*returnProfile["journal"].getArray())if(entry["id"].toString()==windingSource){require(entry["finding"]["text"].toString()==windingText,"return annotation preserves the original first-winding prose");annotated=entry["annotation"].toString().contains("listening past you");}require(annotated,"unlit return adds its connected first-winding annotation");
    service->selectRegion(1);require(service->waitForIdle(),"unlocked oscillator region selected");take("chapter-rain-shelter",300);require(!has("ceramic_rain")&&latest()["finding"]["site"].toString()=="ceramic_rain","ceramic rain requires its real region and waxed wrap, not insulation");
    view.refresh(false,0);require(view.displayedLandscape()==1&&locations::available(service->snapshot(),1).size()==1,"blocked shelter hint does not reveal an unexplored rain route");
    bool alreadyOwned=service->snapshot()["owned"].getArray()->contains(juce::var(6));take("chapter-rain-cache",600);require(service->snapshot()["owned"].getArray()->contains(juce::var(6)),"ten further recorded minutes make a missing waxed wrap obtainable");if(!alreadyOwned)require(latest()["grants"].isArray(),"shelter cache gift is attached to the acquisition ledger");
    service->equip(1,6);require(service->waitForIdle(),"waxed wrap prepared");auto rain=take("chapter-rain",300);require(has("ceramic_rain")&&latest()["finding"]["approach"].toString()=="WAXED WRAP","waxed return reveals the cups beneath the drains");
    view.refresh(false,0);require(view.displayedLandscape()==6,"equipped return reveals Ceramic Rain in Oscillator Fields");snapshot(view,root,"place-ceramic-rain");
    browse("place-next");require(view.displayedLandscape()==1,"rain-region browsing stays within Oscillator Fields");view.refresh(false,0);require(view.displayedLandscape()==1,"ordinary refresh preserves the player's scenery choice");view.setPage(1);view.setPage(0);require(view.displayedLandscape()==1,"page navigation preserves an explicitly browsed place");browse("place-previous");
    auto before=service->snapshot();auto events=story::itemLog(before);std::array<int,itemCount> quantities {};for(auto event:events)quantities[(size_t)(int)event["item"]]+=(int)event["count"];for(int item=0;item<itemCount;++item)require(quantities[(size_t)item]==(int)before["counts"][item],"item log reconciles starting kit, duplicate salvage and one-time gifts");
    auto id=juce::JSON::parse(rain.getChildFile("Recording.json"))["takeId"].toString();service->registerTake(id,rain);service->completed();require(service->waitForIdle()&&juce::JSON::toString(service->snapshot())==juce::JSON::toString(before),"receipt retry cannot replay chapter progress, item gifts or time credit");
    auto exported=root.getChildFile("chapter-character.json");service->exportCharacter(exported);require(service->waitForIdle(),"connected chapter exports");auto portable=juce::JSON::parse(exported)["profile"];require(story::validState(portable["narrative"])&&portable["narrative"]["choices"]["unlit_return"].isObject()&&story::itemLog(portable).size()==events.size(),"chapter results, annotations and item log remain portable");
    view.setPage(2);view.showFinding();snapshot(view,root,"chapter-ceramic-rain");require(service->waitForIdle()&&(bool)latest()["read"],"opening a new chapter card acknowledges its journal notice without rewarding it again");
    view.setPage(2);bool openedLog=false;for(auto* child:view.getChildren())if(auto* button=dynamic_cast<juce::Button*>(child);button&&button->isVisible()&&button->getComponentID()=="item-log"){button->onClick();openedLog=true;break;}require(openedLog,"Journal always exposes the item log");snapshot(view,root,"item-log");view.setPage(1);snapshot(view,root,"class-and-practice");
    bool explicitClass=false;for(auto* child:view.getChildren())if(child->getComponentID()=="equipped-class")explicitClass=child->isVisible()&&child->getTitle().contains("Equipped class");require(explicitClass,"selected class has a distinct equipped-class control");
    // Strong skills and a prepared relic supply alternate branch approaches.
    auto alternative=before.clone();auto n=alternative["narrative"].clone();n["choices"].getDynamicObject()->removeProperty("underbus_gardens");n["choices"].getDynamicObject()->removeProperty("memory_orchard");n["choices"].getDynamicObject()->removeProperty("ceramic_rain");n.getDynamicObject()->setProperty("chapterCarry",0.);alternative.getDynamicObject()->setProperty("narrative",n);alternative["skills"].getArray()->set(2,15.);Context c;c.profession=2;c.kit={0,1,10};Stats stats;stats.seconds=300;auto entry=juce::var(new juce::DynamicObject());entry.getDynamicObject()->setProperty("id",juce::Uuid().toString());entry.getDynamicObject()->setProperty("date","2026-11-01T12:00:00Z");story::grantItem(alternative,entry,10,"PREPARED RELIC FIXTURE");story::advance(alternative,entry,c,stats);require(entry["finding"]["site"].toString()=="memory_orchard"&&entry["finding"]["approach"].toString()=="ECHO STONE","prepared relic and class preference give another route through the connected chapter");
    auto makeEntry=[](){auto e=juce::var(new juce::DynamicObject());e.getDynamicObject()->setProperty("id",juce::Uuid().toString());e.getDynamicObject()->setProperty("date","2026-11-01T12:00:00Z");return e;};
    for(int role=0;role<3;++role)
    {
        auto fork=before.clone();auto facts=fork["narrative"].clone();facts["choices"].getDynamicObject()->removeProperty("first_winding");facts["choices"].getDynamicObject()->setProperty(role==0?"broken_crossing":role==1?"charged_contact":"answering_hollow",before["narrative"]["choices"]["broken_crossing"].clone());facts.getDynamicObject()->setProperty("chapterCarry",0.);fork.getDynamicObject()->setProperty("narrative",facts);Context roleContext;roleContext.profession=role;roleContext.kit={0,1,2};auto e=makeEntry();story::advance(fork,e,roleContext,stats);require(e["finding"]["site"].toString()=="first_winding"&&e["finding"]["approach"].toString()==(role==0?"WEAVER":role==1?"CHANNELER":"LISTENER"),"all three class insights offer their own first-winding approach");require(fork["xp"]==before["xp"],"authored chapter outcomes never add interaction XP");
    }
    auto shelter=before.clone();auto state=shelter["narrative"].clone();state["choices"].getDynamicObject()->removeProperty("ceramic_rain");state.getDynamicObject()->setProperty("chapterCarry",0.);state.getDynamicObject()->setProperty("rainShelter",8000.);shelter.getDynamicObject()->setProperty("narrative",state);shelter["owned"].getArray()->removeAllInstancesOf(juce::var(6));shelter["counts"].getArray()->set(6,0);shelter["grades"].getArray()->set(6,0);shelter["equipped"].getArray()->set(1,21);Context rainContext;rainContext.region=1;rainContext.kit={12,21,2};
    shelter.getDynamicObject()->setProperty("seconds",8300.);auto noCache=makeEntry();story::advance(shelter,noCache,rainContext,stats);require(!shelter["owned"].getArray()->contains(juce::var(6)),"shelter cache does not bypass its ten-recorded-minute wait");shelter.getDynamicObject()->setProperty("seconds",8600.);auto cache=makeEntry();story::advance(shelter,cache,rainContext,stats);require(shelter["owned"].getArray()->contains(juce::var(6))&&cache["grants"].size()==1&&!shelter["narrative"]["choices"]["ceramic_rain"].isObject(),"waxed-wrap cache grants once without resolving an expedition that did not carry it");
    auto later=makeEntry();story::advance(shelter,later,rainContext,stats);require((int)shelter["counts"][6]==1&&later["grants"].size()==0,"revisiting the shelter cannot duplicate its gift");rainContext.kit[1]=6;auto wrapped=makeEntry();story::advance(shelter,wrapped,rainContext,stats);require((bool)wrapped["finding"]["resolved"],"only the prepared waxed return resolves ceramic rain");
    auto legacy=before.clone();auto mixed=makeEntry();juce::Array<juce::var> loot,grades,grants;for(int grade:{1,2,2}){loot.add(3);grades.add(grade);}mixed.getDynamicObject()->setProperty("loot",loot);mixed.getDynamicObject()->setProperty("grades",grades);auto gift=juce::var(new juce::DynamicObject());gift.getDynamicObject()->setProperty("item",12);gift.getDynamicObject()->setProperty("reason","CAMP LEAD");grants.add(gift);mixed.getDynamicObject()->setProperty("grants",grants);auto oldFinding=juce::var(new juce::DynamicObject());oldFinding.getDynamicObject()->setProperty("campItem",12);mixed.getDynamicObject()->setProperty("finding",oldFinding);juce::Array<juce::var> one;one.add(mixed);legacy.getDynamicObject()->setProperty("journal",one);auto historical=story::itemLog(legacy);int probes=0,needles=0;for(auto event:historical){if((int)event["item"]==3){probes+=(int)event["count"];require((int)event["low"]==1&&(int)event["high"]==2&&event["date"]==mixed["date"],"item log retains mixed duplicate grades and original dates");}if((int)event["item"]==12)needles+=(int)event["count"];}require(probes==3&&needles==1,"item log groups duplicate salvage and deduplicates legacy camp-grant fields");

    auto imported=serviceAt(root.getChildFile("landscape-import"));imported->importCharacter(exported);require(imported->waitForIdle(),"old chapter character imports with its existing discoveries");
    AdventureView restored(imported);restored.setSize(928,246);restored.refresh(false,0);require(restored.displayedLandscape()==6,"portable discoveries reveal scenery without a profile migration or replay");
    imported->selectRegion(0);require(imported->waitForIdle(),"Ferrite scenery revisited");restored.refresh(false,0);require(restored.displayedLandscape()==5,"each region resumes its most recent discovery on first visit");
    auto processor=std::make_unique<CompanionProcessor>();processor->recorder.setAdventureService(imported);processor->selectTrack(7);processor->setPage(2);PixelEditor editor(*processor);editor.showPerformance();editor.openAdventure();
    AdventureView* native=nullptr;for(auto* child:editor.getChildren())if(auto* candidate=dynamic_cast<AdventureView*>(child))native=candidate;require(native!=nullptr,"native recorder contains the landscape browser");native->setPage(0);
    auto nextPlace=[&]{for(auto* child:native->getChildren())if(auto* button=dynamic_cast<juce::Button*>(child);button&&button->getComponentID()=="place-next"){button->onClick();return;}require(false,"native landscape arrow exists");};
    const auto beforeView=juce::JSON::toString(imported->snapshot());
    for(int target:{0,3,4,5,6})
    {
        if(target==6){imported->selectRegion(1);require(imported->waitForIdle(),"rain region selected for visual checks");native->refresh(false,0);}
        for(int tries=0;native->displayedLandscape()!=target&&tries<4;++tries)nextPlace();require(native->displayedLandscape()==target,"all approved locations reachable through their region arrows");
        const auto& art=assets::location(target);require(art.isValid()&&art.getWidth()==196&&art.getHeight()==76,"approved landscape has one small prepared image");
        for(auto size:{juce::Point<int>(756,450),juce::Point<int>(PixelEditor::defaultWidth,PixelEditor::defaultHeight)}){editor.setSize(size.x,size.y);editor.resized();snapshot(editor,root,"location-"+juce::String(target)+"-"+juce::String(size.x));}
        auto rendered=native->createComponentSnapshot(native->getLocalBounds());
        for(int y=0;y<76;++y)for(int x=0;x<196;++x)require(rendered.getPixelAt(x*2,(y+23)*2)==art.getPixelAt(x,y),"World uses the approved image alone with no redrawn scenery or character overlays");
        for(auto* first:native->getChildren())if(first->isVisible())for(auto* second:native->getChildren())if(second!=first&&second->isVisible())require(!first->getBounds().intersects(second->getBounds()),"World navigation hit areas do not overlap");
    }
    imported->selectRegion(0);require(imported->waitForIdle(),"restore destination after visual checks");require(juce::JSON::toString(imported->snapshot())==beforeView,"visual browsing and native rendering add no profile writes or rewards");
    imported->newCharacter("Fresh landscape");require(imported->waitForIdle(),"fresh character replaces prior landscape state");restored.refresh(false,0);require(restored.displayedLandscape()==0&&locations::available(imported->snapshot(),0).size()==1,"changing character clears previously visible discoveries");

}

int main(int argc,char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;if(argc==3&&juce::String::fromUTF8(argv[1])=="--export-icon"){juce::File file(juce::String::fromUTF8(argv[2]));juce::FileOutputStream out(file);return out.openedOk()&&juce::PNGImageFormat().writeImageToStream(copperwild::assets::icon().rescaled(256,256,juce::Graphics::lowResamplingQuality),out)?0:1;}require(argc==4,"output directory, effect and hosted instrument fixture arguments");juce::File parent(juce::String::fromUTF8(argv[1])),effect(juce::String::fromUTF8(argv[2]));auto root=parent.getChildFile(juce::Uuid().toString());require(root.createDirectory().wasOk(),"isolated test output folder");rulesChecks();expansionRules(root);persistenceChecks(root);recordingChecks(root,effect);attributionChecks(root,effect);migrationAndDiscovery(root);pluginLifecycle(root);charactersAndGrades(root);nativeNavigationAndNarrative(root);preparedExpeditions(root);hostedPractice(root,juce::File(juce::String::fromUTF8(argv[3])));connectedChapter(root);std::printf("PASS: Copperwild scavenger art, slow endless progression, character saves/export/import, migration, concurrency, audio/MIDI identity and plugin lifecycle\nPreviews: %s\n",root.getFullPathName().toRawUTF8());return 0;
}
