#include "Processor.h"

EngineSettings CompanionProcessor::engineSettings(int track) const
{
    auto t=(size_t)track;EngineSettings s;for(int i=0;i<40;++i)s.parameters[(size_t)i]=trackSound[t][(size_t)i]->get();s.engine=engines[t]->getIndex();s.mono=mono[t]->get();s.glide=glide[t]->get();s.filterEnvSync=envelopeSync[t][0].load();s.ampEnvSync=envelopeSync[t][1].load();s.indexDecay=fmIndexDecay[t]->get();s.stages=filterStages[t]->getIndex()+1;return s;
}
PartSettings CompanionProcessor::partSettings() const
{
    PartSettings s;for(int t=0;t<4;++t)s.engines[(size_t)t]=engineSettings(t);s.curves[0]=modulation.settings();s.curves[1]=modulation2.settings();return s;
}
void CompanionProcessor::applyEngineSettings(int track,const EngineSettings& s)
{
    auto set=[](juce::AudioProcessorParameter* parameter,float value){parameter->setValue(value);};auto t=(size_t)track;for(int i=0;i<40;++i)set(trackSound[t][(size_t)i],s.parameters[(size_t)i]);
    set(engines[t],engines[t]->convertTo0to1(s.engine));set(mono[t],s.mono?1.f:0.f);set(glide[t],s.glide);set(fmIndexDecay[t],s.indexDecay);set(filterStages[t],(s.stages-1)/3.f);
    envelopeSync[t][0].store(s.filterEnvSync);envelopeSync[t][1].store(s.ampEnvSync);
    // Hold notes and insert tails across native engine changes. Loaded plugin
    // instances/source selection and MIDI receive channels belong to the project.
    lastEngines[t]=engine(track);partTransition[t]=true;
}
void CompanionProcessor::processParts()
{
    int next=parts->ready(beats.load(),playing.load(),clockActive.load());if(next<0)return;
    const juce::CriticalSection::ScopedTryLockType bank(parts->mutex),curve1(modulation.settingsMutex()),curve2(modulation2.settingsMutex());if(!bank.isLocked()||!curve1.isLocked()||!curve2.isLocked())return;
    modulation.flushQueuedControls();modulation2.flushQueuedControls();auto live=partSettings();auto& previous=parts->slots[(size_t)parts->current.load()];previous.settings=live;previous.used=true;
    auto& target=parts->slots[(size_t)next];if(!target.used){target.settings=live;target.used=true;}
    for(int t=0;t<4;++t){int old=trackPages[(size_t)t].load();bool filter=isFilterDetailPage(t,old),voice=isVoicePage(t,old),extra=fxFirst(t,old)==3,fm=isFmDetailPage(t,old),amp=isAmpDetailPage(t,old);applyEngineSettings(t,target.settings.engines[(size_t)t]);int mapped=amp&&!isPluginTrack(t)?ampDetailPage(t):fm?(engine(t)==2?fmDetailPage(t):0):extra?extraFxPage(t):filter?filterDetailPage(t):voice?(engine(t)==0?(hostingEnabled?4:3):0):old;trackPages[(size_t)t].store(juce::jlimit(0,pageCount(t)-1,mapped));}modulation.applySettings(target.settings.curves[0]);modulation2.applySettings(target.settings.curves[1]);
    const auto previousPart=parts->current.exchange(next);
    parts->pending.store(-1);
    page.store(trackPages[(size_t)track()].load());
    const auto serial=(parts->lastSwitch.load(std::memory_order_relaxed)>>8)+1;
    parts->lastSwitch.store((serial<<8)|(uint64_t)(previousPart<<4)|uint64_t(next),std::memory_order_release);
}
juce::var CompanionProcessor::enginePreset(int t,const juce::String& name) const
{
    if(!juce::isPositiveAndBelow(t,4))return {};const juce::ScopedLock lock(getCallbackLock());auto* o=new juce::DynamicObject();o->setProperty("schema","dtx-engine-preset");o->setProperty("version",1);o->setProperty("name",name.substring(0,64));o->setProperty("sound",engineSettings(t).save());return juce::var(o);
}
bool CompanionProcessor::loadEnginePreset(int t,const juce::var& v)
{
    if(!juce::isPositiveAndBelow(t,4)||!v.isObject()||v["schema"].toString()!="dtx-engine-preset"||!v["version"].isInt()||(int)v["version"]!=1||!v["name"].isString()||v["name"].toString().length()>64)return false;EngineSettings s;if(!EngineSettings::parse(v["sound"],s))return false;
    const juce::ScopedLock lock(getCallbackLock());pluginSources[(size_t)t].store(false);applyEngineSettings(t,s);trackPages[(size_t)t].store(0);if(track()==t)page.store(0);updateLatency();return true;
}
