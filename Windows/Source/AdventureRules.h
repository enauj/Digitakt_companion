#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace copperwild
{
constexpr int rulesVersion=6;
struct Activity
{
    std::array<bool,2> curves {};
    std::array<bool,4> active {};
    std::array<int,4> engines {};
    bool midiChanged=false;
    bool eligible=true;
    int part=0;
};
struct Stats
{
    double seconds=0,bonusSeconds=0,midiSeconds=0;
    std::array<double,2> curveSeconds {};
    std::array<double,4> engineSeconds {},slotSeconds {};
    uint16_t parts=0;
};
struct Reward
{
    double xp=0;
    std::array<double,3> skills {};
    std::array<double,4> engines {},slots {};
};
// Audio-owned POD counters. No allocation, locking, atomics, file access or RNG.
class Telemetry
{
public:
    Stats stats;
    void reset(){stats={};release={};midiHold=0;recordedFrames=0;}
    void add(int frames,double rate,const Activity& a) noexcept
    {
        if(frames<=0||!std::isfinite(rate)||rate<=0)return;
        const double dt=frames/rate;recordedFrames+=(uint64_t)frames;stats.seconds=recordedFrames/rate;
        if(a.part>=0&&a.part<16)stats.parts|=(uint16_t)(1u<<a.part);
        if(a.midiChanged)midiHold=.20;
        double midi=std::min(dt,midiHold);midiHold=std::max(0.,midiHold-dt);stats.midiSeconds+=midi;
        int count=0;std::array<double,4> weights {};
        for(size_t t=0;t<4;++t){if(a.active[t])release[t]=.15;weights[t]=a.active[t]?dt:std::min(dt,release[t]);release[t]=std::max(0.,release[t]-dt);if(weights[t]>0)++count;}
        // Share engine/slot budgets rather than multiplying XP by track count.
        double active=0;
        for(size_t t=0;t<4;++t)if(weights[t]>0){double share=weights[t]/count;stats.slotSeconds[t]+=share;stats.engineSeconds[(size_t)std::max(0,std::min(3,a.engines[t]))]+=share;active+=share;}
        int curves=0;for(size_t k=0;k<2;++k)if(a.curves[k]){stats.curveSeconds[k]+=dt;++curves;}
        stats.bonusSeconds+=std::min(dt*.5,.25*(curves*dt+midi+active));
    }
private:
    std::array<double,4> release {};
    double midiHold=0;
    uint64_t recordedFrames=0; // Sample rate is fixed for a recorder take.
};
inline bool valid(const Stats& s)
{
    auto within=[&](double v){return std::isfinite(v)&&v>=0&&v<=s.seconds+1e-6;};
    if(!std::isfinite(s.seconds)||s.seconds<0||s.seconds>366.*86400||!within(s.bonusSeconds)||s.bonusSeconds>s.seconds*.5+1e-6||!within(s.midiSeconds))return false;
    for(auto v:s.curveSeconds)if(!within(v))return false;
    double engines=0,slots=0;for(auto v:s.engineSeconds){if(!within(v))return false;engines+=v;}for(auto v:s.slotSeconds){if(!within(v))return false;slots+=v;}
    return engines<=s.seconds+1e-6&&slots<=s.seconds+1e-6;
}
inline Reward reward(const Stats& s,int version=rulesVersion)
{
    Reward r;if(!valid(s))return r;
    double pace=version<3?1.:5.;r.xp=(s.seconds+s.bonusSeconds)/(6.*pace);
    r.skills={s.curveSeconds[0]/(12.*pace),s.curveSeconds[1]/(12.*pace),s.midiSeconds/(12.*pace)};
    for(size_t i=0;i<4;++i){r.engines[i]=s.engineSeconds[i]/(12.*pace);r.slots[i]=s.slotSeconds[i]/(30.*pace);}return r;
}
inline int level(double xp)
{
    if(!std::isfinite(xp)||xp<=0)return 1;
    // First advance costs 10 XP (five quiet minutes); each later cost grows by 25.
    // n advances cost 10*n + 12.5*n*(n-1). Existing XP is never removed.
    return 1+(int)std::min(1000000.,std::floor((2.5+std::sqrt(6.25+50*xp))/25.));
}
struct Item {const char* id;const char* name;int slot,power;};
// Persisted ordinals: keep this order stable; append new content, never reorder.
inline constexpr std::array<Item,30> items {{
    {"twigblade","TWIG BLADE",0,1},{"mosscoat","MOSS CAPE",1,1},{"seedcharm","ROOT TOKEN",2,1},
    {"copperblade","COPPER PROBE",0,3},{"coilbow","SPOOL HOOK",0,4},{"ferritestaff","FERRITE LANTERN",0,5},
    {"barkmail","WAXED WRAP",1,3},{"coilplate","COIL MANTLE",1,4},{"ruincloak","RUIN COAT",1,5},
    {"clockseed","CLOCK SEED",2,3},{"echostone","ECHO STONE",2,4},{"rootglass","ROOT GLASS",2,5},
    {"needle","LOOM NEEDLE",0,3},{"siphon","EMBER SIPHON",0,4},{"tuningfork","SPLIT TUNER",0,5},
    {"surveyrod","SURVEY ROD",0,4},{"wicktool","WICKLIGHT",0,3},{"splicer","TRACE SPLICER",0,5},
    {"oilskin","SILT OILSKIN",1,3},{"buscloak","BUS CLOAK",1,4},{"reedcoat","REED COAT",1,3},
    {"insulator","INSULATOR WRAP",1,5},{"veil","DUST VEIL",1,4},{"threadcoat","THREAD COAT",1,5},
    {"brokenbeat","BROKEN BEAT",2,3},{"mossdiode","MOSS DIODE",2,4},{"keeperseal","KEEPER SEAL",2,5},
    {"loopknot","LOOP KNOT",2,4},{"silentreed","SILENT REED",2,3},{"phaselens","PHASE LENS",2,5}
}};
constexpr int itemCount=(int)items.size();
inline int lootIndex(uint64_t seed,uint64_t opportunity,int version=rulesVersion)
{
    uint64_t x=seed+0x9e3779b97f4a7c15ULL*(opportunity+1);x=(x^(x>>30))*0xbf58476d1ce4e5b9ULL;x=(x^(x>>27))*0x94d049bb133111ebULL;x^=x>>31;
    return 3+(int)(x%(version<3?9:(uint64_t)(itemCount-3)));
}
inline double lootInterval(int64_t roll,int version=rulesVersion)
{
    if(version<4||roll>=4)return 1800.;
    constexpr double opening[]={120.,180.,300.,600.};return opening[std::max<int64_t>(0,roll)];
}
struct Salvage {int64_t rolls=0;double carry=0;};
inline Salvage salvage(double carry,int64_t roll,int version=rulesVersion)
{
    Salvage result;result.carry=std::max(0.,carry);
    // Only the first four intervals vary; process the steady tail in one step.
    while(version>=4&&roll<4&&result.carry+1e-6>=lootInterval(roll,version)){result.carry=std::max(0.,result.carry-lootInterval(roll,version));++roll;++result.rolls;}
    if(version<4||roll>=4){auto tail=(int64_t)std::floor((result.carry+1e-6)/1800.);result.rolls+=tail;result.carry=std::max(0.,result.carry-tail*1800.);}
    return result;
}
inline int lootGrade(uint64_t opportunity){return 1+(int)std::floor(std::log2(1.+opportunity/4.));}
inline int itemPower(int item,int grade){return (int)std::floor(items[(size_t)item].power*(1.+.2*std::log2((double)std::max(1,grade))));}
inline int skillRank(double xp){return 1+(int)std::floor(std::log2(1.+std::max(0.,xp)/5.));}

struct Profession {const char* id;const char* name;const char* ability;};
inline constexpr std::array<Profession,3> professions {{{"weaving","WEAVING","TRACE MENDER"},{"channeling","CHANNELING","COIL LISTENER"},{"listening","LISTENING","PULSE SEEKER"}}};
struct Region {const char* id;const char* name;double unlockSeconds;std::array<const char*,3> creatures;};
inline constexpr std::array<Region,3> regions {{
    {"ferrite","FERRITE RUINS",0,{"COPPER CRAWLER","COIL WISP","COILKEEPER"}},
    {"fields","OSCILLATOR FIELDS",7200,{"TRACE MOTH","BRASS STRIDER","ROOT COLOSSUS"}},
    {"cathedral","FOLDED CATHEDRAL",28800,{"ECHO BAT","BELL SENTINEL","FOLDED WARDEN"}}
}};
struct Context {int profession=0,region=0,equipmentPower=3;std::array<int,3> kit {{-1,-1,-1}};};
inline bool validContext(const Context& c){if(c.profession<0||c.profession>=3||c.region<0||c.region>=3||c.equipmentPower<0||c.equipmentPower>3000)return false;
    bool legacy=c.kit==std::array<int,3>{{-1,-1,-1}};if(legacy)return true;
    for(int slot=0;slot<3;++slot){int item=c.kit[(size_t)slot];if(item<0||item>=itemCount||items[(size_t)item].slot!=slot)return false;}return true;}
inline int unlockedRegions(double seconds,int preserved=1){return std::max(preserved,seconds+1e-6>=28800?3:seconds+1e-6>=7200?2:1);}
inline double depthDistance(double n){return 300.*n+18.*n*(n-1.);}
struct Encounter {int creature=0;double hp=40,remaining=40;int64_t defeated=0,bosses=0;};
inline Encounter encounter(double progress)
{
    progress=std::isfinite(progress)?std::max(0.,progress):0.;Encounter e;double n=std::floor(2.*progress/(282.+std::sqrt(282.*282.+72.*progress))+1e-10);double p=std::max(0.,progress-depthDistance(n)),scale=1.+.12*n;
    e.bosses=(int64_t)std::min(n,1.e12);e.creature=p+1e-8>=100.*scale?2:p+1e-8>=40.*scale?1:0;e.hp=(e.creature==0?40:e.creature==1?60:200)*scale;
    e.remaining=std::max(0.,e.hp-(p-(e.creature==0?0:e.creature==1?40:100)*scale));e.defeated=e.bosses*3+e.creature;return e;
}
// Average of min(state, cap) over a linear gain. Integrating progression rather
// than rounding a level at take end keeps whole/split-take combat equivalent.
inline double meanCapped(double before,double gain,double cap)
{
    before=std::max(0.,before);gain=std::max(0.,gain);if(gain<=1e-12)return std::min(before,cap);if(before>=cap)return cap;
    double span=std::min(gain,cap-before);return (before*span+span*span*.5+cap*(gain-span))/gain;
}
inline double affinity(int profession,const std::array<double,3>& skills,const std::array<double,4>& engines,const std::array<double,4>& slots)
{
    if(profession==1)return skills[1]+engines[1]+engines[2];
    if(profession==2)return skills[2]+engines[0]+slots[0]+slots[1]+slots[2]+slots[3];
    return skills[0]+engines[0]+.5*(skills[1]+skills[2]);
}
inline double combatProgress(const Context& c,const Stats& stats,double xpBefore,const std::array<double,3>& skillsBefore,const std::array<double,4>& enginesBefore,const std::array<double,4>& slotsBefore)
{
    if(!validContext(c)||!valid(stats))return 0;auto r=reward(stats);
    double base=8.+c.equipmentPower*.5;
    double strength=.0004*r.xp*meanCapped(xpBefore,r.xp,2000.);
    double gain=affinity(c.profession,r.skills,r.engines,r.slots);
    double training=.0008*gain*meanCapped(affinity(c.profession,skillsBefore,enginesBefore,slotsBefore),gain,1000.);
    return stats.seconds/60.*base+strength+training;
}
}
