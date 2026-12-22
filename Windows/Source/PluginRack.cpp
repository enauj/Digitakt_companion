#include "PluginRack.h"

namespace
{
juce::String stableParameterId(juce::AudioProcessorParameter* param,int index)
{
    if(auto* hosted=dynamic_cast<juce::HostedAudioProcessorParameter*>(param))return hosted->getParameterID();
    if(auto* identified=dynamic_cast<juce::AudioProcessorParameterWithID*>(param))return identified->paramID;
    return juce::String(index);
}
juce::File fxDefaultFile(const HostedDescriptor& descriptor)
{
    auto folder=juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("DigitaktCompanion");
    auto overridePath=juce::SystemStats::getEnvironmentVariable("DTX_FX_DEFAULTS",{});
    if(overridePath.isNotEmpty())folder=juce::File(overridePath);
    auto identity=descriptor.format+"|"+(descriptor.id.isEmpty()?descriptor.path:descriptor.id);
    return folder.getChildFile("FX Defaults").getChildFile(juce::String::toHexString(identity.hashCode64())+".json");
}
}
PluginRack::PluginRack() { formats.addFormat(std::make_unique<juce::VST3PluginFormat>()); }
PluginRack::~PluginRack() { release(); }
std::vector<HostedDescriptor> PluginRack::discover(const juce::File& file)
{
    if (file.hasFileExtension("clap")) return ClapProcessor::discover(file);
    std::vector<HostedDescriptor> result;
    for (auto* format : formats.getFormats())
    {
        juce::OwnedArray<juce::PluginDescription> found;
        format->findAllTypesForFile(found, file.getFullPathName());
        for (auto* d : found)
        {
            HostedDescriptor item; item.name = d->name; item.format = "VST3"; item.path = file.getFullPathName();
            item.id = d->createIdentifierString(); item.vst = *d; item.instrument = d->isInstrument; result.push_back(item);
        }
    }
    return result;
}
PluginRack::Latency::Latency(std::shared_ptr<juce::AudioProcessor> processor):plugin(std::move(processor))
{
    samples.store(juce::jlimit(0,maximumDelay,plugin->getLatencySamples()));
    plugin->addListener(this);
}
PluginRack::Latency::~Latency(){plugin->removeListener(this);}
void PluginRack::Latency::audioProcessorChanged(juce::AudioProcessor* processor,const ChangeDetails& details)
{
    if(details.latencyChanged)samples.store(juce::jlimit(0,maximumDelay,processor->getLatencySamples()));
}
void PluginRack::Slot::prepare(double rate, int frames,bool insert)
{
    if (!plugin) return;
    plugin->setRateAndBufferSizeDetails(rate, frames);
    plugin->prepareToPlay(rate, frames);
    if(!latency)latency=std::make_unique<Latency>(plugin);
    if(insert)
    {
        dry.setSize(2,frames);
        delay.setSize(2,maximumDelay+1);
        delay.clear();
    }
    delayPosition=delayHistory=0;
}
juce::String PluginRack::load(int slot, const HostedDescriptor& description, const juce::MemoryBlock* saved)
{
    if (!juce::isPositiveAndBelow(slot, inserts::slots)) return "Invalid slot";
    try
    {
        std::shared_ptr<juce::AudioProcessor> plugin;
        if (description.format == "CLAP") plugin = std::make_shared<ClapProcessor>(description);
        else if (description.format == "VST3")
        {
            juce::String error;
            plugin = formats.createPluginInstance(description.vst, sampleRate, blockSize, error);
            if (!plugin) return error.isEmpty() ? "VST3 could not be loaded" : error;
        }
        else return "Choose a VST3 or CLAP plugin";
        auto layout = plugin->getBusesLayout();
        for (int i = 1; i < layout.inputBuses.size(); ++i) layout.inputBuses.getReference(i) = juce::AudioChannelSet::disabled();
        for (int i = 1; i < layout.outputBuses.size(); ++i) layout.outputBuses.getReference(i) = juce::AudioChannelSet::disabled();
        if (!layout.outputBuses.isEmpty()) layout.outputBuses.getReference(0) = juce::AudioChannelSet::stereo();
        if (!layout.inputBuses.isEmpty()) layout.inputBuses.getReference(0) = description.instrument ? juce::AudioChannelSet::disabled() : juce::AudioChannelSet::stereo();
        plugin->setBusesLayout(layout);
        if (plugin->getTotalNumOutputChannels() > 2 || plugin->getTotalNumInputChannels() > 2 || plugin->getTotalNumOutputChannels() < 1)
            return "This preview hosts mono/stereo instruments and effects";
        if (slot > 0 && (description.instrument || plugin->getTotalNumInputChannels() == 0)) return "Choose an audio effect for FX slots";
        if (slot == 0 && !description.instrument && plugin->getTotalNumInputChannels() > 0) return "Choose an instrument for the source slot";
        if (saved && saved->getSize() > 0) plugin->setStateInformation(saved->getData(), (int)saved->getSize());
        Slot next; next.plugin = std::move(plugin); next.descriptor = description; next.prepare(sampleRate,blockSize,slot>0);
        if(slot>0&&!saved)
        {
            auto ids=juce::JSON::parse(fxDefaultFile(description));
            if(ids.isArray()&&ids.size()==4)for(int k=0;k<4;++k)
            {
                next.knobs[k]=-1;
                next.knobIds[k]=ids[k].toString();
                if(next.knobIds[k].isEmpty())continue;
                auto& params=next.plugin->getParameters();
                for(int i=0;i<params.size();++i)
                {
                    if(stableParameterId(params[i],i)==next.knobIds[k]){next.knobs[k]=i;break;}
                }
            }
        }
        const juce::ScopedLock lock(mutex);
        if (slots[(size_t)slot].plugin) slots[(size_t)slot].plugin->releaseResources();
        slots[(size_t)slot] = std::move(next);
        loadedSlots.fetch_or(1u << slot);
        return {};
    }
    catch (const std::exception& e) { return juce::String(e.what()); }
}
void PluginRack::remove(int slot)
{
    const juce::ScopedLock lock(mutex);
    if (!juce::isPositiveAndBelow(slot, inserts::slots)) return;
    auto& s = slots[(size_t)slot]; if (s.plugin) s.plugin->releaseResources(); s = Slot();
    loadedSlots.fetch_and(~(1u << slot));
}
void PluginRack::prepare(double rate, int frames)
{
    const juce::ScopedLock lock(mutex);
    sampleRate = rate; blockSize = juce::jmax(32, frames);
    for(size_t i=0;i<slots.size();++i)slots[i].prepare(rate,blockSize,i>0);
}
void PluginRack::release()
{
    const juce::ScopedLock lock(mutex);
    for (auto& s : slots) if (s.plugin) s.plugin->releaseResources();
}
void PluginRack::panic()
{
    const juce::CriticalSection::ScopedTryLockType lock(mutex);
    if (lock.isLocked()) for (auto& s : slots) if (s.plugin) s.plugin->reset();
}
void PluginRack::process(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi, bool hostedSource, const Mix& mix, juce::AudioPlayHead* playHead, const Offsets& fxOffsets,ModulationActivity* activity,const SourceOffsets* source,bool muteSource,int* processedLatency)
{
    const juce::CriticalSection::ScopedTryLockType lock(mutex);
    if(processedLatency)*processedLatency=0;
    if (!lock.isLocked()) { if(!processedLatency||hostedSource)buffer.clear(); return; }
    if (hostedSource)
    {
        buffer.clear();
        if (auto& p = slots[0].plugin)
        {
            if(processedLatency)*processedLatency=slots[0].latency->samples.load();
            std::array<juce::AudioProcessorParameter*,8> changed {};
            std::array<float,8> base {};
            if(source)for(int k=0;k<source->count;++k)
            {
                const int index=source->indices[k];
                if(!juce::isPositiveAndBelow(index,p->getParameters().size())||source->amounts[k]==0)continue;
                auto* param=p->getParameters()[index];
                if(!param->isAutomatable())continue;
                changed[k]=param;base[k]=param->getValue();
                param->setValue(juce::jlimit(0.f,1.f,base[k]+source->amounts[k]));
            }
            p->setPlayHead(playHead);p->processBlock(buffer,midi);
            for(int k=0;k<8;++k)if(changed[k])changed[k]->setValue(base[k]);
            if(p->getTotalNumOutputChannels()==1)buffer.copyFrom(1,0,buffer,0,0,buffer.getNumSamples());
        }
    }
    if(hostedSource&&muteSource)buffer.clear();
    buffer.applyGain(mix[0] * 1.5f);
    for (int i = 1; i < inserts::slots; ++i)
    {
        auto& s = slots[(size_t)i];
        if(!s.plugin)continue;
        if(mix[inserts::bypass(i)]>.5f||buffer.getNumSamples()>s.dry.getNumSamples())
        {
            s.delayHistory=0;
            continue;
        }
        const int delaySamples=s.latency->samples.load();
        if(processedLatency)*processedLatency=juce::jmin(maximumDelay,*processedLatency+delaySamples);
        const int capacity=s.delay.getNumSamples();
        for (int frame = 0; frame < buffer.getNumSamples(); ++frame)
        {
            const int read=(s.delayPosition+capacity-delaySamples)%capacity;
            for (int c = 0; c < 2; ++c)
            {
                s.delay.setSample(c,s.delayPosition,buffer.getSample(c,frame));
                s.dry.setSample(c,frame,s.delayHistory>=delaySamples?s.delay.getSample(c,read):0.f);
            }
            if(s.delayHistory<maximumDelay)++s.delayHistory;
            if(++s.delayPosition==capacity)s.delayPosition=0;
        }
        // Temporarily apply MSEG offsets to the same four parameters shown on each
        // FX row. Restore the base without emitting automation/gesture notifications.
        std::array<float,4> base {};std::array<juce::AudioProcessorParameter*,4> changed {};
        for(int k=0;k<4;++k)
        {
            if(!juce::isPositiveAndBelow(s.knobs[k],s.plugin->getParameters().size()))continue;
            auto* p=s.plugin->getParameters()[s.knobs[k]];float offset=fxOffsets[(size_t)(i-1)*4+(size_t)k];
            if(offset!=0&&p->isAutomatable())
            {
                base[(size_t)k]=p->getValue();changed[(size_t)k]=p;float effective=juce::jlimit(0.f,1.f,base[(size_t)k]+offset);p->setValue(effective);
                // Read the same base/effective values under the existing try-lock.
                // No extra plugin locks, parameter calls, or sound changes.
                if(activity&&mix[inserts::wet(i)]>0)for(int curve=0;curve<2;++curve)
                    if(std::abs(effective-juce::jlimit(0.f,1.f,base[(size_t)k]+offset-activity->offsets[(size_t)curve][(size_t)(i-1)*4+(size_t)k]))>1.f/127)activity->affected[(size_t)curve]=true;
            }
        }
        s.plugin->setPlayHead(playHead); s.plugin->processBlock(buffer, midi);
        for(int k=0;k<4;++k)if(changed[(size_t)k])changed[(size_t)k]->setValue(base[(size_t)k]);
        if(s.plugin->getTotalNumOutputChannels()==1)buffer.copyFrom(1,0,buffer,0,0,buffer.getNumSamples());
        float wet = mix[inserts::wet(i)];
        buffer.applyGain(wet);
        for (int c = 0; c < 2; ++c) buffer.addFrom(c, 0, s.dry, c, 0, buffer.getNumSamples(), 1.f - wet);
    }
    float pan = juce::jlimit(0.f, 1.f, mix[4]);
    buffer.applyGain(0, 0, buffer.getNumSamples(), mix[3] * juce::jmin(1.f, 2.f * (1.f - pan)));
    buffer.applyGain(1, 0, buffer.getNumSamples(), mix[3] * juce::jmin(1.f, 2.f * pan));
}
std::shared_ptr<juce::AudioProcessor> PluginRack::instance(int slot) const
{
    const juce::ScopedLock lock(mutex);
    return juce::isPositiveAndBelow(slot, inserts::slots) ? slots[(size_t)slot].plugin : nullptr;
}
juce::String PluginRack::name(int slot) const { const juce::ScopedLock lock(mutex); if(!juce::isPositiveAndBelow(slot,inserts::slots))return "EMPTY"; auto& s=slots[(size_t)slot]; return s.plugin?s.plugin->getName():s.descriptor.path.isNotEmpty()?"MISSING "+s.descriptor.name:"EMPTY"; }
juce::String PluginRack::parameterID(int slot, int index) const
{
    auto p = instance(slot); if (!p || !juce::isPositiveAndBelow(index, p->getParameters().size())) return {};
    return stableParameterId(p->getParameters()[index],index);
}
int PluginRack::fxIndex(int slot,int knob) const
{
    const juce::ScopedLock lock(mutex);
    return slot>0&&slot<inserts::slots&&juce::isPositiveAndBelow(knob,4)?slots[slot].knobs[knob]:-1;
}
bool PluginRack::assignFx(int slot,int knob,int index)
{
    juce::Array<juce::var> defaults;
    juce::File file;
    {
    const juce::ScopedLock lock(mutex);
    if(slot<=0||slot>=inserts::slots||!juce::isPositiveAndBelow(knob,4))return false;
    auto& s=slots[slot];
    if(!s.plugin||!juce::isPositiveAndBelow(index,s.plugin->getParameters().size())||!s.plugin->getParameters()[index]->isAutomatable())return false;
    for(int k=0;k<4;++k)if(k!=knob&&s.knobs[k]==index)
    {
        std::swap(s.knobs[k],s.knobs[knob]);std::swap(s.knobIds[k],s.knobIds[knob]);break;
    }
    s.knobs[knob]=index;s.knobIds[knob]=parameterID(slot,index);
    for(auto ix:s.knobs)defaults.add(parameterID(slot,ix));
    file=fxDefaultFile(s.descriptor);
    }
    return file.getParentDirectory().createDirectory().wasOk()&&file.replaceWithText(juce::JSON::toString(defaults));
}
bool PluginRack::control(int slot, int index, float value, bool realtime,bool mapped)
{
    if (realtime && !mutex.tryEnter()) return false;
    if (!realtime) mutex.enter();
    bool applied=false;
    if(mapped)index=slot>0&&slot<inserts::slots&&juce::isPositiveAndBelow(index,4)?slots[slot].knobs[index]:-1;
    if (juce::isPositiveAndBelow(slot, inserts::slots))
        if (auto& p = slots[(size_t)slot].plugin)
            if (juce::isPositiveAndBelow(index, p->getParameters().size())) { p->getParameters()[index]->setValueNotifyingHost(value);applied=true; }
    mutex.exit();
    return applied;
}
int PluginRack::parameterIndex(int slot, const juce::String& id) const
{
    auto p = instance(slot); if (!p) return -1;
    for (int i = 0; i < p->getParameters().size(); ++i) if (parameterID(slot, i) == id) return i;
    return -1;
}
juce::var PluginRack::save() const
{
    const juce::ScopedLock lock(mutex); juce::Array<juce::var> result;
    for(int slot=0;slot<inserts::slots;++slot)
    {
        const auto& s=slots[slot];
        if (!s.plugin && s.descriptor.path.isEmpty()) { result.add(juce::var()); continue; }
        auto state = s.descriptor.toJson(); juce::MemoryBlock data = s.missingState; if(s.plugin)s.plugin->getStateInformation(data);
        if(slot>0)
        {
            juce::Array<juce::var> ids;
            for(int k=0;k<4;++k)ids.add(s.plugin&&s.knobs[k]>=0?parameterID(slot,s.knobs[k]):s.knobIds[k]);
            state.getDynamicObject()->setProperty("fxKnobs",ids);
        }
        state.getDynamicObject()->setProperty("state", data.toBase64Encoding()); result.add(state);
    }
    return result;
}
juce::String PluginRack::restore(const juce::var& state)
{
    juce::String errors;
    if (auto* array = state.getArray()) if (array->size() == 3 || array->size() == inserts::slots)
        for (int i = 0; i < inserts::slots; ++i)
        {
            remove(i);
            if (i>=array->size()) continue;
            if (!(*array)[i].isObject()) continue;
            auto description = HostedDescriptor::fromJson((*array)[i]);
            juce::MemoryBlock data; data.fromBase64Encoding((*array)[i].getProperty("state", {}).toString());
            auto error = load(i, description, &data);
            auto ids=(*array)[i]["fxKnobs"];
            if(i>0&&ids.isArray()&&ids.size()==4)
            {
                const juce::ScopedLock lock(mutex);
                auto& s=slots[i];
                for(int k=0;k<4;++k)
                {
                    s.knobIds[k]=ids[k].toString();
                    s.knobs[k]=s.knobIds[k].isEmpty()?-1:parameterIndex(i,s.knobIds[k]);
                    for(int j=0;j<k;++j)if(s.knobs[j]==s.knobs[k])s.knobs[k]=-1;
                }
            }
            if (error.isNotEmpty()) { const juce::ScopedLock lock(mutex); slots[(size_t)i].descriptor=description; slots[(size_t)i].missingState=data; errors += description.name + ": " + error + "\n"; }
        }
    return errors;
}
