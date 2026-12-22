#include "AdventureService.h"
#include "AdventureContent.h"
#include "AdventureStory.h"
#include <map>
#include <mutex>
#if JUCE_WINDOWS
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace copperwild
{
namespace
{
juce::var object(){return juce::var(new juce::DynamicObject());}
void put(juce::var& o,const char* key,const juce::var& value){o.getDynamicObject()->setProperty(key,value);}
template<size_t N> juce::var array(const std::array<double,N>& values){juce::Array<juce::var> a;for(auto v:values)a.add(v);return a;}
template<size_t N> std::array<double,N> values(const juce::var& a){std::array<double,N> v {};for(size_t i=0;i<N;++i)v[i]=(double)a[(int)i];return v;}
bool number(const juce::var& v,double max=1.e15){return (v.isDouble()||v.isInt()||v.isInt64())&&std::isfinite((double)v)&&(double)v>=0&&(double)v<=max;}
bool numericArray(const juce::var& a,int n){if(!a.isArray()||a.size()!=n)return false;for(auto& v:*a.getArray())if(!number(v))return false;return true;}
bool atomicJson(const juce::File& file,const juce::var& value)
{
    if(file.getParentDirectory().createDirectory().failed())return false;
    juce::TemporaryFile temp(file);return temp.getFile().replaceWithText(juce::JSON::toString(value))&&temp.overwriteTargetFileWithTemporary();
}
juce::String nameOf(juce::String name){name=name.toUpperCase().retainCharacters("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -_").trim().substring(0,32);return name.isEmpty()?"TRACEWALKER":name;}
bool uuid(const juce::String& s){return !juce::Uuid(s).isNull()&&juce::Uuid(s).toString()==s;}
juce::String lockName(const juce::File& f){return "DTX-Copperwild-"+juce::String::toHexString(f.getFullPathName().hashCode64());}
juce::var narrativeState(){auto n=object();put(n,"version",1);put(n,"introSeen",false);put(n,"choices",object());return n;}
juce::var fresh()
{
    auto p=object();put(p,"schema",4);put(p,"narrative",narrativeState());put(p,"id",juce::Uuid().toString());put(p,"name","TRACEWALKER");put(p,"enabled",true);put(p,"reducedMotion",true);
    put(p,"xp",0.);put(p,"seconds",0.);put(p,"boss",0.);put(p,"skills",array(std::array<double,3>{}));put(p,"engines",array(std::array<double,4>{}));put(p,"slots",array(std::array<double,4>{}));
    juce::Array<juce::var> owned,equipped,counts,grades;for(int i=0;i<itemCount;++i){counts.add(i<3?1:0);grades.add(i<3?1:0);}for(int i=0;i<3;++i){owned.add(i);equipped.add(i);}
    put(p,"owned",owned);put(p,"equipped",equipped);put(p,"counts",counts);put(p,"grades",grades);put(p,"journal",juce::Array<juce::var>());put(p,"class",0);put(p,"region",0);
    put(p,"regionProgress",array(std::array<double,3>{}));put(p,"discoveredParts",0);put(p,"legacyRegions",1);put(p,"lootRoll",(juce::int64)0);put(p,"lootCarry",0.);return p;
}
bool validBase(const juce::var& p)
{
    if(!p.isObject()||!uuid(p["id"].toString())||!p["enabled"].isBool()||!p["reducedMotion"].isBool()||!number(p["xp"])||!number(p["seconds"])||!number(p["boss"])||!numericArray(p["skills"],3)||!numericArray(p["engines"],4)||!numericArray(p["slots"],4)||!p["owned"].isArray()||!p["equipped"].isArray()||p["equipped"].size()!=3||!p["journal"].isArray())return false;
    int limit=(int)p["schema"]<3?12:itemCount;
    for(auto& v:*p["owned"].getArray())if(!v.isInt()||(int)v<0||(int)v>=limit)return false;
    for(int slot=0;slot<3;++slot){auto v=p["equipped"][slot];if(!v.isInt()||(int)v<0||(int)v>=limit||items[(size_t)(int)v].slot!=slot||!p["owned"].getArray()->contains(v))return false;}
    for(auto& j:*p["journal"].getArray())if(!j.isObject()||j["id"].toString().isEmpty()||!number(j["xp"])||!number(j["seconds"]))return false;return true;
}
bool validProfile(const juce::var& p)
{
    if((int)p["schema"]!=4||!validBase(p)||!p["name"].isString()||p["name"].toString()!=nameOf(p["name"].toString())||!p["class"].isInt()||(int)p["class"]<0||(int)p["class"]>2||!p["legacyRegions"].isInt()||(int)p["legacyRegions"]<1||(int)p["legacyRegions"]>3||!p["region"].isInt()||(int)p["region"]<0||(int)p["region"]>=unlockedRegions((double)p["seconds"],(int)p["legacyRegions"])||!numericArray(p["counts"],itemCount)||!numericArray(p["grades"],itemCount)||!numericArray(p["regionProgress"],3)||!p["discoveredParts"].isInt()||(int)p["discoveredParts"]<0||(int)p["discoveredParts"]>65535||!number(p["lootRoll"],1.e9)||std::floor((double)p["lootRoll"])!=(double)p["lootRoll"]||!number(p["lootCarry"],1800)|| (double)p["lootCarry"]>=1800)return false;
    auto n=p["narrative"];if(!n.isObject()||(int)n["version"]!=1||!n["introSeen"].isBool()||!n["choices"].isObject()||n["choices"].getDynamicObject()->getProperties().size()>32)return false;
    for(auto field:{"routeSeconds","hints"})if(n.hasProperty(field)&&!n[field].isObject())return false;
    for(int route=0;route<3;++route){auto key=juce::Identifier(content::routeIds[(size_t)route]);
        auto seconds=n["routeSeconds"][key];if(!seconds.isVoid()&&(!number(seconds,120)|| (double)seconds>=120))return false;
        auto hint=n["hints"][key];if(!hint.isVoid()&&!hint.isBool())return false;
        auto result=n["choices"][key];if(!result.isVoid()&&(!result.isObject()||!result["source"].isString()||!result["text"].isString()||result["text"].toString().length()>2048))return false;
    }
    if(!story::validState(n))return false;
    auto trace=n["choices"]["first_trace"];if(!trace.isVoid()&&(!trace.isObject()||!trace["choice"].isInt()||(int)trace["choice"]<0||(int)trace["choice"]>2||!trace["text"].isString()||trace["text"].toString().length()>2048))return false;
    for(int i=0;i<itemCount;++i){double count=(double)p["counts"][i],grade=(double)p["grades"][i];if(count>1.e9||grade>1.e6||std::floor(count)!=count||std::floor(grade)!=grade||(count>0&&grade<1))return false;}
    for(auto& v:*p["owned"].getArray())if((double)p["counts"][(int)v]<1)return false;return true;
}
juce::var upgrade(juce::var p)
{
    if((int)p["schema"]==1&&validBase(p))
    {
        juce::Array<juce::var> counts;for(int i=0;i<12;++i)counts.add(i<3?1:0);
        for(auto& j:*p["journal"].getArray())if(j["loot"].isArray())for(auto& item:*j["loot"].getArray()){int i=(int)item;if(i>=0&&i<12)counts.set(i,(int)counts[i]+1);}
        for(auto& item:*p["owned"].getArray())if((int)counts[(int)item]==0)counts.set((int)item,1);
        put(p,"counts",counts);put(p,"class",0);put(p,"region",0);put(p,"regionProgress",array(std::array<double,3>{(double)p["boss"]*1.2,0,0}));put(p,"discoveredParts",0);put(p,"schema",2);
    }
    if((int)p["schema"]==2&&validBase(p)&&numericArray(p["counts"],12)&&numericArray(p["regionProgress"],3))
    {
        for(auto& count:*p["counts"].getArray())if(!number(count,1.e9)||std::floor((double)count)!=(double)count)return {};
        juce::Array<juce::var> counts,grades;for(int i=0;i<itemCount;++i){int n=i<12?(int)p["counts"][i]:0;counts.add(n);grades.add(n>0?1:0);}
        auto progress=p["regionProgress"].clone();for(int i=0;i<3;++i){double old=(double)progress[i],depth=std::floor(old/120.),inside=old-depth*120.;progress.getArray()->set(i,depthDistance(depth)+inside*2.5*(1.+.12*depth));}
        put(p,"counts",counts);put(p,"grades",grades);put(p,"regionProgress",progress);put(p,"name","TRACEWALKER");double seconds=(double)p["seconds"];
        put(p,"legacyRegions",seconds>=1200?3:seconds>=480?2:1);put(p,"lootRoll",(juce::int64)std::floor(seconds/480.));put(p,"lootCarry",std::fmod(seconds,480.)*3.75);put(p,"schema",3);
    }
    if((int)p["schema"]==3&&validBase(p)){put(p,"narrative",narrativeState());put(p,"schema",4);}
    return p;
}
void addArray(juce::var& p,const char* key,const juce::var& v){auto a=p[key].clone();for(int i=0;i<a.size();++i)a.getArray()->set(i,(double)a[i]+(double)v[i]);put(p,key,a);}
juce::var contextOf(const juce::var& p)
{
    Context c;c.profession=(int)p["class"];c.region=(int)p["region"];c.equipmentPower=0;for(int slot=0;slot<3;++slot){int i=(int)p["equipped"][slot];c.kit[(size_t)slot]=i;c.equipmentPower+=itemPower(i,(int)p["grades"][i]);}return saveContext(c,p["id"].toString());
}
juce::var envelope(const juce::var& p,bool portable)
{
    auto data=p.clone();data.getDynamicObject()->removeProperty("characters");if(portable)for(auto& j:*data["journal"].getArray())j.getDynamicObject()->removeProperty("folder");
    auto e=object();put(e,"format","copperwild-character");put(e,"version",1);put(e,"savedAt",juce::Time::getCurrentTime().toISO8601(true));put(e,"profile",data);return e;
}
bool readCharacter(const juce::File& file,juce::var& p,bool portable)
{
    if(!file.existsAsFile()||file.getSize()>16*1024*1024)return false;auto e=juce::JSON::parse(file);
    if(e["format"].toString()!="copperwild-character"||(int)e["version"]!=1)return false;
    p=upgrade(e["profile"].clone());if(!validProfile(p))return false;p.getDynamicObject()->removeProperty("characters");
    if(portable)for(auto& j:*p["journal"].getArray())j.getDynamicObject()->removeProperty("folder");return true;
}
juce::int64 processStarted(unsigned long pid)
{
#if JUCE_WINDOWS
    HANDLE process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,pid);if(!process)return GetLastError()==ERROR_ACCESS_DENIED?-1:0;
    FILETIME created{},exited{},kernel{},user{};bool ok=GetProcessTimes(process,&created,&exited,&kernel,&user)&&WaitForSingleObject(process,0)==WAIT_TIMEOUT;CloseHandle(process);
    return ok?(juce::int64)(((uint64_t)created.dwHighDateTime<<32)|created.dwLowDateTime):0;
#else
    juce::ignoreUnused(pid);return 0;
#endif
}
juce::var registration(const juce::String& id,const juce::File& folder)
{
    auto p=object();put(p,"id",id);put(p,"folder",folder.getFullPathName());
#if JUCE_WINDOWS
    auto pid=GetCurrentProcessId();put(p,"owner",(juce::int64)pid);put(p,"started",processStarted(pid));
#endif
    return p;
}
bool activeTakes(const juce::File& root)
{
    for(auto file:root.getChildFile("pending").findChildFiles(juce::File::findFiles,false,"*.json"))
    {
        auto p=juce::JSON::parse(file);auto path=p["folder"].toString();if(!juce::File::isAbsolutePath(path))continue;
        // Remaining completed markers need their reward/receipt settled first.
        if(juce::File(path).getChildFile("Recording.json").existsAsFile())return true;
        auto started=(juce::int64)p["started"],observed=processStarted((unsigned long)(juce::int64)p["owner"]);if(started>0&&(observed==started||observed==-1))return true;
    }
    return false;
}
}
juce::var saveStats(const Stats& s){auto v=object();put(v,"seconds",s.seconds);put(v,"bonus",s.bonusSeconds);put(v,"midi",s.midiSeconds);put(v,"curves",array(s.curveSeconds));put(v,"engines",array(s.engineSeconds));put(v,"slots",array(s.slotSeconds));put(v,"parts",(int)s.parts);return v;}
bool readStats(const juce::var& v,Stats& s)
{
    if(!v.isObject()||!number(v["seconds"])||!number(v["bonus"])||!number(v["midi"])||!numericArray(v["curves"],2)||!numericArray(v["engines"],4)||!numericArray(v["slots"],4))return false;
    if(v.hasProperty("parts")&&(!v["parts"].isInt()||(int)v["parts"]<0||(int)v["parts"]>65535))return false;
    s.seconds=(double)v["seconds"];s.bonusSeconds=(double)v["bonus"];s.midiSeconds=(double)v["midi"];s.parts=(uint16_t)(int)v["parts"];s.curveSeconds=values<2>(v["curves"]);s.engineSeconds=values<4>(v["engines"]);s.slotSeconds=values<4>(v["slots"]);return valid(s);
}
juce::var saveContext(const Context& c,const juce::String& id){auto v=object();put(v,"class",c.profession);put(v,"region",c.region);put(v,"equipmentPower",c.equipmentPower);put(v,"profileId",id);if(c.kit[0]>=0){juce::Array<juce::var> kit;for(auto item:c.kit)kit.add(item);put(v,"kit",kit);}return v;}
bool readContext(const juce::var& v,Context& c){if(!v.isObject()||!v["class"].isInt()||!v["region"].isInt()||!v["equipmentPower"].isInt())return false;c.profession=(int)v["class"];c.region=(int)v["region"];c.equipmentPower=(int)v["equipmentPower"];if(v.hasProperty("kit")){if(!v["kit"].isArray()||v["kit"].size()!=3)return false;for(int i=0;i<3;++i){if(!v["kit"][i].isInt())return false;c.kit[(size_t)i]=(int)v["kit"][i];}}return validContext(c);}
juce::File Service::defaultRoot(){auto path=juce::SystemStats::getEnvironmentVariable("DTX_COPPERWILD_PROFILE",{});if(juce::File::isAbsolutePath(path))return juce::File(path);return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("DigitaktCompanion").getChildFile("Copperwild");}
std::shared_ptr<Service> Service::sharedDefault()
{
    static std::mutex factoryMutex;static std::map<juce::String,std::weak_ptr<Service>> services;std::lock_guard<std::mutex> lock(factoryMutex);auto root=defaultRoot();auto& weak=services[root.getFullPathName().toLowerCase()];if(auto live=weak.lock())return live;auto live=std::make_shared<Service>(root);weak=live;return live;
}
Service::Service(juce::File root):Thread("Copperwild rewards"),directory(std::move(root)),fileLock(lockName(directory)){view=fresh();startThread(juce::Thread::Priority::low);}
Service::~Service(){signalThreadShouldExit();notify();stopThread(10000);}
juce::var Service::snapshot() const {const juce::ScopedLock lock(mutex);return view.clone();}
juce::String Service::status() const {const juce::ScopedLock lock(mutex);return message;}
void Service::publish(const juce::var& p,const juce::String& error){const juce::ScopedLock lock(mutex);view=p.clone();put(view,"characters",library.clone());message=error;tracking.store((bool)p["enabled"]);still.store((bool)p["reducedMotion"]);ready.store(true);viewRevision.fetch_add(1);}
void Service::setEnabled(bool v){{const juce::ScopedLock lock(mutex);commands.push_back({0,0,v?1:0,{}});submitted.fetch_add(1);}tracking.store(v);notify();}
void Service::setReducedMotion(bool v){{const juce::ScopedLock lock(mutex);commands.push_back({1,0,v?1:0,{}});submitted.fetch_add(1);}still.store(v);notify();}
void Service::equip(int slot,int item){if(slot<0||slot>2||item<0||item>=itemCount)return;{const juce::ScopedLock lock(mutex);commands.push_back({2,slot,item,{}});submitted.fetch_add(1);}notify();}
void Service::cycleEquipment(int slot,int direction)
{
    if(slot<0||slot>2||direction==0)return;{const juce::ScopedLock lock(mutex);commands.push_back({12,slot,direction>0?1:-1,{}});submitted.fetch_add(1);}notify();
}

