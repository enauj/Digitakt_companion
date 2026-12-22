#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

namespace companion
{
inline bool isSync(const juce::MidiMessage& m)
{
    return m.isMidiClock()||m.isMidiStart()||m.isMidiContinue()||m.isMidiStop();
}

struct MidiPorts
{
    juce::StringArray inputs;
    juce::String syncInput,controlOut,clockOut;
    bool relay=false;
    int autoChannel=0,pageControlChannel=0,pageControlFirstCC=112;
    static void restorePageLearn(const juce::var& state,std::array<std::atomic<int>,8>& mapping)
    {
        const auto learned=state.getProperty("pageLearnedCC",{});
        const auto* addresses=learned.getArray();
        for(size_t i=0;i<mapping.size();++i)
        {
            const auto address=addresses&&i<(size_t)addresses->size()?(*addresses)[(int)i]:juce::var();
            const auto value=address.isInt()?(int)address:-1;
            mapping[i].store(juce::isPositiveAndBelow(value,16*128)&&value%128<120?value:-1);
        }
    }
    void enable(const juce::String& id,bool enabled)
    {
        if(id.isEmpty())return;
        if(enabled)inputs.addIfNotAlreadyThere(id);
        else inputs.removeString(id);
        if(!inputs.contains(syncInput))syncInput=inputs.isEmpty()?juce::String():inputs[0];
    }
    void read(const juce::var& state)
    {
        inputs.clear();syncInput.clear();
        if(auto* ids=state["midiInputs"].getArray())
        {
            for(const auto& id:*ids)if(id.isString())enable(id.toString(),true);
        }
        else enable(state["midiInput"].toString(),true);
        auto sync=state["syncInput"].toString();
        if(inputs.contains(sync))syncInput=sync;
        controlOut=state["midiOutput"].toString();
        clockOut=state.getProperty("clockOutput",controlOut).toString();
        relay=(bool)state["relayClock"];
        pageControlChannel=state["pageControlChannel"].isInt()?juce::jlimit(0,16,(int)state["pageControlChannel"]):0;
        pageControlFirstCC=state["pageControlFirstCC"].isInt()?juce::jlimit(0,112,(int)state["pageControlFirstCC"]):112;
        autoChannel=state["autoChannel"].isInt()&&juce::isPositiveAndBelow((int)state["autoChannel"],17)?(int)state["autoChannel"]:0;
    }
    void write(juce::DynamicObject& state) const
    {
        juce::Array<juce::var> ids;
        for(auto& id:inputs)ids.add(id);
        state.setProperty("midiInputs",ids);
        state.setProperty("midiInput",syncInput);
        state.setProperty("syncInput",syncInput);
        state.setProperty("midiOutput",controlOut);
        state.setProperty("clockOutput",clockOut);
        state.setProperty("relayClock",relay);
        state.setProperty("autoChannel",autoChannel);
        state.setProperty("pageControlChannel",pageControlChannel);
        state.setProperty("pageControlFirstCC",pageControlFirstCC);
    }
};

// One callback per enabled device. Only the chosen source supplies transport.
struct MidiFeed final : juce::MidiInputCallback
{
    explicit MidiFeed(juce::MidiInputCallback& target):sink(target){}
    std::atomic<bool> sync {false};
    void handleIncomingMidiMessage(juce::MidiInput* input,const juce::MidiMessage& msg) override
    {
        if(!isSync(msg)||sync.load())sink.handleIncomingMidiMessage(input,msg);
    }
    juce::MidiInputCallback& sink;
};

// Output handles are owned on the message thread. Publish both together under
// the processor callback lock. A shared physical port gets one ordered block.
template<class Port>
void sendMidi(Port* control,Port* clock,juce::MidiBuffer& data,const juce::MidiBuffer& timing,double rate)
{
    if(!control&&!clock)return;
    // JUCE's ScheduledEventThread compares timestamps against this exact counter.
    // On Windows the high-resolution QPC clock may differ from timeGetTime by seconds.
    if(timing.isEmpty()&&data.isEmpty())return;
    const auto now=static_cast<double>(juce::Time::getMillisecondCounter())+1.0;
    if(clock&&clock==control)data.addEvents(timing,0,-1,0);
    else if(clock&&!timing.isEmpty())clock->sendBlockOfMessages(timing,now,rate);
    if(control&&!data.isEmpty())control->sendBlockOfMessages(data,now,rate);
}
}
