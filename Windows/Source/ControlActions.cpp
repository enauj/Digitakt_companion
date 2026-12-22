#include "Processor.h"
#include "ParameterDisplay.h"

CompanionProcessor::ModulationDisplay CompanionProcessor::modulationDisplay(int destination,float base) const
{
    ModulationDisplay result {base};
    if(destination<0)return result;
    const auto t=track();
    const int fx=inserts::offset(destination);
    const bool bypass=fx>=0&&mixValues()[inserts::bypass(1+fx/4)]>.5f;
    float offset=0;
    for(int k=0;k<2;++k)
    {
        const auto& curve=k==0?modulation:modulation2;
        float amount=0;
        for(int r=0;r<8;++r)
            if(curve.targetTrack[r].load()==t&&curve.destination[r].load()==destination)
            {
                result.assigned|=1<<k;
                amount+=curve.amount[r].load();
            }
        float delta=curve.output.load()*amount;
        for(int i=0;i<ModulationCurve::lfoCount;++i)
            if(curve.lfos[i].engineTarget.load()==destination*4+t)
            {
                result.assigned|=1<<k;
                if(curve.lfos[i].enabled.load())delta+=curve.engineOutput[i].load();
            }
        if(bypass||!curve.enabled.load())continue;
        if(!std::isfinite(delta))continue;
        if(std::abs(delta)>.0001f)result.active|=1<<k;
        offset+=delta;
    }
    const float value=juce::jlimit(0.f,1.f,base+offset);
    result.value=destination<40?companion::knobPosition(destination,value):destination==48?juce::roundToInt(value*3)/3.f:value;
    return result;
}

float CompanionProcessor::effectiveControlValue(int slot,ModulationDisplay* display) const
{
    float base=track()==6?hardware.normalised(page.load(),slot):controlValue(slot);
    if(display)*display={base};
    if(isModTrack()&&page.load()==0&&slot<3){auto shape=currentModulation().snapshot(),effective=currentModulation().effectiveSnapshot();int selected=juce::jlimit(0,shape.count-1,currentModulation().selectedPoint.load()),id=shape.points[(size_t)selected].id;for(int i=0;i<effective.count;++i)if(effective.points[(size_t)i].id==id){auto p=effective.points[(size_t)i];return slot==0?(p.bend+1)*.5f:slot==1?p.x:p.y;}return base;}
    int destination=controlModulationDestination(track(),page.load(),slot);
    if(track()<4&&isPluginTrack()&&page.load()==1&&macroSlot[track()][slot].load()==0)
    {
        const int index=macroIndex[track()][slot].load();
        if(index>=0)destination=ModulationCurve::Lfo::sourceBase+index;
    }
    if(destination<0)return base;
    auto* parameter=controlParameter(slot);if(!parameter)return base;
    auto result=modulationDisplay(destination,parameter->getValue());
    if(display)*display=result;
    return result.value;
}

