#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>

namespace companion::midi
{
// Audio-thread only. Each bit represents a sound slot, independent of its
// fixed receive channel. A key release must follow the original attack.
class AutoChannel
{
    using Buffers = std::array<juce::MidiBuffer,4>;
    std::array<int,128> notes {};
    int pedal=0, sustained=0, bent=0;

    static void send(Buffers& out,int tracks,const juce::MidiMessage& msg,int at)
    {
        for(int t=0;t<4;++t)if(tracks&(1<<t))out[t].addEvent(msg,at);
    }

public:
    int channel=0;

    void forget(int track)
    {
        const int keep=~(1<<track);
        for(auto& mask:notes)mask&=keep;
        sustained&=keep;
        bent&=keep;
    }

    void changeChannel(int next,Buffers& out)
    {
        // Release only Auto's keys and expression when disabling or reassigning it.
        for(int key=0;key<128;++key)if(notes[key])
            send(out,notes[key],juce::MidiMessage::noteOff(1,key),0);
        send(out,sustained,juce::MidiMessage::controllerEvent(1,64,0),0);
        send(out,bent,juce::MidiMessage::pitchWheel(1,8192),0);
        *this={};
        channel=next;
    }

    int targets(const juce::MidiMessage& msg,int selected,Buffers& out,int at)
    {
        const int current=1<<selected;
        if(msg.isNoteOn())
        {
            auto& owners=notes[msg.getNoteNumber()];
            // A repeated attack on another slot takes over the same key.
            if(owners&~current)send(out,owners,juce::MidiMessage::noteOff(1,msg.getNoteNumber()),at);
            owners=current;
            if(pedal>=64&&!(sustained&current))
            {
                send(out,current,juce::MidiMessage::controllerEvent(1,64,pedal),at);
                sustained|=current;
            }
        }
        else if(msg.isNoteOff())
        {
            auto& owners=notes[msg.getNoteNumber()];
            const int result=owners;
            owners=0;
            return result;
        }
        else if(msg.isAftertouch())
            return notes[msg.getNoteNumber()];
        else if(msg.isControllerOfType(64))
        {
            pedal=msg.getControllerValue();
            if(pedal>=64)sustained|=current;
            else
            {
                const int result=sustained;
                sustained=0;
                return result;
            }
        }
        else if(msg.isPitchWheel())
        {
            if(msg.getPitchWheelValue()!=8192)bent|=current;
            else
            {
                const int result=bent|current;
                bent=0;
                return result;
            }
        }
        else if(msg.isAllNotesOff()||msg.isAllSoundOff())
        {
            int result=current|sustained;
            for(auto& mask:notes){result|=mask;mask=0;}
            send(out,sustained,juce::MidiMessage::controllerEvent(1,64,0),at);
            sustained=pedal=0;
            return result;
        }
        return current;
    }
};
}
