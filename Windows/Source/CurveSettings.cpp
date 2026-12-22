#include "ModulationCurve.h"

void ModulationCurve::flushQueuedControls(){const juce::ScopedLock lock(mutex);uint32_t pending=queuedMask.exchange(0);for(int i=0;i<24;++i)if(pending&(uint32_t(1)<<i))setVertexUnlocked(i/3,i%3,queuedVertices[(size_t)i].load());}

ModulationCurve::Settings ModulationCurve::settings() const
{
    const juce::ScopedLock lock(mutex);Settings s;s.shape=shape;
    s.speed=speed.load();s.depth=depth.load();s.multiplier=multiplier.load();s.enabled=enabled.load();s.loop=loop.load();s.sync=sync.load();s.bipolar=bipolar.load();s.reverse=reverse.load();s.midiEnabled=midiEnabled.load();
    s.channel=channel.load();s.midiCC=midiCC.load();s.midiChannel=midiChannel.load();s.midiMin=midiMin.load();s.midiMax=midiMax.load();
    for(int i=0;i<8;++i){s.destination[(size_t)i]=destination[(size_t)i].load();s.targetTrack[(size_t)i]=targetTrack[(size_t)i].load();s.amount[(size_t)i]=amount[(size_t)i].load();}
    for(int i=0;i<lfoCount;++i){auto& d=s.lfos[(size_t)i];auto& l=lfos[(size_t)i];d.speed=l.speed.load();d.amount=l.amount.load();d.phase=l.phaseOffset.load();d.smooth=l.smooth.load();d.multiplier=l.multiplier.load();d.engineAmount=l.engineAmount.load();d.engineTarget=l.engineTarget.load();d.target=l.target.load();d.wave=l.wave.load();d.trigger=l.trigger.load();d.sync=l.sync.load();d.enabled=l.enabled.load();}return s;
}
void ModulationCurve::applySettings(const Settings& s)
{
    // Caller can try-lock both curves before a part switch. Recursive ownership
    // makes these fixed-size copies non-blocking and allocation-free on audio.
    const juce::ScopedLock lock(mutex);shape=audioShape=s.shape;queuedMask.store(0);pointCount.store(shape.count);selectedPoint.store(juce::jlimit(0,shape.count-1,selectedPoint.load()));
    speed.store(s.speed);depth.store(s.depth);multiplier.store(s.multiplier);enabled.store(s.enabled);loop.store(s.loop);sync.store(s.sync);bipolar.store(s.bipolar);reverse.store(s.reverse);midiEnabled.store(s.midiEnabled);
    channel.store(s.channel);midiCC.store(s.midiCC);midiChannel.store(s.midiChannel);midiMin.store(s.midiMin);midiMax.store(s.midiMax);
    for(int i=0;i<8;++i){destination[(size_t)i].store(s.destination[(size_t)i]);targetTrack[(size_t)i].store(s.targetTrack[(size_t)i]);amount[(size_t)i].store(s.amount[(size_t)i]);}
    for(int i=0;i<lfoCount;++i){auto& d=s.lfos[(size_t)i];auto& l=lfos[(size_t)i];l.speed.store(d.speed);l.amount.store(d.amount);l.phaseOffset.store(d.phase);l.smooth.store(d.smooth);l.multiplier.store(d.multiplier);l.engineAmount.store(d.engineAmount);l.engineTarget.store(d.engineTarget);l.target.store(d.target);l.wave.store(d.wave);l.trigger.store(d.trigger);l.sync.store(d.sync);l.enabled.store(d.enabled);}restart();
}
