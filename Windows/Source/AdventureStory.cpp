#include "AdventureStory.h"
#include "AdventureContent.h"

namespace copperwild::story
{
namespace {
juce::var object(){return juce::var(new juce::DynamicObject());}
void put(juce::var& v,const char* key,const juce::var& value){v.getDynamicObject()->setProperty(key,value);}
bool numeric(const juce::var& v,double maximum=1.e15){return (v.isInt()||v.isInt64()||v.isDouble())&&std::isfinite((double)v)&&(double)v>=0&&(double)v<=maximum;}
bool known(const juce::var& p,const char* key){return p["narrative"]["choices"][key].isObject();}
bool packed(const Context& c,int item){return c.kit[(size_t)items[(size_t)item].slot]==item;}
bool owns(const juce::var& p,int item){return p["owned"].isArray()&&p["owned"].getArray()->contains(juce::var(item));}
struct Site {const char* id;const char* title;};
constexpr std::array<Site,9> sites {{{"first_winding","THE FIRST WINDING"},{"dry_cabinet","THE DRY-SIDE CABINET"},{"underbus_gardens","THE UNDERBUS GARDENS"},{"charged_ruins","THE CHARGED RUINS"},{"memory_orchard","THE MEMORY ORCHARD"},{"open_turn","THE KEEPER WITH ONE OPEN TURN"},{"ceramic_rain","THE CERAMIC RAIN"},{"quiet_return","THE EARLIER MARKS"},{"unlit_return","THE UNLIT RETURN"}}};
struct Visit {bool available=false,ready=false;int required=-1,grant=-1;juce::String text,approach;};
Visit evaluate(int site,const juce::var& p,const Context& c)
{
    Visit v;double seconds=(double)p["seconds"];auto skill=[&](int i){return (double)p["skills"][i];};
    bool weaving=known(p,"broken_crossing"),channeling=known(p,"charged_contact"),listening=known(p,"answering_hollow"),winding=known(p,"first_winding");
    int insights=(known(p,"underbus_gardens")?1:0)+(known(p,"charged_ruins")?1:0)+(known(p,"memory_orchard")?1:0);
    if(site==0)
    {
        v.available=seconds>=900&&(weaving||channeling||listening);v.ready=true;
        int approach=c.profession;if(!(approach==0?weaving:approach==1?channeling:listening))approach=weaving?0:channeling?1:2;
        constexpr const char* results[]={"You bind the loose turn to its neighbour, leaving room for it to move. The warmth reaches the centre again. The reed uncurls a little.","You clear a buried contact beside the coil. Warmth travels through the old route, slowly enough to remain. A bead of water slips down the reed.","You leave a small space in the pattern you have learned. The keeper answers through it. The loose turn settles, and the reed moves in the still air."};
        v.approach=content::callingNames[(size_t)approach];v.text="A shallow coil surrounds a single reed. Its outer turns are cold. A loose turn has begun to pull away.\n\n"+juce::String(results[approach])+"\n\nYou had thought the winding was guarding a passage. On the way home, you keep thinking about the reed.";
    }
    if(site==1)
    {
        v.available=winding&&seconds>=1200;v.ready=true;v.grant=21;v.approach="SHELTERED ROUTE";
        v.text="Beside the winding, a cabinet opens towards the uncharged floor. Inside is a folded wrap, cut from cloth once placed between things that must not touch.\n\n"+juce::String(owns(p,21)?"You recognise the insulation already in your pack. You mark the sheltered route without taking another wrap.":"You carry the Insulator Wrap back to camp. It belongs in your wrap slot before a charged expedition.");
    }
    if(site==2)
    {
        v.available=weaving||winding;bool skilled=weaving&&skill(0)>=15,patient=winding&&seconds>=2700;
        v.ready=skilled||(winding&&(packed(c,1)||packed(c,2)))||patient;
        if(!v.ready){v.required=1;v.text="Living roots cross the old copper roads beneath the broken span. Bring the Moss Cape as your wrap or the Root Token as your relic after tending the First Winding. 15 Weaving XP can read the connections; after 45 recorded minutes, a worn path also opens.";}
        else
        {
            v.approach=packed(c,1)?"MOSS CAPE":packed(c,2)?"ROOT TOKEN":skilled?"WEAVING":"WORN PATH";
            v.text="Beneath the crossing, roots run beside copper roads. Here and there a root takes the place of a missing trace. Neither seems to mind.\n\n"+juce::String(packed(c,1)?"You settle until the small inhabitants return. They cross a root, then a contact, then another root. You begin to see the road they have been using.":packed(c,2)?"The root through your token leans towards an old repair. You follow it beneath a contact and find the same living road on the other side.":skilled?"Several old breaks have already been joined. The repairs are growing.":"Patient footsteps have kept one narrow path open. Along it you see roots taking the place of the missing road.")+"\n\nA connection can remain alive while its material changes.";
        }
    }
    if(site==3)
    {
        v.available=channeling||winding;v.ready=packed(c,21);v.required=21;v.approach="INSULATOR WRAP";
        v.text=v.ready?"You draw the Insulator Wrap around your hands and shoulders. Past the broken rail, an old route divides. One branch feeds the winding. The other leads away, still warm.":"Pale dust hangs above the charged floor. There is no safe bare step beyond the broken rail. Bring the Insulator Wrap as your equipped wrap on another expedition. The Dry-Side Cabinet beside the First Winding is reachable from the uncharged side.";
        if(v.ready&&skill(1)>=15)v.text+="\n\nThe outward branch is not losing warmth. Something farther away is receiving it.";
    }
    if(site==4)
    {
        v.available=listening||winding;bool skilled=listening&&skill(2)>=15,patient=winding&&seconds>=3600;
        v.ready=skilled||(winding&&(packed(c,10)||packed(c,11)))||patient;
        if(!v.ready){v.required=10;v.text="Old paths run between hollow trunks where contacts once rose. Bring the Echo Stone or Root Glass as your relic after tending the First Winding. 15 Listening XP can hear the changing returns; after 60 recorded minutes, the old footpath also opens.";}
        else
        {
            v.approach=packed(c,10)?"ECHO STONE":packed(c,11)?"ROOT GLASS":skilled?"LISTENING":"OLD FOOTPATH";
            v.text="The trees stand where rows of contacts once rose. A sound passes from one hollow trunk to the next, changing very little.\n\n"+juce::String(packed(c,10)?"The Echo Stone keeps a response while the next travels through the orchard. Between them, a small part has changed.":packed(c,11)?"Beneath the growth, Root Glass reveals contacts still joining the hollow trunks. Their surfaces carry marks like the first winding.":"Most of the sound is returning. One small part is being added each time. You cannot yet tell whether it is a message or a name.");
        }
    }
    if(site==5)
    {
        v.available=winding&&insights>=1;v.ready=insights>=2||(insights>=1&&packed(c,26));
        if(!v.ready){v.required=26;v.text="One turn of the keeper does not meet the next. You recognise part of the pattern, but not why it remains open. Learn from two of the Gardens, Charged Ruins and Memory Orchard, or bring the Keeper Seal as your relic after understanding one branch.";}
        else
        {
            v.approach=packed(c,26)?"KEEPER SEAL":known(p,"memory_orchard")?"WHAT IS ADDED":known(p,"charged_ruins")?"OUTWARD WARMTH":"LIVING CONNECTION";
            v.text="One turn of the keeper does not meet the next. The gap is clean and unbroken. Nothing hangs loose here.\n\n"+juce::String(packed(c,26)?"The winding recognises the mark on your Keeper Seal. It leaves the opening as it is and lets you sit beside it.":known(p,"memory_orchard")?"The keeper repeats an old pattern. This time, a small answer arrives from beyond the gap.":"Warmth leaves through one end of the gap. From far away, a smaller warmth returns through the other.")+"\n\nThe open turn is making room for an answer. You leave it open.";
        }
    }
    if(site==6)
    {
        v.available=known(p,"charged_ruins")&&seconds>=7200&&c.region==1;v.ready=packed(c,6);v.required=6;v.approach="WAXED WRAP";
        if(v.ready)v.text="Fine ceramic dust falls from the towers. Under the dry shelter, a small cup rings before each fall.\n\nDust slides from your waxed seams. Beneath the drains, you find little cups arranged to catch the fall. Each rings at a different point in the interval.";
        else
        {
            auto shelter=p["narrative"]["rainShelter"];bool cache=numeric(shelter)&&seconds-(double)shelter>=600&&!owns(p,6);
            if(cache){v.grant=6;v.text="You return to the dry shelter. The little cup rings before the ceramic dust begins. An accessible cache holds a Waxed Wrap. You take it back to camp; equip it as your wrap before exploring the drains on another expedition.";}
            else v.text="From the dry shelter you watch ceramic dust fall between the towers. A Waxed Wrap could shelter the route beneath the drains. Bring it as your wrap. If you have not found one, ten more recorded minutes after this first sheltered visit will reveal a camp cache.";
        }
    }
    if(site==7)
    {
        auto at=p["narrative"]["choices"]["open_turn"]["seconds"];v.available=known(p,"open_turn")&&numeric(at)&&seconds-(double)at>=300;v.ready=true;v.approach="RETURN VISIT";
        v.text="You return along the keeper's outward path and notice your earlier marks from the far side. The silence has a shape you recognise. You leave another small mark without closing the gap. These are ways back, rather than a road that ends.";
    }
    if(site==8)
    {
        v.available=known(p,"open_turn");v.ready=skill(2)>=35||packed(c,10)||(seconds>=7200&&known(p,"quiet_return"));
        if(!v.ready){v.required=10;v.text="An unlit turning lies behind the road you thought you knew. Bring the Echo Stone as your relic, earn 35 Listening XP, or return along your earlier marks after two recorded hours. The path will remain here.";}
        else{v.approach=packed(c,10)?"ECHO STONE":skill(2)>=35?"LISTENING":"EARLIER MARKS";v.text="You find a turning behind the place where you expected the road to end. The marks underfoot are familiar, though you have never approached them from this side.\n\nThe path arrives beside the first winding. The reed is taller now. From here, you can see another small warmth beyond it.";}
    }
    return v;
}
}
bool grantItem(juce::var& p,juce::var& entry,int item,const juce::String& reason)
{
    if(item<0||item>=itemCount||owns(p,item))return false;
    p["owned"].getArray()->add(item);p["counts"].getArray()->set(item,std::max(1,(int)p["counts"][item]));p["grades"].getArray()->set(item,std::max(1,(int)p["grades"][item]));
    auto grants=entry["grants"].isArray()?entry["grants"].clone():juce::var(juce::Array<juce::var>());auto grant=object();put(grant,"item",item);put(grant,"reason",reason);grants.getArray()->add(grant);put(entry,"grants",grants);return true;
}
void advance(juce::var& p,juce::var& entry,const Context& c,const Stats& stats)
{
    auto n=p["narrative"].clone();double credit=(double)n["chapterCarry"]+stats.seconds;
    if(credit+1e-6<300){put(n,"chapterCarry",credit);put(p,"narrative",n);return;}
    put(n,"chapterCarry",std::fmod(credit,300.));put(p,"narrative",n);
    // One authored event per completed take. Ready visits outrank already-known
    // obstacles; class changes the branch preference, not permanent access.
    int preferred=c.profession==0?2:c.profession==1?3:4;
    std::array<int,9> order {{0,1,5,8,7,6,preferred,preferred==2?3:2,preferred==4?3:4}};
    for(bool ready:{true,false})for(int index:order)
    {
        const auto& site=sites[(size_t)index];if(known(p,site.id))continue;auto v=evaluate(index,p,c);
        if(!v.available||v.ready!=ready)continue;
        bool hinted=(bool)p["narrative"]["hints"][site.id];
        if(!ready&&hinted&&v.grant<0)continue;
        auto finding=object();put(finding,"site",site.id);put(finding,"title",site.title);put(finding,"resolved",v.ready);put(finding,"text",v.text);put(finding,"approach",v.approach);if(v.required>=0)put(finding,"requiredItem",v.required);
        n=p["narrative"].clone();
        if(v.ready)
        {
            auto choices=n["choices"].clone(),result=object();put(result,"source",entry["id"]);put(result,"date",entry["date"]);put(result,"seconds",p["seconds"]);put(result,"text",v.text);put(result,"approach",v.approach);choices.getDynamicObject()->setProperty(site.id,result);put(n,"choices",choices);
        }
        else
        {
            auto hints=n["hints"].isObject()?n["hints"].clone():object();hints.getDynamicObject()->setProperty(site.id,true);put(n,"hints",hints);
            if(index==6&&!n.hasProperty("rainShelter"))put(n,"rainShelter",p["seconds"]);
        }
        put(p,"narrative",n);if(v.grant>=0)grantItem(p,entry,v.grant,site.title);put(entry,"finding",finding);
        if(index==8&&v.ready)
        {
            auto source=p["narrative"]["choices"]["first_winding"]["source"].toString();for(auto& old:*p["journal"].getArray())if(old["id"].toString()==source){put(old,"annotation","You understand the silence differently now. The keeper had been listening past you, along a path you had not yet found.");put(old,"read",false);}
        }
        return;
    }
}
bool validState(const juce::var& n)
{
    if(n.hasProperty("chapterCarry")&&(!numeric(n["chapterCarry"],300)||(double)n["chapterCarry"]>=300))return false;
    if(n.hasProperty("rainShelter")&&!numeric(n["rainShelter"]))return false;
    for(const auto& site:sites){auto result=n["choices"][site.id];if(!result.isVoid()&&(!result.isObject()||!result["source"].isString()||!result["text"].isString()||result["text"].toString().length()>4096||!numeric(result["seconds"])))return false;auto hint=n["hints"][site.id];if(!hint.isVoid()&&!hint.isBool())return false;}return true;
}
juce::Array<juce::var> itemLog(const juce::var& profile)
{
    juce::Array<juce::var> result;
    auto add=[&](const juce::var& entry,int item,int count,int low,int high,const juce::String& reason){if(item<0||item>=itemCount)return;auto event=object();put(event,"date",entry["date"]);put(event,"source",entry["id"]);put(event,"item",item);put(event,"count",count);put(event,"low",low);put(event,"high",high);put(event,"reason",reason);result.add(event);};
    for(int i=profile["journal"].size()-1;i>=0;--i)
    {
        auto entry=profile["journal"][i];std::array<int,itemCount> counts {},low {},high {};low.fill(1000000);
        if(entry["loot"].isArray())for(int k=0;k<entry["loot"].size();++k){int item=(int)entry["loot"][k];if(item<0||item>=itemCount)continue;int grade=std::max(1,(int)entry["grades"][k]);++counts[(size_t)item];low[(size_t)item]=std::min(low[(size_t)item],grade);high[(size_t)item]=std::max(high[(size_t)item],grade);}
        for(int item=0;item<itemCount;++item)if(counts[(size_t)item]>0)add(entry,item,counts[(size_t)item],low[(size_t)item],high[(size_t)item],"SALVAGE");
        juce::Array<int> granted;if(entry["grants"].isArray())for(auto grant:*entry["grants"].getArray()){int item=(int)grant["item"];if(granted.contains(item))continue;granted.add(item);add(entry,item,1,1,1,grant["reason"].toString());}
        auto camp=entry["finding"]["campItem"];if(camp.isInt()&&!granted.contains((int)camp))add(entry,(int)camp,1,1,1,"CAMP LEAD");
    }
    for(int item=0;item<3;++item)if(owns(profile,item))add({},item,1,1,1,"STARTING KIT / DATE NOT RECORDED");
    return result;
}
int latestNotice(const juce::var& profile)
{
    for(int i=profile["journal"].size()-1;i>=0;--i){auto entry=profile["journal"][i];if(entry["finding"]["site"].isString()&&!(bool)entry["read"]&&((bool)entry["finding"]["resolved"]||!profile["narrative"]["choices"].hasProperty(juce::Identifier(entry["finding"]["site"].toString()))))return i;}
    for(int i=profile["journal"].size()-1;i>=0;--i){auto f=profile["journal"][i]["finding"];if(!f.isObject()||(bool)f["resolved"])continue;juce::String key=f["site"].toString();if(key.isEmpty())key=content::routeIds[(size_t)juce::jlimit(0,2,(int)f["route"])];if(!profile["narrative"]["choices"].hasProperty(juce::Identifier(key)))return i;}return -1;
}
}