void Service::selectClass(int value){if(value<0||value>2)return;{const juce::ScopedLock lock(mutex);commands.push_back({3,0,value,{}});submitted.fetch_add(1);}notify();}
void Service::selectRegion(int value){if(value<0||value>2)return;{const juce::ScopedLock lock(mutex);commands.push_back({4,0,value,{}});submitted.fetch_add(1);}notify();}
void Service::enqueue(int kind,const juce::String& text){{const juce::ScopedLock lock(mutex);commands.push_back({kind,0,0,text});submitted.fetch_add(1);}notify();}
void Service::saveCharacter(const juce::String& name){enqueue(5,name);}
void Service::newCharacter(const juce::String& name){enqueue(6,name);}
void Service::restoreCharacter(const juce::File& f){enqueue(7,f.getFullPathName());}
void Service::exportCharacter(const juce::File& f){enqueue(8,f.getFullPathName());}
void Service::importCharacter(const juce::File& f){enqueue(9,f.getFullPathName());}
void Service::acknowledgeIntro(const juce::String& id){enqueue(10,id);}
void Service::acknowledgeFinding(const juce::String& id,const juce::String& entry){enqueue(13,id+"|"+entry);}
void Service::resolveFirstTrace(const juce::String& id,int approach){if(approach>=0&&approach<3)enqueue(11,id+"|"+juce::String(approach));}
juce::var Service::takeContext() const {const juce::ScopedLock lock(mutex);return contextOf(view);}
juce::var Service::prepareTake(const juce::String& id,const juce::File& folder)
{
    if(!enabled()||!uuid(id))return {};
    // Commit camp edits before freezing the departure loadout (control thread).
    if(submitted.load()!=finished.load()&&!waitForIdle(500))return {};
    // Control thread only. The same lock guards character activation and marker
    // creation, so another instance cannot switch identities between them.
    juce::InterProcessLock transaction(lockName(directory));if(!transaction.enter(100))return {};
    juce::var p,result;if(load(p)&&(bool)p["enabled"]&&atomicJson(directory.getChildFile("pending").getChildFile(id+".json"),registration(id,folder)))result=contextOf(p);
    transaction.exit();notify();return result;
}
void Service::registerTake(const juce::String& id,const juce::File& folder)
{
    if(!atomicJson(directory.getChildFile("pending").getChildFile(id+".json"),registration(id,folder))){const juce::ScopedLock lock(mutex);registrations.emplace_back(id,folder);message="PROGRESS STORAGE UNAVAILABLE";}notify();
}
bool Service::load(juce::var& p)
{
    auto file=directory.getChildFile("Profile.json");if(!file.existsAsFile()){p=fresh();return store(p);}p=juce::JSON::parse(file);if(validProfile(p))return true;
    int schema=(int)p["schema"];if((schema==1||schema==2||schema==3)&&validBase(p)){auto upgraded=upgrade(p.clone());if(validProfile(upgraded)){if(!atomicJson(directory.getChildFile("Profile-v"+juce::String(schema)+".json"),p))return false;p=upgraded;return atomicJson(file,p);}}
    if(p.isObject()&&(schema>4||(schema==4&&(int)p["narrative"]["version"]>1)))return false;auto backup=upgrade(juce::JSON::parse(directory.getChildFile("Profile.backup.json")));
    if(!file.copyFileTo(directory.getNonexistentChildFile("Profile-corrupt",".json",false)))return false;p=validProfile(backup)?backup:fresh();return atomicJson(file,p);
}
bool Service::store(const juce::var& p)
{
    if(!validProfile(p))return false;auto file=directory.getChildFile("Profile.json");if(file.existsAsFile()){auto previous=juce::JSON::parse(file);if(validProfile(previous)&&!atomicJson(directory.getChildFile("Profile.backup.json"),previous))return false;}return atomicJson(file,p);
}
void Service::refreshLibrary()
{
    auto folder=directory.getChildFile("Characters");auto stamp=folder.getLastModificationTime().toMilliseconds();if(stamp==libraryStamp)return;libraryStamp=stamp;juce::Array<juce::var> list;auto files=folder.findChildFiles(juce::File::findFiles,false,"*.json");files.sort();
    for(auto file:files){juce::var p;if(readCharacter(file,p,false)){auto item=object();put(item,"file",file.getFullPathName());put(item,"name",p["name"]);put(item,"xp",p["xp"]);put(item,"id",p["id"]);list.add(item);}}library=list;
}
bool Service::characterCommand(const Command& command,juce::var& p,juce::String& status)
{
    auto saveLocal=[&](const juce::var& data){return atomicJson(directory.getChildFile("Characters").getChildFile(data["id"].toString()+".json"),envelope(data,false));};
    if(command.kind==5){auto next=p.clone();put(next,"name",nameOf(command.text));if(!saveLocal(next)||!store(next)){status="CHARACTER SAVE FAILED";return false;}p=next;libraryStamp=-1;status="CHARACTER SAVED";return true;}
    if(command.kind==8)
    {
        juce::File out(command.text);if(out==directory.getChildFile("Profile.json")||out.getParentDirectory()==directory.getChildFile("Characters")){status="EXPORT OUTSIDE CHARACTER STORAGE";return false;}
        bool ok=atomicJson(out,envelope(p,true));status=ok?"CHARACTER EXPORTED":"EXPORT FAILED";return ok;
    }
    if(activeTakes(directory)){status="FINISH RECORDINGS BEFORE SWITCHING";return false;}
    juce::var next;
    if(command.kind==6){next=fresh();put(next,"name",nameOf(command.text));put(next,"enabled",p["enabled"]);put(next,"reducedMotion",p["reducedMotion"]);}
    else
    {
        juce::File file(command.text);if(command.kind==7&&file.getParentDirectory()!=directory.getChildFile("Characters")){status="INVALID CHARACTER SAVE";return false;}
        if(!readCharacter(file,next,command.kind==9)){status="INVALID CHARACTER FILE";return false;}
        // Preserve application preferences when activating a different scavenger.
        put(next,"enabled",p["enabled"]);put(next,"reducedMotion",p["reducedMotion"]);
    }
    auto recovery=directory.getChildFile("Recoveries").getChildFile(juce::Uuid().toString()+".json");
    if(!saveLocal(p)||!atomicJson(recovery,envelope(p,false))||!store(next)){status="CHARACTER SWITCH FAILED";return false;}
    p=next;if(!saveLocal(p))status="CHARACTER ACTIVE / LOCAL SAVE PENDING";else status=command.kind==6?"NEW SCAVENGER READY":"CHARACTER RESTORED";
    libraryStamp=-1;return true;
}
int firstTraceSource(const juce::var& profile,int item)
{
    if(item<0||item>2||(double)profile["seconds"]<120||!profile["owned"].isArray()||!profile["owned"].getArray()->contains(juce::var(item)))return -1;
    if(!profile["journal"].isArray()||profile["journal"].size()==0)return -1;
    int source=-1;double elapsed=0;
    for(int i=0;i<profile["journal"].size();++i){auto entry=profile["journal"][i];elapsed+=(double)entry["seconds"];
        if(elapsed+1e-6>=120&&(!entry["kit"].isArray()||(int)entry["kit"][items[(size_t)item].slot]==item)){source=i;break;}}
    // Earlier imported previews can retain total time without a full old journal.
    if(source<0&&elapsed<120&&!profile["journal"][profile["journal"].size()-1]["kit"].isArray())source=profile["journal"].size()-1;
    return source;
}

