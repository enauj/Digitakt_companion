#pragma once
#include <juce_core/juce_core.h>
#include <array>

namespace copperwild::locations
{
struct Place {const char* id;const char* title;int region;const char* discovery;const char* description;};
// The first three entries are region scenery. Later entries are discoveries
// within those regions, never additional destinations or progression gates.
inline constexpr std::array<Place,7> places {{
    {"ferrite","FERRITE RUINS",0,"","Old traces vanish beneath the growth."},
    {"fields","OSCILLATOR FIELDS",1,"","The waves stand where they last settled."},
    {"cathedral","FOLDED CATHEDRAL",2,"","An old fold holds its silence."},
    {"first_winding","THE FIRST WINDING",0,"first_winding","One small reed shelters within the coil."},
    {"underbus_gardens","THE UNDERBUS GARDENS",0,"underbus_gardens","Roots join what the copper no longer can."},
    {"memory_orchard","THE MEMORY ORCHARD",0,"memory_orchard","Each hollow trunk adds to the answer."},
    {"ceramic_rain","THE CERAMIC RAIN",1,"ceramic_rain","Small cups wait beneath the falling dust."}
}};
inline bool known(const juce::var& profile,int place)
{
    if(place<0||place>=(int)places.size())return false;
    const auto& p=places[(size_t)place];
    return p.discovery[0]=='\0'||profile["narrative"]["choices"][p.discovery].isObject();
}
inline juce::Array<int> available(const juce::var& profile,int region)
{
    juce::Array<int> result;
    for(int i=0;i<(int)places.size();++i)if(places[(size_t)i].region==region&&known(profile,i))result.add(i);
    return result;
}
inline int latest(const juce::var& profile,int region)
{
    int result=juce::jlimit(0,2,region);double seconds=-1;
    for(int i=3;i<(int)places.size();++i)if(places[(size_t)i].region==region&&known(profile,i))
    {
        double at=(double)profile["narrative"]["choices"][places[(size_t)i].discovery]["seconds"];
        if(at>=seconds){result=i;seconds=at;}
    }
    return result;
}
}