bool CompanionProcessor::canResetControl(int t,int p,int s) const
{
    if(!juce::isPositiveAndBelow(s,8)||!juce::isPositiveAndBelow(t,8))return false;
    if(t<4){auto* param=parameterFor(t,p,s);return param&&param->isAutomatable();}
    if(t==4||t==5)return companion::modui::control(p,s).valid();
    return t==7&&p==0&&s<6;
}
bool CompanionProcessor::resetControl(int t,int p,int s,int vertexId)
{
    if(!canResetControl(t,p,s))return false;
    if(t<4){auto* param=parameterFor(t,p,s);param->beginChangeGesture();if(isPluginTrack(t))setTrackControl(t,p,s,param->getDefaultValue(),false);else param->setValueNotifyingHost(param->getDefaultValue());param->endChangeGesture();return true;}
    if(t==7){if(s==4)monitorGain.store(1);else{auto* param=s<4?static_cast<juce::AudioProcessorParameter*>(trackMix[(size_t)s][3]):masterLevel;param->beginChangeGesture();param->setValueNotifyingHost(param->getDefaultValue());param->endChangeGesture();}return true;}
    auto& mod=t==4?modulation:modulation2;ModulationCurve defaults;if(t==5){defaults.channel.store(14);defaults.midiCC.store(21);}
    if(p==0){auto shape=mod.snapshot();if(vertexId<0)vertexId=shape.points[(size_t)juce::jlimit(0,shape.count-1,mod.selectedPoint.load())].id;bool present=false;for(int i=0;i<shape.count;++i)present|=shape.points[(size_t)i].id==vertexId;if(!present)return false;int dimension=s==0?2:s-1;float value=dimension==0?.5f:dimension==2?.5f:0.f;auto original=defaults.snapshot();for(int i=0;i<original.count;++i)if(original.points[(size_t)i].id==vertexId){auto pt=original.points[(size_t)i];value=dimension==0?pt.x:dimension==1?pt.y:(pt.bend+1)*.5f;}mod.setVertexControl(vertexId,dimension,value);}
    else companion::modui::set(mod,p,s,companion::modui::value(defaults,p,s));
    return true;
}
int CompanionProcessor::controlModulationDestination(int t,int p,int s) const
{
    if(!juce::isPositiveAndBelow(t,4)||!juce::isPositiveAndBelow(s,8)||!juce::isPositiveAndBelow(p,pageCount(t)))return -1;
    if(isVoicePage(t,p))return s==1?49:-1;
    if(isFilterDetailPage(t,p))return s==0?48:-1;
    if(!isPluginTrack(t)&&p<3)return companion::parameterIndex(engine(t),p,s);
    if(!hostingEnabled)return -1;
    int rackSlot=fxFirst(t,p)?fxFirst(t,p)+s/4:isPluginTrack(t)&&p==1?macroSlot[(size_t)t][(size_t)s].load():-1;
    if(rackSlot<=0||rackSlot>inserts::count)return -1;
    int index=fxFirst(t,p)?rackForTrack(t).fxIndex(rackSlot,s%4):macroIndex[(size_t)t][(size_t)s].load();
    auto plugin=rackForTrack(t).instance(rackSlot);
    if(index<0||!plugin||index>=plugin->getParameters().size()||!plugin->getParameters()[index]->isAutomatable())return -1;
    for(int k=0;k<4;++k)if(rackForTrack(t).fxIndex(rackSlot,k)==index)return inserts::destination(rackSlot,k);
    return -1;
}
int CompanionProcessor::controlModulationRoute(int t,int p,int s,int curve) const
{
    int d=controlModulationDestination(t,p,s);if(d<0||curve<0||curve>1)return -1;const auto& mod=curve==0?modulation:modulation2;
    for(int r=0;r<8;++r)if(mod.targetTrack[(size_t)r].load()==t&&mod.destination[(size_t)r].load()==d)return r;return -1;
}
int CompanionProcessor::addControlModulation(int t,int p,int s,int curve)
{
    int d=controlModulationDestination(t,p,s);if(d<0||curve<0||curve>1)return -1;int existing=controlModulationRoute(t,p,s,curve);if(existing>=0)return existing;auto& mod=curve==0?modulation:modulation2;
    for(int r=0;r<8;++r)if(mod.destination[(size_t)r].load()<0){mod.targetTrack[(size_t)r].store(t);mod.amount[(size_t)r].store(.25f);mod.destination[(size_t)r].store(d);return r;}return -1;
}
void CompanionProcessor::removeControlModulation(int t,int p,int s,int curve)
{
    int d=controlModulationDestination(t,p,s);if(d<0||curve<0||curve>1)return;auto& mod=curve==0?modulation:modulation2;
    for(int r=0;r<8;++r)if(mod.targetTrack[(size_t)r].load()==t&&mod.destination[(size_t)r].load()==d){mod.destination[(size_t)r].store(-1);mod.amount[(size_t)r].store(0);}
}