bool Service::narrativeCommand(const Command& command,juce::var& p,juce::String& status)
{
    auto id=command.text.upToFirstOccurrenceOf("|",false,false);
    if(id!=p["id"].toString()){status="CHARACTER CHANGED / REOPEN THE NOTE";return false;}
    if(activeTakes(directory)){status="AVAILABLE AFTER THIS TAKE";return false;}
    auto next=p.clone();auto n=next["narrative"].clone();
    if(command.kind==10)put(n,"introSeen",true);
    else
    {
        if(n["choices"]["first_trace"].isObject()){status="FINDING ALREADY RECORDED";return true;}
        int choice=command.text.fromFirstOccurrenceOf("|",false,false).getIntValue();
        if(choice<0||choice>2||(double)p["seconds"]<120||firstTraceSource(p,choice)<0){status="APPROACH UNAVAILABLE";return false;}
        auto result=object();put(result,"choice",choice);put(result,"text",content::traceResults[(size_t)choice]);put(result,"date",juce::Time::getCurrentTime().toISO8601(true));
        if(next["journal"].size()==0){status="SAVE AN EXPEDITION FIRST";return false;}
        auto& entry=next["journal"].getArray()->getReference(firstTraceSource(p,choice));put(result,"source",entry["id"]);put(entry,"story",result.clone());
        auto choices=n["choices"].clone();put(choices,"first_trace",result);put(n,"choices",choices);
    }
    put(next,"narrative",n);if(!store(next)){status="STORY SAVE FAILED / TRY AGAIN";return false;}p=next;status.clear();return true;
}
namespace {
void expeditionFinding(juce::var& next,juce::var& entry,const Context& context,const Stats& stats,int version)
{
    if(version<5||context.kit[0]<0)return;
    juce::Array<juce::var> kit;for(int item:context.kit)kit.add(item);put(entry,"kit",kit);
    auto narrative=next["narrative"].clone();
    if(!narrative["choices"]["first_trace"].isObject())return;
    int route=context.profession;auto key=juce::Identifier(content::routeIds[(size_t)route]);
    if(narrative["choices"].hasProperty(key)){if(version>=6)story::advance(next,entry,context,stats);return;}
    auto progress=narrative["routeSeconds"].isObject()?narrative["routeSeconds"].clone():object();
    double elapsed=(double)progress[key]+stats.seconds;
    if(elapsed+1e-6<120){progress.getDynamicObject()->setProperty(key,elapsed);put(narrative,"routeSeconds",progress);put(next,"narrative",narrative);return;}
    progress.getDynamicObject()->setProperty(key,std::fmod(elapsed,120.));put(narrative,"routeSeconds",progress);
    int item=content::routeItems[(size_t)route],slot=items[(size_t)item].slot;bool packed=context.kit[(size_t)slot]==item;
    auto finding=object();put(finding,"route",route);put(finding,"resolved",packed);put(finding,"requiredItem",item);
    bool firstHint=!narrative["hints"][key].isBool();
    if(packed)
    {
        put(finding,"text",content::routeResults[(size_t)route]);auto choices=narrative["choices"].clone();
        auto result=object();put(result,"source",entry["id"]);put(result,"text",finding["text"]);put(result,"date",entry["date"]);
        choices.getDynamicObject()->setProperty(key,result);put(narrative,"choices",choices);
    }
    else
    {
        put(finding,"text",firstHint&&!next["owned"].getArray()->contains(juce::var(item))?content::routeBlocked[(size_t)route]:content::routeWaiting[(size_t)route]);
        auto hints=narrative["hints"].isObject()?narrative["hints"].clone():object();hints.getDynamicObject()->setProperty(key,true);put(narrative,"hints",hints);
        // A one-time story lead supplies the opening kit, without changing the
        // salvage schedule or replacing a stronger duplicate already owned.
        if(firstHint&&!next["owned"].getArray()->contains(juce::var(item)))
        {
            story::grantItem(next,entry,item,"CAMP LEAD");put(finding,"campItem",item);
        }
    }
    put(entry,"finding",finding);put(next,"narrative",narrative);
}
}

