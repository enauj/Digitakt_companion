#pragma once
#include "ModulationCurve.h"
#include "MidiMap.h"

// Presentation pages map to the original function banks. MIDI stays independent
// of knob position and page navigation, including pre-0.10 parameter locks.
namespace companion::modui
{
inline int lfoIndex(int page){return page==4?0:page==5?1:page==7?2:page==8?3:-1;}
inline int lfoPage(int index){return index<2?4+index:5+index;}
inline int section(int page){return lfoIndex(page)>=0?2:page<4?page/2:3;}
inline int sectionPages(int section){return section==2?4:section<2?2:1;}
inline int subpage(int page){return lfoIndex(page)>=0?lfoIndex(page):page<4?page%2:0;}
inline int sectionPage(int section,int sub){return section==2?lfoPage(sub):section==3?6:section*2+sub;}
struct Control {int bank=-1,slot=-1,syncBank=-1,syncSlot=-1;bool valid() const{return bank>=0;}bool multiplier() const{return syncBank>=0;}};
inline Control control(int page,int slot)
{
    if(!juce::isPositiveAndBelow(slot,8))return {};
    if(page==0)return slot<3?Control{0,slot+1}:Control{};
    if(page==1){static const Control controls[]={{0,0},{6,1,1,2},{1,0},{1,1},{1,3},{10,0}};return slot<6?controls[slot]:Control{};}
    if(page==2||page==3)return {page,slot};
    int lfo=lfoIndex(page);if(lfo>=0){int bank=lfo<2?4+lfo:6+lfo;switch(slot){case 0:return {bank,0};case 1:return lfo<2?Control{6,3+lfo*2,bank,5}:Control{bank,7,bank,5};case 2:return {bank,2};case 3:return {bank,3};case 5:return {bank,4};case 6:return lfo<2?Control{10,lfo+1}:Control{bank,6};case 7:return {bank,1};default:return {};}}
    return page==6&&slot<5?Control{7,slot}:Control{};
}
inline float value(const ModulationCurve& curve,int page,int slot)
{
    auto c=control(page,slot);if(!c.valid())return 0;float v=curve.controlValue(c.bank,c.slot);return c.multiplier()?(juce::roundToInt(v*14)+(curve.controlValue(c.syncBank,c.syncSlot)>.5f?15:0))/29.f:v;
}
inline void set(ModulationCurve& curve,int page,int slot,float value)
{
    if(!std::isfinite(value))return;auto c=control(page,slot);if(!c.valid())return;value=juce::jlimit(0.f,1.f,value);
    if(c.multiplier()){int choice=juce::roundToInt(value*29);curve.setControl(c.bank,c.slot,(choice%15)/14.f);curve.setControl(c.syncBank,c.syncSlot,choice>=15?1.f:0.f);}
    else {curve.setControl(c.bank,c.slot,value);if(lfoIndex(page)>=0&&slot==7)curve.lfos[(size_t)lfoIndex(page)].enabled.store(true);}
}
inline juce::String name(const ModulationCurve& curve,int page,int slot)
{
    auto c=control(page,slot);if(!c.valid())return {};
    if(page==0){static const char* labels[]={"BEND","POINT X","POINT Y"};return labels[slot];}
    if(page==1){static const char* labels[]={"RATE","MULT","DEPTH","LOOP","BIPOLAR","DIRECTION"};return labels[slot];}
    if(lfoIndex(page)>=0){static const char* labels[]={"RATE","MULT","WAVE","VERTEX","ENGINE","PHASE","TRIGGER","AMOUNT"};return labels[slot];}
    return curve.controlName(c.bank,c.slot);
}
inline juce::String text(const ModulationCurve& curve,int page,int slot)
{
    auto c=control(page,slot);if(!c.valid())return {};
    if(c.multiplier())return juce::String(curve.controlValue(c.syncBank,c.syncSlot)>.5f?"BPM ":"FREE ")+curve.controlText(c.bank,c.slot);
    int lfo=lfoIndex(page);if(lfo>=0&&slot==7&&!curve.lfos[(size_t)lfo].enabled.load())return "OFF";
    return curve.controlText(c.bank,c.slot);
}
inline int cc(const ModulationCurve& curve,int page,int slot){auto c=control(page,slot);return c.valid()?curve.controlCC(c.bank,c.slot):-1;}
inline int extraCC(int page,int slot){auto c=control(page,slot);return c.multiplier()?midi::modCC(c.syncBank,c.syncSlot):-1;}
}
