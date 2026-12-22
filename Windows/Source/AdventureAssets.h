#pragma once
#include <juce_graphics/juce_graphics.h>

namespace copperwild::assets
{
// Embedded approved artwork, prepared lazily on the UI side. No audio calls.
inline constexpr int travellerWidth=24,travellerHeight=34;
const juce::Image& traveller(int frame=0,bool walking=false);
const juce::Image& background(int region);
const juce::Image& location(int place);
const juce::Image& icon();
}
