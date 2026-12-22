#pragma once
#include "AdventureRules.h"
#include <juce_core/juce_core.h>

namespace copperwild::story
{
// Reward-worker operations. Reading the log never changes progression.
bool grantItem(juce::var& profile,juce::var& entry,int item,const juce::String& reason);
void advance(juce::var& profile,juce::var& entry,const Context&,const Stats&);
bool validState(const juce::var& narrative);
juce::Array<juce::var> itemLog(const juce::var& profile);
int latestNotice(const juce::var& profile);
}