bool Service::process(const juce::File& file,juce::var& p)
{
    auto pending=juce::JSON::parse(file);auto id=pending["id"].toString(),path=pending["folder"].toString();if(!uuid(id)||!juce::File::isAbsolutePath(path))return false;
    auto take=juce::File(path),manifestFile=take.getChildFile("Recording.json");if(!manifestFile.existsAsFile())return true;auto manifest=juce::JSON::parse(manifestFile);if(manifest["takeId"].toString()!=id)return false;
    if(!(bool)manifest["complete"]){file.deleteFile();return true;}auto detail=manifest["adventure"];Stats stats;int version=(int)detail["rules"];if(version<1||version>rulesVersion||!readStats(detail["stats"],stats))return false;
    Context context;if(version>=2&&(!readContext(detail["context"],context)||detail["context"]["profileId"].toString()!=p["id"].toString()))return false;
    bool applied=false;for(auto& j:*p["journal"].getArray())if(j["id"].toString()==id){applied=true;break;}
    auto receipt=object();put(receipt,"schema",3);put(receipt,"takeId",id);put(receipt,"profileId",p["id"]);put(receipt,"rules",version);put(receipt,"stats",saveStats(stats));put(receipt,"context",saveContext(context,p["id"].toString()));
    if(!applied&&stats.seconds>0)
    {
        auto next=p.clone();auto r=reward(stats,version);auto entry=object();put(entry,"id",id);put(entry,"folder",path);put(entry,"date",manifest["recordedAt"]);put(entry,"seconds",stats.seconds);put(entry,"xp",r.xp);put(entry,"skills",array(r.skills));put(entry,"engines",array(r.engines));put(entry,"slots",array(r.slots));put(entry,"class",context.profession);put(entry,"region",context.region);
        double damage=combatProgress(context,stats,(double)p["xp"],values<3>(p["skills"]),values<4>(p["engines"]),values<4>(p["slots"]));auto progress=next["regionProgress"].clone();double before=(double)progress[context.region];auto old=encounter(before),now=encounter(before+damage);progress.getArray()->set(context.region,before+damage);put(next,"regionProgress",progress);put(next,"boss",(double)progress[0]/3.);put(entry,"damage",damage);put(entry,"defeated",(juce::int64)(now.defeated-old.defeated));put(entry,"bosses",(juce::int64)(now.bosses-old.bosses));
        // Keep encounter flavour in the completed journal, without a live
        // combat display. At most three species can be seen, even on long takes.
        juce::Array<juce::var> sightings;auto crossed=now.defeated-old.defeated;
        int seen=(int)std::min<int64_t>(3,std::max<int64_t>(1,crossed+(now.remaining+1e-8<now.hp?1:0)));
        for(int i=0;i<seen;++i)sightings.add((old.creature+i)%3);put(entry,"sightings",sightings);
        put(entry,"discoveries",(int)stats.parts&~(int)next["discoveredParts"]);put(next,"discoveredParts",(int)next["discoveredParts"]|(int)stats.parts);
        double seconds=(double)next["seconds"]+stats.seconds;put(next,"seconds",seconds);if(version<3)put(next,"legacyRegions",std::max((int)next["legacyRegions"],seconds>=1200?3:seconds>=480?2:1));
        double carry=(double)next["lootCarry"]+stats.seconds*(version<3?3.75:1.);juce::int64 roll=(juce::int64)next["lootRoll"];auto salvageResult=salvage(carry,roll,version);auto rolls=salvageResult.rolls;auto owned=next["owned"].clone(),counts=next["counts"].clone(),grades=next["grades"].clone();juce::Array<juce::var> found,foundGrades;
        auto seed=(uint64_t)next["id"].toString().hashCode64();for(juce::int64 i=0;i<rolls;++i,++roll){int item=lootIndex(seed,(uint64_t)roll,version),grade=version<3?1:lootGrade((uint64_t)roll);found.add(item);foundGrades.add(grade);counts.getArray()->set(item,(double)counts[item]+1);grades.getArray()->set(item,std::max((int)grades[item],grade));if(!owned.getArray()->contains(juce::var(item)))owned.getArray()->add(item);}
        put(next,"lootRoll",roll);put(next,"lootCarry",salvageResult.carry);put(next,"owned",owned);put(next,"counts",counts);put(next,"grades",grades);put(entry,"loot",found);put(entry,"grades",foundGrades);put(next,"xp",(double)next["xp"]+r.xp);
        addArray(next,"skills",array(r.skills));addArray(next,"engines",array(r.engines));addArray(next,"slots",array(r.slots));expeditionFinding(next,entry,context,stats,version);next["journal"].getArray()->add(entry);if(!store(next))return false;p=next;put(receipt,"award",entry);
    }
    else for(auto& j:*p["journal"].getArray())if(j["id"].toString()==id){put(receipt,"award",j);break;}
    if(!atomicJson(take.getChildFile("Adventure.json"),receipt))return false;file.deleteFile();return true;
}
void Service::run()
{
    juce::String characterStatus;
    do
    {
        busy.store(true);juce::var p;juce::String error;bool retry=false;
        if(fileLock.enter(1000))
        {
            if(load(p))
            {
                std::deque<std::pair<juce::String,juce::File>> pending;{const juce::ScopedLock lock(mutex);pending.swap(registrations);}
                for(auto& item:pending)if(!atomicJson(directory.getChildFile("pending").getChildFile(item.first+".json"),registration(item.first,item.second))){const juce::ScopedLock lock(mutex);registrations.push_back(item);retry=true;error="PROGRESS STORAGE UNAVAILABLE";}
                // Settle completed takes before saving or activating characters.
                int previousEntries=p["journal"].size();auto files=directory.getChildFile("pending").findChildFiles(juce::File::findFiles,false,"*.json");files.sort();for(auto file:files)if(!process(file,p)){error="PROGRESS PENDING / RECORDINGS SAFE";retry=true;}if(p["journal"].size()!=previousEntries)characterStatus.clear();
                std::deque<Command> work;{const juce::ScopedLock lock(mutex);work.swap(commands);}
                for(auto command:work)
                {
                    if(command.kind==10||command.kind==11){narrativeCommand(command,p,error);characterStatus=error;finished.fetch_add(1);continue;}
                    if(command.kind>=5&&command.kind<=9){characterCommand(command,p,error);characterStatus=error;finished.fetch_add(1);continue;}
                    if(error==characterStatus)error.clear();characterStatus.clear();
                    auto next=p.clone();if(command.kind==0)put(next,"enabled",command.item!=0);if(command.kind==1)put(next,"reducedMotion",command.item!=0);
                    if(command.kind==2&&items[(size_t)command.item].slot==command.slot&&next["owned"].getArray()->contains(juce::var(command.item)))next["equipped"].getArray()->set(command.slot,command.item);
                    if(command.kind==12)
                    {
                        juce::Array<int> available;for(auto value:*next["owned"].getArray()){int item=(int)value;if(items[(size_t)item].slot==command.slot)available.add(item);}
                        if(available.size()<2){finished.fetch_add(1);continue;}
                        int at=available.indexOf((int)next["equipped"][command.slot]);if(!available.isEmpty())next["equipped"].getArray()->set(command.slot,available[(at+command.item+available.size())%available.size()]);
                    }
                    if(command.kind==13)
                    {
                        if(command.text.upToFirstOccurrenceOf("|",false,false)!=p["id"].toString()){finished.fetch_add(1);continue;}
                        bool changed=false;auto source=command.text.fromFirstOccurrenceOf("|",false,false);
                        for(auto& entry:*next["journal"].getArray())if(entry["id"].toString()==source&&entry["finding"]["site"].isString()&&!(bool)entry["read"]){put(entry,"read",true);changed=true;break;}
                        if(!changed){finished.fetch_add(1);continue;}
                    }
                    if(command.kind==3)put(next,"class",command.item);if(command.kind==4&&command.item<unlockedRegions((double)next["seconds"],(int)next["legacyRegions"]))put(next,"region",command.item);
                    if(store(next)){p=next;finished.fetch_add(1);}else{const juce::ScopedLock lock(mutex);commands.push_front(command);retry=true;error="PROGRESS SAVE PENDING";}
                }
                // Idle cross-instance refreshes must not erase a command result
                // before the UI has had a chance to show it.
                refreshLibrary();publish(p,error.isNotEmpty()?error:characterStatus);
            }
            else {const juce::ScopedLock lock(mutex);message="PROFILE UNAVAILABLE / RECORDINGS SAFE";retry=true;}
            fileLock.exit();
        }
        else retry=true;
        initialized.signal();busy.store(false);if(threadShouldExit())break;wait(retry?2000:-1);
    }while(true);
}
bool Service::waitForIdle(int milliseconds){auto end=juce::Time::getMillisecondCounter()+milliseconds;auto before=revision();notify();do{if(revision()>before&&!busy.load()&&submitted.load()==finished.load())return true;juce::Thread::sleep(10);}while(juce::Time::getMillisecondCounter()<end);return false;}
}
