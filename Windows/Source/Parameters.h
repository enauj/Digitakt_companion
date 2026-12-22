#pragma once
#include <array>

namespace companion
{
inline constexpr int parameterCount = 40;
inline constexpr std::array<const char*, 40> names {
    "OSC 1 SHAPE", "OSC 2 SHAPE", "OSC 2 TUNE", "OSC MIX", "FM / XMOD", "WAVEFOLD", "FINE DETUNE", "HARD SYNC",
    "CUTOFF", "RESONANCE", "LP / BP / HP", "ENV AMOUNT", "FILTER ATTACK", "FILTER DECAY", "FILTER SUSTAIN", "FILTER RELEASE",
    "AMP ATTACK", "AMP DECAY", "AMP SUSTAIN", "AMP RELEASE", "LEVEL", "PAN", "VELOCITY", "DRIVE",
    "TUNE", "MODEL", "FOLD", "SWEEP", "METAL", "FEEDBACK", "COLOR", "TRANSIENT",
    "ALGORITHM", "RATIO A", "RATIO B", "FM INDEX", "DECAY", "FEEDBACK", "RATIO SHIFT", "BRIGHTNESS"
};
inline constexpr std::array<const char*, 3> engineNames { "DUAL OSC", "METALLIC", "FOUR-OP FM" };
 // Physical OSC positions map to legacy control slots. Fixed CC and state use the
 // legacy indices; page-following MIDI and the editor use the physical positions.
inline constexpr int oscControlSlot(int engine,int position)
{
    constexpr int layout[3][8]={
        {0,1,2,6,3,4,5,7},
        {1,0,3,7,4,6,2,5},
        {0,1,2,6,3,5,4,7}
    };
    return layout[engine][position];
}

inline int parameterIndex(int engine, int page, int slot)
{
    return page == 0 ? (engine == 0 ? slot : (engine == 1 ? 24 : 32) + slot) : page == 1 ? 8 + (slot + 4) % 8 : page * 8 + slot;
}
}
