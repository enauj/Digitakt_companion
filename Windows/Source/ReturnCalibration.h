#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <algorithm>
#include <array>

namespace companion
{
// The MIDI trigger and the dry return are timestamped on the audio callback's
// sample clock. The result includes dispatch, Digitakt response and input delay.
class ReturnCalibration
{
public:
    enum class State { idle, measuring, ready, noSignal, noisy, unstable };
    static constexpr int trials=5;
    static constexpr float limitMs=250;

    void start(double sampleRate,int midiChannel,int midiNote)
    {
        rate=sampleRate;
        channel=midiChannel;
        note=midiNote;
        count=position=0;
        baseline=0;
        onset=-1;
        result=0;
        state=State::measuring;
    }

    void cancel(juce::MidiBuffer& midi)
    {
        if(noteHeld)midi.addEvent(juce::MidiMessage::noteOff(channel,note),0);
        noteHeld=false;
        state=State::idle;
    }

    void process(const juce::AudioBuffer<float>& input,int frames,juce::MidiBuffer& midi)
    {
        if(state!=State::measuring)return;
        const int trigger=juce::roundToInt(.10*rate);
        const int off=juce::roundToInt(.20*rate);
        const int window=juce::roundToInt(limitMs*rate/1000);
        const int period=juce::roundToInt(.60*rate);
        auto* left=input.getReadPointer(0);
        auto* right=input.getReadPointer(1);
        for(int i=0;i<frames;++i,++position)
        {
            const float level=juce::jmax(std::abs(left[i]),std::abs(right[i]));
            if(position<trigger)
            {
                baseline=juce::jmax(level,baseline);
                continue;
            }
            if(position==trigger)
            {
                if(baseline>.02f){state=State::noisy;return;}
                midi.addEvent(juce::MidiMessage::noteOn(channel,note,(juce::uint8)100),i);
                noteHeld=true;
            }
            if(position==off)
            {
                midi.addEvent(juce::MidiMessage::noteOff(channel,note),i);
                noteHeld=false;
            }
            if(position>trigger&&position<=trigger+window&&onset<0&&level>juce::jmax(.008f,4*baseline))
                onset=position-trigger;
            if(position==trigger+window&&onset<0){state=State::noSignal;return;}
            if(position==period-1)
            {
                readings[(size_t)count++]=onset;
                if(count==trials)
                {
                    std::sort(readings.begin(),readings.end());
                    // Permit one outlier at either end of the five hits.
                    state=readings[3]-readings[1]>.010*rate?State::unstable:State::ready;
                    result=(float)(readings[2]*1000/rate);
                    return;
                }
                position=-1;
                baseline=0;
                onset=-1;
            }
        }
    }

    State state=State::idle;
    int count=0;
    float result=0;
    bool noteHeld=false;
    int channel=1,note=60;
private:
    std::array<int,trials> readings {};
    int position=0,onset=-1;
    float baseline=0;
    double rate=48000;
};
}
