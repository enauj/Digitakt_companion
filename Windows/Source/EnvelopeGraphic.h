#pragma once
#include "ParameterDisplay.h"
#include <juce_graphics/juce_graphics.h>
#include <array>

namespace companion
{
// A/D/R each have an independent width range; the sustain hold fills the gap.
// Attack is anchored at the left and release at the right. No total-duration
// rescaling: editing decay cannot move or reshape attack/release. Widths show
// each control's position in its own range, not a common seconds axis. Real
// sustain holds indefinitely and release duration depends on its starting level.
struct EnvelopeGraphic
{
    std::array<juce::Point<float>,5> points;
    double attack=0,decay=0,sustain=0,release=0;
    static EnvelopeGraphic make(const std::array<float,4>& values,bool filter,juce::Rectangle<float> bounds)
    {
        EnvelopeGraphic result;int base=filter?12:16;
        result.attack=envelopeTime(base,values[0]);result.decay=envelopeTime(base+1,values[1]);result.sustain=juce::jlimit(0.f,1.f,values[2]);result.release=envelopeTime(base+3,values[3]);
        auto width=[&](float value){return bounds.getWidth()*.25f*(.12f+.88f*juce::jlimit(0.f,1.f,value));};
        float attackEnd=bounds.getX()+width(values[0]),decayEnd=attackEnd+width(values[1]),releaseStart=bounds.getRight()-width(values[3]);
        const std::array<float,5> positions={bounds.getX(),attackEnd,decayEnd,releaseStart,bounds.getRight()};
        const std::array<double,5> levels={0,1,result.sustain,result.sustain,0};
        for(size_t i=0;i<5;++i)result.points[i]={positions[i],bounds.getBottom()-(float)levels[i]*bounds.getHeight()};return result;
    }
};
}
