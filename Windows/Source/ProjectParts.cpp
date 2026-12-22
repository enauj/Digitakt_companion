#include "ProjectParts.h"
namespace {
bool number(juce::var v,double lo,double hi){return (v.isInt()||v.isInt64()||v.isDouble())&&std::isfinite((double)v)&&(double)v>=lo&&(double)v<=hi;}
}
juce::var EngineSettings::save() const
{
    auto* o=new juce::DynamicObject();juce::Array<juce::var> p;for(float v:parameters)p.add(v);o->setProperty("parameters",p);o->setProperty("engine",engine);o->setProperty("stages",stages);o->setProperty("mono",mono);o->setProperty("glide",glide);o->setProperty("fmIndexDecay",indexDecay);o->setProperty("filterEnvSync",filterEnvSync);o->setProperty("ampEnvSync",ampEnvSync);return juce::var(o);
}
bool EngineSettings::parse(const juce::var& v,EngineSettings& s)
{
    if(!v.isObject()||!v["engine"].isInt()||!number(v["engine"],0,2)||!v["stages"].isInt()||!number(v["stages"],1,4)||!v["mono"].isBool()||!number(v["glide"],0,1))return false;
    if(v.hasProperty("fmIndexDecay")&&!number(v["fmIndexDecay"],0,1))return false;
    s.indexDecay=(float)(double)v.getProperty("fmIndexDecay",0.0);
    for(auto key:{"filterEnvSync","ampEnvSync"})if(v.hasProperty(key)&&!v[key].isBool())return false;
    s.filterEnvSync=(bool)v.getProperty("filterEnvSync",false);
    s.ampEnvSync=(bool)v.getProperty("ampEnvSync",false);
    auto p=v["parameters"];if(!p.isArray()||p.size()!=40)return false;for(auto x:*p.getArray())if(!number(x,0,1))return false;
    for(int i=0;i<40;++i)s.parameters[(size_t)i]=(float)(double)p[i];s.engine=(int)v["engine"];s.stages=(int)v["stages"];s.mono=(bool)v["mono"];s.glide=(float)(double)v["glide"];return true;
}
juce::var PartSettings::save() const
{
    auto* o=new juce::DynamicObject();juce::Array<juce::var> e,c;for(auto& s:engines)e.add(s.save());for(auto& s:curves){ModulationCurve m;m.applySettings(s);c.add(m.save());}o->setProperty("engines",e);o->setProperty("curves",c);return juce::var(o);
}
bool PartSettings::parse(const juce::var& v,PartSettings& s)
{
    auto e=v["engines"],c=v["curves"];if(!v.isObject()||!e.isArray()||e.size()!=4||!c.isArray()||c.size()!=2)return false;
    for(int i=0;i<4;++i)if(!EngineSettings::parse(e[i],s.engines[(size_t)i]))return false;ModulationCurve m;for(int i=0;i<2;++i){if(!m.restore(c[i]))return false;s.curves[(size_t)i]=m.settings();}return true;
}
juce::String ProjectParts::name(int part) const
{
    const juce::ScopedLock lock(mutex);
    return names[(size_t)part];
}
void ProjectParts::rename(int part, const juce::String& name)
{
    const juce::ScopedLock lock(mutex);
    names[(size_t)part]=name.replaceCharacters("\r\n\t","   ").trim().substring(0,maxNameLength).trimEnd();
}
void ProjectParts::reset(){const juce::ScopedLock lock(mutex);names={};for(auto& s:slots)s.used=false;current.store(0);pending.store(-1);requested.store(UINT64_MAX);mode.store(aligned);length.store(4);programChannel.store(16);programBase.store(0);dueBeat.store(0);previousBeat=0;}
int ProjectParts::ready(double beat,bool playing,bool available)
{
    uint64_t command=requested.exchange(UINT64_MAX);double n=juce::jlimit(1,64,length.load());
    bool fresh=command!=UINT64_MAX;
    if(fresh){int next=(int)(command&15);if(next==pending.load())fresh=false;else {command&=~uint64_t(15);double at;std::memcpy(&at,&command,sizeof(at));if(!std::isfinite(at)||at>beat+1.e-7)at=beat;pending.store(next==current.load()?-1:next);dueBeat.store(mode.load()==afterBeats?at+n:(std::floor((at+1.e-8)/n)+1)*n);}}
    if(!fresh&&pending.load()>=0&&beat+1.e-7<previousBeat)dueBeat.store(mode.load()==afterBeats?beat+n:(std::floor((beat+1.e-8)/n)+1)*n);previousBeat=beat;
    if(pending.load()<0)return -1;
    return mode.load()==immediate||!playing||!available||beat+1.e-7>=dueBeat.load()?pending.load():-1;
}
juce::var ProjectParts::save(const PartSettings& live) const
{
    const juce::ScopedLock lock(mutex);auto* o=new juce::DynamicObject();o->setProperty("version",1);o->setProperty("current",current.load());o->setProperty("mode",mode.load());o->setProperty("beats",length.load());o->setProperty("programChannel",programChannel.load());o->setProperty("programBase",programBase.load());juce::Array<juce::var> bank;for(int i=0;i<16;++i)bank.add(i==current.load()?live.save():slots[(size_t)i].used?slots[(size_t)i].settings.save():juce::var());o->setProperty("slots",bank);
    juce::Array<juce::var> savedNames;
    for(const auto& name:names)savedNames.add(name);
    o->setProperty("names",savedNames);
    return juce::var(o);
}
bool ProjectParts::restore(const juce::var& v)
{
    if(!v.isObject()||!v["version"].isInt()||(int)v["version"]!=1)return false;const char* keys[]={"current","mode","beats","programChannel","programBase"};int lo[]={0,0,1,0,0},hi[]={15,2,64,16,112};for(int i=0;i<5;++i)if(!v[keys[i]].isInt()||!number(v[keys[i]],lo[i],hi[i]))return false;
    auto array=v["slots"];if(!array.isArray()||array.size()!=16||array[(int)v["current"]].isVoid())return false;
    auto next=std::make_unique<std::array<Slot,16>>();for(int i=0;i<16;++i){auto& s=(*next)[(size_t)i];s.used=!array[i].isVoid();if(s.used&&!PartSettings::parse(array[i],s.settings))return false;}
    const auto savedNames=v["names"];
    if(!savedNames.isVoid())
    {
        if(!savedNames.isArray()||savedNames.size()!=16)return false;
        for(const auto& name:*savedNames.getArray())if(!name.isString())return false;
    }
    const juce::ScopedLock lock(mutex);
    names={};
    if(!savedNames.isVoid())for(int i=0;i<16;++i)rename(i,savedNames[i].toString());
    slots=*next;current.store((int)v["current"]);mode.store((int)v["mode"]);length.store((int)v["beats"]);programChannel.store((int)v["programChannel"]);programBase.store((int)v["programBase"]);pending.store(-1);requested.store(UINT64_MAX);dueBeat.store(0);previousBeat=0;return true;
}
