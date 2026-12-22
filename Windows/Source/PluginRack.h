#pragma once
#include "ClapHost.h"
#include "InsertLayout.h"

class PluginRack
{
public:
    static constexpr int maximumDelay=192000;
    using Mix=std::array<float,12>;
    using Offsets=std::array<float,inserts::parameters>;
    struct ModulationActivity
    {
        std::array<Offsets,2> offsets; // Caller fills when collecting.
        std::array<bool,2> affected {};
    };
    PluginRack();
    ~PluginRack();
    std::vector<HostedDescriptor> discover(const juce::File&);
    juce::String load(int slot, const HostedDescriptor&, const juce::MemoryBlock* saved = nullptr);
    void remove(int slot);
    void prepare(double, int);
    void release();
    void panic();
    struct SourceOffsets
    {
        std::array<int,8> indices {};
        std::array<float,8> amounts {};
        int count=0;
        void add(int index,float offset)
        {
            for(int i=0;i<count;++i)if(indices[i]==index){amounts[i]+=offset;return;}
            if(count<8){indices[count]=index;amounts[count++]=offset;}
        }
    };
    int fxIndex(int slot,int knob) const;
    bool assignFx(int slot,int knob,int index);
    void process(juce::AudioBuffer<float>&, juce::MidiBuffer&, bool hostedSource, const Mix& mix, juce::AudioPlayHead*, const Offsets& fxOffsets = {},ModulationActivity* activity=nullptr,const SourceOffsets* source=nullptr,bool muteSource=false,int* processedLatency=nullptr);
    std::shared_ptr<juce::AudioProcessor> instance(int slot) const;
    // Buttons can check availability without polling the processing lock.
    bool loaded(int slot) const { return juce::isPositiveAndBelow(slot,inserts::slots) && (loadedSlots.load() & (1u << slot)) != 0; }
    juce::String name(int slot) const;
    juce::String parameterID(int slot, int index) const;
    bool control(int slot, int index, float value, bool realtime = false,bool mapped=false);
    int parameterIndex(int slot, const juce::String& id) const;
    juce::var save() const;
    juce::String restore(const juce::var&);
private:
    struct Latency final : juce::AudioProcessorListener
    {
        explicit Latency(std::shared_ptr<juce::AudioProcessor> processor);
        ~Latency() override;
        void audioProcessorParameterChanged(juce::AudioProcessor*,int,float) override {}
        void audioProcessorChanged(juce::AudioProcessor*,const ChangeDetails&) override;
        std::shared_ptr<juce::AudioProcessor> plugin;
        std::atomic<int> samples {0};
    };
    struct Slot
    {
        std::shared_ptr<juce::AudioProcessor> plugin;
        HostedDescriptor descriptor;
        std::array<int,4> knobs {0,1,2,3};
        std::array<juce::String,4> knobIds;
        juce::MemoryBlock missingState;
        juce::AudioBuffer<float> dry, delay;
        std::unique_ptr<Latency> latency;
        int delayPosition = 0,delayHistory=0;
        void prepare(double, int,bool insert);
    };
    mutable juce::CriticalSection mutex;
    std::atomic<unsigned> loadedSlots {0};
    std::array<Slot, inserts::slots> slots;
    juce::AudioPluginFormatManager formats;
    double sampleRate = 48000;
    int blockSize = 512;
};
