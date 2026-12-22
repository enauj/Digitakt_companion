#pragma once
#include "ModulationCurve.h"
#include <cstring>
#include <limits>

struct EngineSettings
{
    std::array<float,40> parameters {};
    int engine=0,stages=1;bool mono=false;float glide=0,indexDecay=0;
    bool filterEnvSync=false,ampEnvSync=false;
    juce::var save() const;
    static bool parse(const juce::var&,EngineSettings&);
};
struct PartSettings
{
    std::array<EngineSettings,4> engines;std::array<ModulationCurve::Settings,2> curves;
    juce::var save() const;
    static bool parse(const juce::var&,PartSettings&);
};
class ProjectParts
{
public:
    enum Mode {immediate=0,aligned=1,afterBeats=2};
    std::atomic<int> current {0},pending {-1},mode {aligned},length {4},programChannel {16},programBase {0};
    std::atomic<double> dueBeat {0};
    // Low byte contains the two Part indices; upper bits identify each committed switch.
    std::atomic<uint64_t> lastSwitch {0};
    void request(int part,double beat=std::numeric_limits<double>::quiet_NaN()){if(!juce::isPositiveAndBelow(part,16))return;uint64_t bits;std::memcpy(&bits,&beat,sizeof(bits));requested.store((bits&~uint64_t(15))|(uint64_t)part);}
    bool acceptsProgram(int channel,int value) const {int base=programBase.load();return channel!=0&&channel==programChannel.load()&&value>=base&&value<base+16;}
    bool program(int channel,int value,double beat=std::numeric_limits<double>::quiet_NaN()){if(!acceptsProgram(channel,value))return false;request(value-programBase.load(),beat);return true;}
    int ready(double beat,bool playing,bool available);
    int target() const
    {
        const auto command=requested.load();
        if(command!=UINT64_MAX)return (int)(command&15);
        const int queued=pending.load();
        return queued>=0?queued:current.load();
    }
    bool used(int part) const {const juce::ScopedLock lock(mutex);return slots[(size_t)part].used;}
    static constexpr int maxNameLength=32;
    juce::String name(int part) const;
    void rename(int part, const juce::String& name);
    void reset();
    juce::var save(const PartSettings& live) const;
    bool restore(const juce::var&);
    // No disk, strings or JSON on the audio path. The processor try-locks this
    // bank and both curves before capturing and applying a complete part.
    struct Slot {PartSettings settings;bool used=false;};
    mutable juce::CriticalSection mutex;
    std::array<Slot,16> slots;
private:
    std::array<juce::String,16> names;
    std::atomic<uint64_t> requested {UINT64_MAX};double previousBeat=0;
};
