#include "Processor.h"
#include "MidiPorts.h"
#include "PixelEditor.h"
#include "AudioDSP.h"
#include "ParameterDisplay.h"

namespace
{
const char* parameterIds[]={"dual.shape1","dual.shape2","dual.tune2","dual.mix","dual.xmod","dual.fold","dual.fine","dual.sync","filter.cutoff","filter.resonance","filter.morph","filter.env","filter.attack","filter.decay","filter.sustain","filter.release","amp.attack","amp.decay","amp.sustain","amp.release","amp.level","amp.pan","amp.velocity","amp.drive","metal.tune","metal.model","metal.fold","metal.sweep","metal.metal","metal.feedback","metal.color","metal.transient","fm.algorithm","fm.ratioA","fm.ratioB","fm.index","fm.decay","fm.feedback","fm.shift","fm.brightness"};
const char* mixNames[]={"IN LEVEL","FX1 WET","FX2 WET","OUTPUT","PAN","FX1 BYPASS","FX2 BYPASS","MIDI CH"};
const char* mixIds[]={"rack.input","rack.fx1wet","rack.fx2wet","rack.output","rack.pan","rack.fx1bypass","rack.fx2bypass"};
bool number(const juce::var& v,double low,double high){return (v.isInt()||v.isInt64()||v.isDouble())&&std::isfinite((double)v)&&(double)v>=low&&(double)v<=high;}
}
CompanionProcessor::CompanionProcessor():AudioProcessor(BusesProperties().withInput("Digitakt return",juce::AudioChannelSet::stereo(),false).withOutput("Output",juce::AudioChannelSet::stereo(),true))
{
    for(int t=0;t<4;++t)
    {
        auto n=(size_t)t;envelopeSync[n][0].store(false);envelopeSync[n][1].store(false);synths[n]=synth_create();if(!synths[n]){for(auto s:synths)if(s)synth_destroy(s);throw std::bad_alloc();}
        auto prefix=t==0?juce::String():"track"+juce::String(t+1)+".";
        auto name="T"+juce::String(t+1)+" ";
        for(int i=0;i<40;++i){auto* p=new juce::AudioParameterFloat(juce::ParameterID(prefix+parameterIds[i],1),name+companion::names[(size_t)i],juce::NormalisableRange<float>(0,1),synth_get_parameter(synths[n],i),juce::AudioParameterFloatAttributes().withStringFromValueFunction([i](float v,int){return companion::parameterText(i,v);}));trackSound[n][(size_t)i]=p;addParameter(p);}
        engines[n]=new juce::AudioParameterChoice(juce::ParameterID(prefix+"engine",1),name+"Engine",{"Synth","Metallic","Four-op FM"},t<3?t:0);addParameter(engines[n]);
        float defaults[]={2.f/3.f,1,1,1,.5f,0,0};
        for(int i=0;i<7;++i){auto* p=new juce::AudioParameterFloat(juce::ParameterID(prefix+mixIds[i],1),name+mixNames[i],juce::NormalisableRange<float>(0,1),defaults[i]);trackMix[n][(size_t)i]=p;addParameter(p);}
        channels[n]=new juce::AudioParameterFloat(juce::ParameterID(prefix+"midi.channel",1),name+"MIDI channel",juce::NormalisableRange<float>(0,1),t/15.f);addParameter(channels[n]);
        trackPanic[n].store(false);pluginSources[n].store(false);trackPeaks[n].store(0);routed[n].ensureSize(65536);
        for(int i=0;i<8;++i){macroSlot[n][(size_t)i].store(0);macroIndex[n][(size_t)i].store(i);}
    }
    for(int i=0;i<8;++i){cc[(size_t)i].store(20+i);trackPages[(size_t)i].store(0);}
    // Append new automation parameters after all previous IDs/ordinals.
    for(int t=0;t<4;++t){auto prefix=t==0?juce::String():"track"+juce::String(t+1)+".";auto name="T"+juce::String(t+1)+" ";mono[(size_t)t]=new juce::AudioParameterBool(juce::ParameterID(prefix+"dual.mono",1),name+"MONO LEGATO",false);addParameter(mono[(size_t)t]);glide[(size_t)t]=new juce::AudioParameterFloat(juce::ParameterID(prefix+"dual.glide",1),name+"GLIDE TIME",juce::NormalisableRange<float>(0,1),0,juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v,int){return v<=0?juce::String("OFF"):companion::timeText(2*v*v);}));addParameter(glide[(size_t)t]);}
    masterLevel=new juce::AudioParameterFloat(juce::ParameterID("mixer.master",1),"Mixer master",juce::NormalisableRange<float>(0,1),1);addParameter(masterLevel);
    for(int t=0;t<4;++t){auto prefix=t==0?juce::String():"track"+juce::String(t+1)+".";filterStages[(size_t)t]=new juce::AudioParameterChoice(juce::ParameterID(prefix+"filter.slope",1),"T"+juce::String(t+1)+" FILTER SLOPE",{"12 DB/OCT","24 DB/OCT","36 DB/OCT","48 DB/OCT"},0);addParameter(filterStages[(size_t)t]);}
    for(int t=0;t<4;++t)
    {
        const auto prefix=t==0?juce::String():"track"+juce::String(t+1)+".";
        auto* decay=new juce::AudioParameterFloat(juce::ParameterID(prefix+"fm.indexDecay",1),
            "T"+juce::String(t+1)+" FM Index Decay",juce::NormalisableRange<float>(0,1),0,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float value,int)
                {return value<=0?juce::String("OFF"):companion::timeText(dtx_fm_index_decay_seconds(value));}));
        fmIndexDecay[(size_t)t]=decay;
        addParameter(decay);
    }
    for(int i=0;i<2;++i)monitorInputs[(size_t)i].store(i);for(int i=0;i<64;++i)physicalToActive[(size_t)i].store(i);
    modulation2.channel.store(14);modulation2.midiCC.store(21);clockOutput.ensureSize(4096);curveOutput.ensureSize(4096);returnMidi.ensureSize(4096);calibrationNoteOff.ensureSize(64);for(auto& m:curveRecord)m.ensureSize(4096);
    sound=trackSound[0];engineParameter=engines[0];for(int i=0;i<7;++i)mix[(size_t)i]=trackMix[0][(size_t)i];mix[7]=channels[0];
}
CompanionProcessor::~CompanionProcessor(){recorder.stop();for(auto s:synths)synth_destroy(s);}
void CompanionProcessor::prepareToPlay(double r,int frames)
{
    cancelReturnCalibration();
    activityMeters.reset();inputMeters.reset();autoRouting={};
    recorder.stop();rate=r;availableInputs.store(getTotalNumInputChannels());deviceAudio.setSize(juce::jmax(2,getTotalNumInputChannels()),juce::jmax(32,frames));masterSmooth.reset(r,.01);masterSmooth.setCurrentAndTargetValue(masterLevel->get());untilCurveCC=0;lastCurveValue={{-1,-1}};wasRecording=false;sampleCounter=0;transport.reset();inputAudio.setSize(2,juce::jmax(32,frames));inputDelay.setSize(2,maximumDelay+1);inputDelay.clear();inputDelayPosition=0;
    for(int t=0;t<4;++t){auto n=(size_t)t;synth_all_sounds_off(synths[n]);lastEngines[n]=-1;audio[n].setSize(2,juce::jmax(32,frames));alignment[n].setSize(2,maximumDelay+1);alignment[n].clear();delayPosition[n]=0;previousTrackSample[n]={};partCorrection[n]={};partRampRemaining[n]=0;partTransition[n]=false;if(hostingEnabled)synthRacks[n].prepare(r,frames);}
    if(hostingEnabled)returnRack.prepare(r,frames);
    modulation.restart();modulation2.restart();audioPrepared.store(true);
}
void CompanionProcessor::releaseResources(){audioPrepared.store(false);cancelReturnCalibration();activityMeters.reset();inputMeters.reset();recorder.stop();if(hostingEnabled){for(auto& r:synthRacks)r.release();returnRack.release();}}
juce::String CompanionProcessor::trackName(int t) const
{
    if(t==4)return "MOD CURVE 1";if(t==5)return "MOD CURVE 2";if(t==6)return "DT FX CTRL";if(t==7)return "MIX / REC";
    static const char* names[]={"SYNTH","METALLIC","FOUR-OP FM","PLUGIN HOST"};return names[engine(t)];
}
void CompanionProcessor::selectTrack(int t)
{
    if(!juce::isPositiveAndBelow(t,8))return;selectedTrack.store(t);if(t<4)lastSoundTrack.store(t);page.store(trackPages[(size_t)t].load());hardware.active.store(t==6);if(t==6)hardware.page.store(page.load());
}
int CompanionProcessor::pageCount(int t) const {if(t==7)return hostingEnabled?4:3;if(t==4||t==5)return 9;if(t==6)return 4;if(isPluginTrack(t))return 3;return ampDetailPage(t)+1;}
void CompanionProcessor::setPage(int p){p=juce::jlimit(0,pageCount(track())-1,p);page.store(p);trackPages[(size_t)track()].store(p);if(track()==6)hardware.page.store(p);}
void CompanionProcessor::setTrackEngine(int t,int e)
{
    if(!juce::isPositiveAndBelow(t,4)||e<0||e>(hostingEnabled?3:2))return;
    if(engine(t)==e)return;
    int old=engines[(size_t)t]->getIndex();
    for(auto* mod:{&modulation,&modulation2})for(int r=0;r<8;++r){int dest=mod->destination[(size_t)r].load();if(mod->targetTrack[(size_t)r].load()==t&&old<3&&e<3){int from=companion::parameterIndex(old,0,0);if(dest>=from&&dest<from+8)mod->destination[(size_t)r].store(companion::parameterIndex(e,0,dest-from));}}
    pluginSources[(size_t)t].store(e==3);if(e<3)engines[(size_t)t]->setValueNotifyingHost(engines[(size_t)t]->convertTo0to1(e));trackPages[(size_t)t].store(0);if(track()==t)page.store(0);trackPanic[(size_t)t].store(true);
}
void CompanionProcessor::setTrackChannel(int t,int c){if(!juce::isPositiveAndBelow(t,4))return;channels[(size_t)t]->setValueNotifyingHost((juce::jlimit(1,16,c)-1)/15.f);trackPanic[(size_t)t].store(true);}
void CompanionProcessor::setCC(int slot,int v)
{
    if(!juce::isPositiveAndBelow(slot,8))return;v=juce::jlimit(0,119,v);int old=cc[(size_t)slot].load();for(int i=0;i<8;++i)if(i!=slot&&cc[(size_t)i].load()==v)cc[(size_t)i].store(old);cc[(size_t)slot].store(v);
}
PluginRack::Mix CompanionProcessor::mixValues(int t) const
{
    auto n=(size_t)(t<0?soundTrack():juce::jlimit(0,3,t));
    PluginRack::Mix result;
    for(int i=0;i<7;++i)result[(size_t)i]=trackMix[n][(size_t)i]->get();
    result[7]=channels[n]->get();
    for(int slot=3;slot<=4;++slot)
    {
        result[inserts::wet(slot)]=extraMix[n][slot-3].wet.load();
        result[inserts::bypass(slot)]=extraMix[n][slot-3].bypass.load();
    }
    return result;
}
void CompanionProcessor::setFxBypass(int s,bool b)
{
    if(s<1||s>inserts::count)return;
    if(s<=2)trackMix[soundTrack()][inserts::bypass(s)]->setValueNotifyingHost(b?1.f:0.f);
    else extraMix[soundTrack()][s-3].bypass.store(b?1.f:0.f);
}
void CompanionProcessor::setFxWet(int s,float v)
{
    if(s<1||s>inserts::count||!std::isfinite(v))return;
    v=juce::jlimit(0.f,1.f,v);
    if(s<=2)trackMix[soundTrack()][inserts::wet(s)]->setValueNotifyingHost(v);
    else extraMix[soundTrack()][s-3].wet.store(v);
}
juce::AudioProcessorParameter* CompanionProcessor::parameterFor(int t,int p,int s) const
{
    if(!juce::isPositiveAndBelow(t,4)||!juce::isPositiveAndBelow(s,8)||!juce::isPositiveAndBelow(p,pageCount(t)))return nullptr;
    if(isFmDetailPage(t,p))return s==0?fmIndexDecay[(size_t)t]:nullptr;
    if(isVoicePage(t,p))return s==0?static_cast<juce::AudioProcessorParameter*>(mono[(size_t)t]):s==1?glide[(size_t)t]:nullptr;
    if(isFilterDetailPage(t,p))return s==0?filterStages[(size_t)t]:nullptr;
    if(!isPluginTrack(t)&&p<3)return trackSound[(size_t)t][(size_t)companion::parameterIndex(engine(t),p,s)];
    if(isPluginTrack(t)&&p==2)return s==7?channels[(size_t)t]:trackMix[(size_t)t][(size_t)s];
    if(isPluginTrack(t)&&p==0)return nullptr;
    int rs=fxFirst(t,p)?fxFirst(t,p)+s/4:macroSlot[(size_t)t][(size_t)s].load(),index=fxFirst(t,p)?rackForTrack(t).fxIndex(rs,s%4):macroIndex[(size_t)t][(size_t)s].load();auto plugin=rackForTrack(t).instance(rs);
    return plugin&&juce::isPositiveAndBelow(index,plugin->getParameters().size())?plugin->getParameters()[index]:nullptr;
}
juce::AudioProcessorParameter* CompanionProcessor::controlParameter(int s) const{if(track()==7&&page.load()==0)return s<4?trackMix[(size_t)s][3]:s==5?masterLevel:nullptr;return track()<4?parameterFor(track(),page.load(),s):nullptr;}
juce::String CompanionProcessor::controlName(int s) const
{
    if(isModTrack()&&companion::modui::lfoIndex(page.load())>=0&&s==4)return "ENGINE";
    if(track()==6)return HardwareMidi::label(page.load(),s);
    if(track()==7){if(page.load()==0)return s<4?"COMP "+juce::String(s+1):s==4?"DEV RETURN":s==5?"MASTER":"";if(page.load()==1)return "DT "+juce::String(s+1);return {};}
    if(isModTrack())return companion::modui::name(currentModulation(),page.load(),s);
    if(isFmDetailPage(track(),page.load()))return s==0?"INDEX DECAY":"";
    if(isVoicePage())return s==0?"MODE":s==1?"GLIDE":"";
    if(isFilterDetailPage())return s==0?"SLOPE":"";
    auto* p=controlParameter(s);if(!p)return fxFirst()?(currentRack().loaded(fxFirst()+s/4)?"NO PARAM":"FX"+juce::String(fxFirst()+s/4)+" EMPTY"):"UNASSIGNED";
    if(isPluginTrack()&&page.load()==2)return mixNames[s];return p->getName(32).toUpperCase().replace("T"+juce::String(soundTrack()+1)+" ","").replace("FILTER ","FLT ");
}
int CompanionProcessor::controlChannel() const {return track()<4?channel(track()):isModTrack()?currentModulation().channel.load():track()==7?mixerChannel.load():hardware.inputChannel.load();}
void CompanionProcessor::setControlChannel(int t,int ch){ch=juce::jlimit(1,16,ch);if(t<4)setTrackChannel(t,ch);else if(t==4)modulation.channel.store(ch);else if(t==5)modulation2.channel.store(ch);else if(t==6)hardware.inputChannel.store(ch);else if(t==7)mixerChannel.store(ch);}
int CompanionProcessor::controlCC(int s) const {if(isFmDetailPage(track(),page.load()))return -1;return track()==7?(page.load()==0?(s<6?16+s:-1):page.load()==1?24+s:-1):isVoicePage()?(s<2?70+s:-1):isFilterDetailPage()?(s==0?68:-1):fxFirst()==3?inserts::secondCC+s:track()<4?companion::midi::soundCC(engine(),page.load(),s):isModTrack()?companion::modui::cc(currentModulation(),page.load(),s):track()==6?companion::midi::hardwareCC(page.load(),s):-1;}
juce::String CompanionProcessor::modulationTargetName(int t,int d) const
{
    if(d<0)return "OFF";if(d<40)return companion::names[(size_t)d];if(d==48)return "FILTER SLOPE";if(d==49)return "GLIDE";if(inserts::offset(d)<0)return "INVALID";
    int s=inserts::offset(d);auto plugin=rackForTrack(t).instance(1+s/4);auto prefix="FX"+juce::String(1+s/4)+" ";int ix=rackForTrack(t).fxIndex(1+s/4,s%4);return plugin&&juce::isPositiveAndBelow(ix,plugin->getParameters().size())?prefix+plugin->getParameters()[ix]->getName(40).toUpperCase():prefix+"EMPTY";
}
juce::String CompanionProcessor::controlText(int s) const
{
    if(track()==7){if(page.load()==0)return s<4?companion::percentage(trackMix[(size_t)s][3]->get()):s==4?companion::percentage(monitorGain.load()):s==5?companion::percentage(masterLevel->get()):"";if(page.load()==1)return hardware.levelKnown[(size_t)s].load()?juce::String(hardware.levels[(size_t)s].load()):"--";return {};}
    if(isModTrack()&&companion::modui::lfoIndex(page.load())>=0&&s==4)
    {
        int id=currentModulation().lfos[companion::modui::lfoIndex(page.load())].engineTarget.load();
        if(id<0)return "OFF";
        int t=id%4,d=id/4;
        auto prefix="T"+juce::String(t+1)+" ";
        if(d<ModulationCurve::Lfo::sourceBase)return prefix+modulationTargetName(t,d);
        auto plugin=rackForTrack(t).instance(0);
        int index=d-ModulationCurve::Lfo::sourceBase;
        return prefix+(plugin&&index<plugin->getParameters().size()?plugin->getParameters()[index]->getName(40):juce::String("UNAVAILABLE"));
    }
    if(isModTrack()){if((page.load()==2||page.load()==3)&&s<4){int r=(page.load()-2)*4+s;return modulationTargetName(currentModulation().targetTrack[(size_t)r].load(),currentModulation().destination[(size_t)r].load());}return companion::modui::text(currentModulation(),page.load(),s);}
    auto* p=controlParameter(s);if(!p)return "--";if(isVoicePage()&&s==0)return mono[(size_t)track()]->get()?"MONO LEGATO":"POLY";
    if(!isPluginTrack()&&page.load()<3)
    {
        const int currentPage=page.load();
        const int index=companion::parameterIndex(engine(),currentPage,s);
        if(currentPage>0&&s<4&&s!=2&&envelopeSync[(size_t)track()][currentPage-1].load())
            return juce::String(dtx_envelope_beats(p->getValue()),3).trimCharactersAtEnd("0").trimCharactersAtEnd(".")+" BEAT";
        return companion::parameterText(index,p->getValue());
    }
    if(isPluginTrack()&&page.load()==2){if(s==7)return juce::String(channel());if(s==5||s==6)return p->getValue()>.5f?"ON":"OFF";if(s==4){float pan=p->getValue();return std::abs(pan-.5f)<.004f?"CENTER":juce::String(juce::roundToInt(std::abs(2*pan-1)*100))+(pan<.5f?" L":" R");}return companion::percentage(p->getValue()*(s==0?1.5f:1.f));}
    auto text=p->getText(p->getValue(),48);auto label=p->getLabel();return label.isEmpty()||text.endsWithIgnoreCase(label)?text:text+" "+label;
}
float CompanionProcessor::controlValue(int s) const{if(track()==7){if(page.load()==0)return s<4?trackMix[(size_t)s][3]->get():s==4?monitorGain.load()*.5f:s==5?masterLevel->get():0;if(page.load()==1)return hardware.levels[(size_t)s].load()/127.f;return 0;}if(isModTrack())return companion::modui::value(currentModulation(),page.load(),s);auto* p=controlParameter(s);if(!p)return 0;return track()<4&&!isPluginTrack()&&page.load()<3?companion::knobPosition(companion::parameterIndex(engine(),page.load(),s),p->getValue()):p->getValue();}
bool CompanionProcessor::controlEnabled(int s) const{return track()==7?(page.load()==0?s<6:page.load()==1?hostingEnabled:false):isModTrack()?((s==4&&companion::modui::lfoIndex(page.load())>=0)||companion::modui::control(page.load(),s).valid()):controlParameter(s)&&controlParameter(s)->isAutomatable();}
void CompanionProcessor::setTrackControl(int t,int p,int s,float v,bool realtime)
{
    if(!std::isfinite(v)||!juce::isPositiveAndBelow(s,8))return;v=juce::jlimit(0.f,1.f,v);
    if(isFmDetailPage(t,p)){if(s==0)fmIndexDecay[(size_t)t]->setValueNotifyingHost(v);return;}
    if(isVoicePage(t,p)){if(s==0)mono[(size_t)t]->setValueNotifyingHost(v>=.5f?1.f:0.f);if(s==1)glide[(size_t)t]->setValueNotifyingHost(v);return;}
    if(isFilterDetailPage(t,p)){if(s==0)filterStages[(size_t)t]->setValueNotifyingHost(v);return;}
    if(isPluginTrack(t)&&p==0)return;
    if(!isPluginTrack(t)&&p<3){int index=companion::parameterIndex(engine(t),p,s);trackSound[(size_t)t][(size_t)index]->setValueNotifyingHost(companion::knobToParameter(index,v));}
    else if(isPluginTrack(t)&&p==2){if(s==7)setTrackChannel(t,1+juce::roundToInt(v*15));else trackMix[(size_t)t][(size_t)s]->setValueNotifyingHost(v);}
    else if(hostingEnabled)rackForTrack(t).control(fxFirst(t,p)?fxFirst(t,p)+s/4:macroSlot[(size_t)t][(size_t)s].load(),fxFirst(t,p)?s%4:macroIndex[(size_t)t][(size_t)s].load(),v,realtime,fxFirst(t,p)!=0);
}
void CompanionProcessor::setControl(int s,float v,bool realtime){if(!std::isfinite(v)||!juce::isPositiveAndBelow(s,8))return;v=juce::jlimit(0.f,1.f,v);if(track()==7){if(page.load()==0){if(s<4)trackMix[(size_t)s][3]->setValueNotifyingHost(v);else if(s==4)monitorGain.store(2*v);else if(s==5)masterLevel->setValueNotifyingHost(v);}else if(page.load()==1&&hostingEnabled)hardware.editLevel(s,v);return;}if(isModTrack())companion::modui::set(currentModulation(),page.load(),s,v);else if(track()<4)setTrackControl(track(),page.load(),s,v,realtime);}
bool CompanionProcessor::applyPageControl(int t,int p,int slot,float value)
{
    if(t<4)
    {
        if(p==0&&!isPluginTrack(t))slot=companion::oscControlSlot(engine(t),slot);
        if(auto* parameter=parameterFor(t,p,slot);parameter&&parameter->isAutomatable())
        {
            setTrackControl(t,p,slot,value,true);
            return true;
        }
        return false;
    }
    if(t<6)
    {
        auto& curve=t==4?modulation:modulation2;
        if(p==0&&slot<3)
        {
            const juce::CriticalSection::ScopedTryLockType lock(curve.settingsMutex());
            if(!lock.isLocked())return false;
            const auto shape=curve.snapshot();
            const auto point=juce::jlimit(0,shape.count-1,curve.selectedPoint.load());
            curve.queueVertexControl(shape.points[(size_t)point].id,slot==0?2:slot-1,value);
        }
        else if(int lfo=companion::modui::lfoIndex(p);lfo>=0&&slot==4)
            curve.lfos[(size_t)lfo].engineAmount.store(companion::midi::signedAmount(value));
        else if(companion::modui::control(p,slot).valid())
            companion::modui::set(curve,p,slot,value);
        else return false;
        return true;
    }
    if(t==6){hardware.edit(p,slot,value);return true;}
    if(p==1){hardware.editLevel(slot,value);return true;}
    if(p!=0||slot>=6)return false;
    if(slot<4)trackMix[(size_t)slot][3]->setValueNotifyingHost(value);
    else if(slot==4)monitorGain.store(2*value);
    else masterLevel->setValueNotifyingHost(value);
    return true;
}

void CompanionProcessor::beginGesture(int s){if(auto* p=controlParameter(s))p->beginChangeGesture();}
void CompanionProcessor::endGesture(int s){if(auto* p=controlParameter(s))p->endChangeGesture();}
void CompanionProcessor::assignMacro(int m,int s,int i)
{
    if(!juce::isPositiveAndBelow(m,8))return;auto t=(size_t)soundTrack();macroSlot[t][(size_t)m].store(s);macroIndex[t][(size_t)m].store(i);macroIds[t][(size_t)m]=currentRack().parameterID(s,i);
}
void CompanionProcessor::resetMacros(int t){if(t<0)t=soundTrack();for(int i=0;i<8;++i){macroSlot[(size_t)t][(size_t)i].store(0);macroIndex[(size_t)t][(size_t)i].store(i);macroIds[(size_t)t][(size_t)i]=rackForTrack(t).parameterID(0,i);}}
juce::String CompanionProcessor::loadPlugin(int slot,const HostedDescriptor& d,int t)
{
    if(!hostingEnabled)return "Plugin hosting is available in the standalone app";if(t<0)t=soundTrack();if(t!=returnFxTrack&&!juce::isPositiveAndBelow(t,4))return "Choose a sound track or DT Return FX";
    if(t==returnFxTrack&&slot==0)return "Choose an effect insert slot";
    auto error=rackForTrack(t).load(slot,d);if(error.isEmpty()&&slot==0){resetMacros(t);setTrackEngine(t,3);}return error;
}
void CompanionProcessor::removePlugin(int s,int t){if(t<0)t=soundTrack();rackForTrack(t).remove(s);}
PluginRack::Mix CompanionProcessor::returnFxMix() const
{
    PluginRack::Mix mix {};
    mix[0]=2.f/3.f;
    mix[3]=1.f;
    mix[4]=.5f;
    for(int slot=1;slot<inserts::slots;++slot)
    {
        mix[inserts::wet(slot)]=1.f;
        mix[inserts::bypass(slot)]=returnFxBypassed(slot)?1.f:0.f;
    }
    return mix;
}
void CompanionProcessor::setReturnFxBypass(int slot,bool bypass)
{
    if(slot<1||slot>=inserts::slots)return;
    const juce::ScopedLock lock(getCallbackLock());
    returnBypassed[(size_t)(slot-1)].store(bypass);
}
void CompanionProcessor::processBlock(juce::AudioBuffer<float>& buffer,juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;int count=buffer.getNumSamples();if(count<=0||buffer.getNumChannels()<2||count>audio[0].getNumSamples()){buffer.clear();if(hostingEnabled)midi.clear();return;}
    const bool adventureTracking=recorder.tracksAdventure()&&!isNonRealtime();copperwild::Activity adventure;
    adventure.eligible=!isNonRealtime();
    if(adventureTracking&&adventureSerial!=recorder.serial()){adventureSerial=recorder.serial();adventureLastCC.fill(255);}
    auto markCC=[&](const juce::MidiMessage& m){if(!adventureTracking)return;auto& last=adventureLastCC[(size_t)((m.getChannel()-1)*128+m.getControllerNumber())];int value=m.getControllerValue();if(last==255)last=(uint8_t)value;else if(std::abs(value-(int)last)>1){adventure.midiChanged=true;last=(uint8_t)value;}};
    int inputs=hostingEnabled?juce::jmin(getTotalNumInputChannels(),buffer.getNumChannels()):0;deviceAudio.clear();for(int c=0;c<juce::jmin(inputs,deviceAudio.getNumChannels());++c){deviceAudio.copyFrom(c,0,buffer,c,0,count);auto* data=deviceAudio.getWritePointer(c);for(int i=0;i<count;++i)if(!std::isfinite(data[i]))data[i]=0;}
    for(int physical=0;physical<64;++physical){int active=physicalToActive[(size_t)physical].load();float maximum=active>=0&&active<inputs?deviceAudio.getMagnitude(active,0,count):0;inputMeters.publish(physical,maximum,count/juce::jmax(1.,rate));}
    inputAudio.clear();if(hostingEnabled)for(int c=0;c<2;++c){int physical=monitorInputs[(size_t)c].load();int source=juce::isPositiveAndBelow(physical,64)?physicalToActive[(size_t)physical].load():-1;if(source>=0&&source<inputs)inputAudio.copyFrom(c,0,deviceAudio,source,0,count);}buffer.clear();curveOutput.clear();for(auto& m:curveRecord)m.clear();
    double blockStamp=transport.samplePosition();if(hostingEnabled&&transport.advance(count,rate,clockOutput)){modulation.transportStart();modulation2.transportStart();}
    if(hostingEnabled)hardware.appendMessages(curveOutput);
    if(!hostingEnabled)if(auto* head=getPlayHead())if(auto position=head->getPosition()){if(auto tempo=position->getBpm())bpm.store(*tempo);if(auto beat=position->getPpqPosition())beats.store(*beat);playing.store(position->getIsPlaying());clockActive.store(true);}
    keyboard.processNextMidiBuffer(midi,0,count,true);
    // Resolve clock/program selection before routing this buffer's notes and
    // locks. A downbeat PC + note/CC packet must play the newly selected part.
    const bool relay=hostingEnabled&&relayClock.load()&&transport.source.load()==TransportClock::digitakt;
    for(auto event:midi)
    {
        auto message=event.getMessage();
        int at=juce::jlimit(0,count-1,event.samplePosition);
        if(relay&&companion::isSync(message))clockOutput.addEvent(message,at);
        if(hostingEnabled&&transport.input(message,blockStamp+at,rate)){modulation.transportStart();modulation2.transportStart();}if(message.isProgramChange())parts->program(message.getChannel(),message.getProgramChangeNumber(),hostingEnabled?transport.beat.load():beats.load());}
    if(hostingEnabled){bpm.store(transport.bpm.load());beats.store(transport.beat.load());playing.store(transport.running.load());clockActive.store(transport.available.load());}
    if(returnCalibration.state==CalibrationState::measuring||returnCalibration.state==CalibrationState::ready)
        if(playing.load()||recorder.pendingFinalization()||!hardware.outputReady.load()
           ||monitorInputs[0].load()!=calibrationInputs[0]||monitorInputs[1].load()!=calibrationInputs[1])
            returnCalibration.cancel(calibrationNoteOff);
    if(!calibrationNoteOff.isEmpty())
    {
        curveOutput.addEvents(calibrationNoteOff,0,count,0);
        calibrationNoteOff.clear();
    }
    returnCalibration.process(inputAudio,count,curveOutput);
    if(!isNonRealtime())recorder.followTransport(playing.load());
    processParts();bool allPanic=panic.exchange(false);
    if(adventureTracking)adventure.part=parts->current.load();
    if(allPanic){inputDelay.clear();inputDelayPosition=0;autoRouting={};if(hostingEnabled)returnRack.panic();}
    const int automatic=hostingEnabled?autoChannel.load():0;
    const int selectedSound=soundTrack();
    const int pageChannel=hostingEnabled?pageControlChannel.load():0;
    const int pageFirstCC=pageControlFirstCC.load();
    for(int t=0;t<4;++t)
    {
        auto n=(size_t)t;routed[n].clear();audio[n].clear();int e=engine(t);
        // A newly reserved channel can no longer deliver its old fixed note-offs.
        const bool reserved=automatic!=autoRouting.channel&&automatic!=0&&automatic==channel(t);
        if(trackPanic[n].exchange(false)||allPanic||reserved||e!=lastEngines[n])
        {
            autoRouting.forget(t);
            synth_all_sounds_off(synths[n]);if(hostingEnabled)synthRacks[n].panic();alignment[n].clear();delayPosition[n]=0;
            routed[n].addEvent(juce::MidiMessage::allSoundOff(1),0);lastEngines[n]=e;
        }
    }
    if(automatic!=autoRouting.channel)autoRouting.changeChannel(automatic,routed);
    for(auto event:midi)
    {
        auto message=event.getMessage();int at=juce::jlimit(0,count-1,event.samplePosition);
        if(message.isProgramChange()&&parts->acceptsProgram(message.getChannel(),message.getProgramChangeNumber()))continue;
        if(message.getChannel()==0)continue;
        if(hostingEnabled&&message.isController()&&message.getControllerNumber()<120)
        {
            const int address=(message.getChannel()-1)*128+message.getControllerNumber();
            const int learn=pageLearnSlot.exchange(-1);
            if(juce::isPositiveAndBelow(learn,8))
            {
                for(auto& mapped:pageLearnedCC)if(mapped.load()==address)mapped.store(-1);
                pageLearnedCC[(size_t)learn].store(address);
                continue;
            }
        }
        if(hostingEnabled&&message.isController())
        {
            const int address=(message.getChannel()-1)*128+message.getControllerNumber();
            int slot=-1;
            for(int i=0;i<8;++i)
                if(pageLearnedCC[(size_t)i].load()==address){slot=i;break;}
            if(slot<0&&message.getChannel()==pageChannel)
            {
                const int fallback=message.getControllerNumber()-pageFirstCC;
                if(juce::isPositiveAndBelow(fallback,8)&&pageLearnedCC[(size_t)fallback].load()<0)slot=fallback;
            }
            if(juce::isPositiveAndBelow(slot,8))
            {
                if(pageControlsVisible.load())
                {
                    const int t=track(), p=trackPages[(size_t)t].load();
                    if(applyPageControl(t,p,slot,message.getControllerValue()/127.f))
                    {
                        markCC(message);
                        if(t==6||(t==7&&p==1))hardware.appendMessages(curveOutput,at);
                    }
                }
                continue;
            }
        }
        const bool followsSelection=message.getChannel()==automatic;
        const int destinations=followsSelection?autoRouting.targets(message,selectedSound,routed,at):0;
        if(!followsSelection&&message.isNoteOn())for(auto* mod:{&modulation,&modulation2})if(message.getChannel()==mod->channel.load())mod->noteOn(at);
        if(!followsSelection&&message.isController())
        {
            int code=message.getControllerNumber();float value=message.getControllerValue()/127.f;
            for(auto* mod:{&modulation,&modulation2})if(message.getChannel()==mod->channel.load())
            {
                for(int p=0;p<11;++p)for(int k=0;k<8;++k)if(companion::midi::modCC(p,k)==code){markCC(message);mod->setControl(p,k,value);}
                for(int id=0;id<8;++id)for(int d=0;d<3;++d)if(companion::midi::vertexCC(id,d)==code){markCC(message);mod->queueVertexControl(id,d,value);}
                if(code>=80&&code<88)mod->targetTrack[(size_t)code-80].store(juce::jmin(3,message.getControllerValue()/32));
                if(code==29)mod->enabled.store(message.getControllerValue()>=64);if(code==30&&message.getControllerValue()>=64)mod->restart();
            }
            if(message.getChannel()==mixerChannel.load()){if(code>=16&&code<=19)trackMix[(size_t)(code-16)][3]->setValueNotifyingHost(value);else if(code==20)monitorGain.store(2*value);else if(code==21)masterLevel->setValueNotifyingHost(value);else if(hostingEnabled&&code>=24&&code<=31){hardware.editLevel(code-24,value);hardware.appendMessages(curveOutput,at);}}
            if(hostingEnabled&&message.getChannel()==hardware.inputChannel.load())for(int p=0;p<4;++p)for(int k=0;k<8;++k)if(companion::midi::hardwareCC(p,k)==code){hardware.edit(p,k,value);hardware.appendMessages(curveOutput,at);}
        }
        for(int t=0;t<4;++t)if(followsSelection?(destinations&(1<<t))!=0:message.getChannel()==channel(t))
        {
            if(message.isController())
            {
                int code=message.getControllerNumber(),index=companion::midi::nativeParameter(code);float value=message.getControllerValue()/127.f;
                if(index>=0){if(adventureTracking){int e=engine(t);if(e<3&&((index>=8&&index<24)||(index>=companion::parameterIndex(e,0,0)&&index<companion::parameterIndex(e,0,0)+8)))markCC(message);}trackSound[(size_t)t][(size_t)index]->setValueNotifyingHost(companion::knobToParameter(index,value));continue;}
                if(code==68){markCC(message);filterStages[(size_t)t]->setValueNotifyingHost(value);continue;}if(code==70){markCC(message);mono[(size_t)t]->setValueNotifyingHost(value>=.5f?1.f:0.f);continue;}if(code==71){markCC(message);glide[(size_t)t]->setValueNotifyingHost(value);continue;}
                if(code>=72&&code<=79){if(hostingEnabled&&rackForTrack(t).control(1+(code-72)/4,(code-72)%4,value,true,true))markCC(message);continue;}
                if(hostingEnabled&&code>=inserts::secondCC&&code<inserts::secondCC+8)
                {
                    int k=code-inserts::secondCC;
                    if(rackForTrack(t).loaded(3+k/4))
                    {
                        if(rackForTrack(t).control(3+k/4,k%4,value,true,true))markCC(message);
                        continue;
                    }
                }
                if(code>=80&&code<=87){if(hostingEnabled&&rackForTrack(t).control(macroSlot[(size_t)t][(size_t)code-80].load(),macroIndex[(size_t)t][(size_t)code-80].load(),value,true))markCC(message);continue;}
                if(code>=88&&code<=95){int k=code-88;if(k==7)setTrackChannel(t,1+juce::roundToInt(value*15));else trackMix[(size_t)t][(size_t)k]->setValueNotifyingHost(k>=5?(value>=.5f?1.f:0.f):value);continue;}
            }
            auto routedMessage=message;routedMessage.setChannel(1);routed[(size_t)t].addEvent(routedMessage,at);
        }
    }
    if(hostingEnabled){bpm.store(transport.bpm.load());beats.store(transport.beat.load());playing.store(transport.running.load());clockActive.store(transport.available.load());}
    modulation.advance(count,rate,beats.load(),playing.load(),clockActive.load(),bpm.load());modulation2.advance(count,rate,beats.load(),playing.load(),clockActive.load(),bpm.load());
    const bool returnEnabled=hostingEnabled&&monitorEnabled.load();
    int returnLatency=0;
    if(returnEnabled&&(returnRack.loaded(1)||returnRack.loaded(2)||returnRack.loaded(3)||returnRack.loaded(4)))
    {
        juce::AudioBuffer<float> returnBlock(inputAudio.getArrayOfWritePointers(),2,count);
        returnMidi.clear();
        returnRack.process(returnBlock,returnMidi,false,returnFxMix(),&localTransport,{},nullptr,nullptr,false,&returnLatency);
        returnLatency=juce::jlimit(0,maximumDelay,returnLatency);
    }
    bool recording=recorder.isRecording()&&(!isNonRealtime()||!recorder.isFollowingTransport());if(recording&&(!wasRecording||recorder.samples()==0))untilCurveCC=0;wasRecording=recording;
    int interval=juce::jmax(1,juce::roundToInt(rate/50));
    for(int at=untilCurveCC;at<count;at+=interval){for(int k=0;k<2;++k){auto& mod=k==0?modulation:modulation2;int value=mod.midiValue(),cc=mod.midiCC.load(),ch=mod.midiChannel.load();auto message=juce::MidiMessage::controllerEvent(ch,cc,value);curveRecord[(size_t)k].addEvent(message,at);bool changed=value!=lastCurveValue[(size_t)k]||cc!=lastCurveCC[(size_t)k]||ch!=lastCurveChannel[(size_t)k]||mod.midiEnabled.load()!=lastCurveEnabled[(size_t)k];if(mod.midiEnabled.load()&&changed)curveOutput.addEvent(message,at);lastCurveValue[(size_t)k]=value;lastCurveCC[(size_t)k]=cc;lastCurveChannel[(size_t)k]=ch;lastCurveEnabled[(size_t)k]=mod.midiEnabled.load();}}
    untilCurveCC=(untilCurveCC-count)%interval;if(untilCurveCC<0)untilCurveCC+=interval;
    float overall=0;
    std::array<int,4> trackLatency {};
    std::array<std::array<bool,2>,4> trackCurveActivity {};
    for(int t=0;t<4;++t)
    {
        auto n=(size_t)t;auto& signal=audio[n];auto* left=signal.getWritePointer(0);auto* right=signal.getWritePointer(1);auto* synth=synths[n];
        std::array<float,inserts::destinations> offsets {};std::array<std::array<float,inserts::destinations>,2> contributions;
        if(adventureTracking)for(auto& c:contributions)c.fill(0);
        for(int curve=0;curve<2;++curve){auto* mod=curve==0?&modulation:&modulation2;for(int r=0;r<8;++r){int d=mod->destination[(size_t)r].load();if(mod->targetTrack[(size_t)r].load()==t&&juce::isPositiveAndBelow(d,inserts::destinations)){float value=mod->offsetFor(r);offsets[(size_t)d]+=value;if(adventureTracking)contributions[(size_t)curve][(size_t)d]+=value;}}}
        PluginRack::SourceOffsets source;
        for(int k=0;k<2;++k)
        {
            auto& mod=k==0?modulation:modulation2;
            for(int i=0;i<ModulationCurve::lfoCount;++i)
            {
                const int target=mod.lfos[i].engineTarget.load();
                if(target<0||target%4!=t)continue;
                const int d=target/4;
                const auto delta=mod.engineOutput[i].load();
                if(d>=ModulationCurve::Lfo::sourceBase)source.add(d-ModulationCurve::Lfo::sourceBase,delta);
                else if(d<inserts::destinations)
                {
                    offsets[d]+=delta;
                    if(adventureTracking)contributions[k][d]+=delta;
                }
            }
        }
        for(int i=0;i<40;++i)synth_set_parameter(synth,i,juce::jlimit(0.f,1.f,trackSound[n][(size_t)i]->get()+offsets[(size_t)i]));
        synth_set_envelope_clock(synth,envelopeSync[n][0].load(),envelopeSync[n][1].load(),bpm.load());
        synth_set_parameter(synth,DTX_FM_INDEX_DECAY,fmIndexDecay[n]->get());
        synth_set_channel(synth,1);synth_set_engine(synth,juce::jmin(2,engine(t)));synth_set_glide(synth,mono[n]->get(),juce::jlimit(0.f,1.f,glide[n]->get()+offsets[49]));synth_set_filter_stages(synth,1+juce::roundToInt(juce::jlimit(0.f,1.f,filterStages[n]->getIndex()/3.f+offsets[48])*3));
        if(!isPluginTrack(t))
        {
            int cursor=0;for(auto event:routed[n]){int at=juce::jlimit(0,count-1,event.samplePosition);if(at>cursor)synth_render(synth,left+cursor,right+cursor,(uint32_t)(at-cursor),rate);cursor=at;auto m=event.getMessage();if(m.isAllSoundOff())synth_all_sounds_off(synth);else if(event.numBytes>=3)synth_handle_midi(synth,(uint8_t)event.data[0],event.data[1],event.data[2]);}
            if(count>cursor)synth_render(synth,left+cursor,right+cursor,(uint32_t)(count-cursor),rate);
        }
        juce::AudioBuffer<float> view(signal.getArrayOfWritePointers(),2,count);
        auto copyInserts=[](const auto& source,PluginRack::Offsets& out)
        {
            std::copy_n(source.begin()+40,8,out.begin());
            std::copy_n(source.begin()+50,8,out.begin()+8);
        };
        PluginRack::Offsets fxOffsets;
        copyInserts(offsets,fxOffsets);
        PluginRack::ModulationActivity fxActivity;
        if(adventureTracking)for(int k=0;k<2;++k)copyInserts(contributions[k],fxActivity.offsets[k]);
        if(hostingEnabled)synthRacks[n].process(view,routed[n],isPluginTrack(t),mixValues(t),&localTransport,fxOffsets,adventureTracking?&fxActivity:nullptr,&source,hostedSourceMuted[n].load(),&trackLatency[n]);else view.applyGain(trackMix[n][3]->get());
        if(adventureTracking)
        {
            int e=engine(t);adventure.engines[n]=e;
            for(int k=0;k<2;++k)
            {
                auto& mod=k==0?modulation:modulation2;if(!mod.enabled.load())continue;
                const auto& own=contributions[(size_t)k];
                auto& affected=trackCurveActivity[n][k];
                affected=fxActivity.affected[(size_t)k];
                if(e<3)for(int d=0;d<40;++d)if((d>=8&&d<24)||(d>=companion::parameterIndex(e,0,0)&&d<companion::parameterIndex(e,0,0)+8))
                {float base=trackSound[n][(size_t)d]->get(),all=offsets[(size_t)d];if(std::abs(juce::jlimit(0.f,1.f,base+all)-juce::jlimit(0.f,1.f,base+all-own[(size_t)d]))>1.f/127)affected=true;}
                if(e<3){float base=filterStages[n]->getIndex()/3.f,all=offsets[48];if(juce::roundToInt(juce::jlimit(0.f,1.f,base+all)*3)!=juce::roundToInt(juce::jlimit(0.f,1.f,base+all-own[48])*3))affected=true;}
                if(e==0&&mono[n]->get()){float base=glide[n]->get(),all=offsets[49];if(std::abs(juce::jlimit(0.f,1.f,base+all)-juce::jlimit(0.f,1.f,base+all-own[49]))>1.f/127)affected=true;}
            }
        }
    }
    // Include the measured relative delay before choosing the common target.
    // A positive value means the hardware path arrives later.
    const int offset=hostingEnabled?juce::roundToInt(alignmentMs.load()*rate/1000):0;
    const int returnPath=returnLatency+offset;
    const int engineLatency=*std::max_element(trackLatency.begin(),trackLatency.end());
    const int latency=returnEnabled?juce::jmax(engineLatency,returnPath):engineLatency+juce::jmax(0,offset);
    for(int t=0;t<4;++t)
    {
        const auto n=(size_t)t;
        auto& view=audio[n];
        int transitionSamples=juce::jmax(1,juce::roundToInt(rate*.004));if(partTransition[n]){for(int c=0;c<2;++c){float first=view.getSample(c,0);partCorrection[n][(size_t)c]=previousTrackSample[n][(size_t)c]-(std::isfinite(first)?first:0);}partRampRemaining[n]=transitionSamples;partTransition[n]=false;}
        float maximum=0;int delay=juce::jlimit(0,maximumDelay,latency-trackLatency[n]);auto& ring=alignment[n];
        for(int i=0;i<count;++i)
        {
            int read=(delayPosition[n]+maximumDelay+1-delay)%(maximumDelay+1);
            for(int c=0;c<2;++c){float value=view.getSample(c,i);if(!std::isfinite(value))value=0;if(partRampRemaining[n]>0)value+=partCorrection[n][(size_t)c]*partRampRemaining[n]/transitionSamples;previousTrackSample[n][(size_t)c]=value;ring.setSample(c,delayPosition[n],value);value=ring.getSample(c,read);maximum=juce::jmax(maximum,std::abs(value));view.setSample(c,i,value);buffer.addSample(c,i,value);}
            if(partRampRemaining[n]>0)--partRampRemaining[n];
            delayPosition[n]=(delayPosition[n]+1)%(maximumDelay+1);
        }
        trackPeaks[n].store(maximum);activityMeters.publish(t,maximum,count/juce::jmax(1.,rate));
        if(adventureTracking)
        {
            adventure.active[n]=maximum>.00003f;
            if(adventure.active[n])for(int k=0;k<2;++k)
                adventure.curves[(size_t)k]=adventure.curves[(size_t)k]||trackCurveActivity[n][k];
        }
    }
    if(hostingEnabled)
    {
        int delay=juce::jlimit(0,maximumDelay,latency-returnPath);float inputPeak=0;
        for(int i=0;i<count;++i){int read=(inputDelayPosition+maximumDelay+1-delay)%(maximumDelay+1);for(int c=0;c<2;++c){float v=inputAudio.getSample(c,i);inputDelay.setSample(c,inputDelayPosition,std::isfinite(v)?v:0);float out=inputDelay.getSample(c,read)*monitorGain.load();inputPeak=juce::jmax(inputPeak,std::abs(out));if(returnEnabled)buffer.addSample(c,i,out);}inputDelayPosition=(inputDelayPosition+1)%(maximumDelay+1);}monitorPeak.store(inputPeak);
        if(sendMidiBlock)
        {
            sendMidiBlock(curveOutput,clockOutput,rate);
            midi.clear();
        }
        else {clockOutput.addEvents(curveOutput,0,count,0);midi.swapWith(clockOutput);}
    }
    else midi.swapWith(curveOutput);
    masterSmooth.setTargetValue(masterLevel->get());for(int i=0;i<count;++i){float gain=masterSmooth.getNextValue();for(int c=0;c<2;++c)buffer.getWritePointer(c)[i]*=gain;}
    for(int c=0;c<2;++c)for(int i=0;i<count;++i){auto& value=buffer.getWritePointer(c)[i];if(!std::isfinite(value))value=0;overall=juce::jmax(overall,std::abs(value));}
    if(adventureTracking)for(int k=0;k<2;++k){auto& mod=k==0?modulation:modulation2;if(mod.enabled.load()&&mod.midiEnabled.load()&&mod.depth.load()>1.f/127&&mod.midiMax.load()!=mod.midiMin.load())adventure.curves[(size_t)k]=true;}
    if(recording)recorder.capture(deviceAudio,inputs,audio,buffer,count,curveRecord,bpm.load(),&adventure);
    peak.store(overall);sampleCounter+=count;
}
juce::Result CompanionProcessor::startRecording(const juce::File& folder,bool followTransport)
{
    cancelReturnCalibration();
    if(!audioPrepared.load())return juce::Result::fail("Start the audio device before recording");
    if(!isNonRealtime())ensureAdventures();
    auto device=recorderDevice();if(!hostingEnabled)device.connected=false;recorderRouting.bindLegacy(device);return recorder.start(folder,rate,recorderRouting.snapshot(),device,followTransport);
}
std::shared_ptr<copperwild::Service> CompanionProcessor::ensureAdventures()
{
    auto service=recorder.adventureService();if(!service&&!recorder.isRecording()&&!recorder.pendingFinalization()){service=copperwild::Service::sharedDefault();recorder.setAdventureService(service);}return service;
}
void CompanionProcessor::setRecorderDevice(const RecorderDevice& device)
{
    cancelReturnCalibration();
    recorder.stop();{const juce::ScopedLock lock(deviceMutex);deviceInfo=device;}
    for(int i=0;i<64;++i)physicalToActive[(size_t)i].store(device.activeInput(i));
    if(device.connected){recorderRouting.bindLegacy(device);if(legacyMonitorInputs.exchange(false))for(auto& input:monitorInputs)input.store(device.physicalInput(input.load()));}
}
CompanionProcessor::CalibrationStatus CompanionProcessor::returnCalibrationStatus() const
{
    const juce::ScopedLock lock(getCallbackLock());
    return {returnCalibration.state,returnCalibration.count,returnCalibration.result};
}
juce::Result CompanionProcessor::startReturnCalibration(int midiChannel,int midiNote)
{
    const juce::ScopedLock lock(getCallbackLock());
    if(!hostingEnabled||!audioPrepared.load())return juce::Result::fail("Start the audio device first.");
    if(!hardware.outputReady.load())return juce::Result::fail("Select the Digitakt under MIDI I/O → MIDI Out.");
    if(playing.load()||recorder.pendingFinalization())return juce::Result::fail("Stop transport and recording first.");
    if(midiChannel<1||midiChannel>16||!juce::isPositiveAndBelow(midiNote,128))
        return juce::Result::fail("Choose a valid MIDI channel and note.");
    for(size_t side=0;side<2;++side)calibrationInputs[side]=monitorInputs[side].load();
    const auto device=recorderDevice();
    auto active=[&](int physical){const int index=device.activeInput(physical);return physical>=0&&physical<64&&index>=0&&index<availableInputs.load();};
    if(!active(calibrationInputs[0])||!active(calibrationInputs[1]))
        return juce::Result::fail("Enable the two selected return inputs in Audio.");
    returnCalibration.cancel(calibrationNoteOff);
    returnCalibration.start(rate,midiChannel,midiNote);
    return juce::Result::ok();
}
bool CompanionProcessor::applyReturnCalibration()
{
    const juce::ScopedLock lock(getCallbackLock());
    if(returnCalibration.state!=CalibrationState::ready||monitorInputs[0].load()!=calibrationInputs[0]
       ||monitorInputs[1].load()!=calibrationInputs[1])return false;
    alignmentMs.store(returnCalibration.result);
    returnCalibration.cancel(calibrationNoteOff);
    return true;
}
void CompanionProcessor::cancelReturnCalibration()
{
    const juce::ScopedLock lock(getCallbackLock());
    returnCalibration.cancel(calibrationNoteOff);
}
juce::MidiBuffer CompanionProcessor::changeHardwareOutput(bool ready)
{
    const juce::ScopedLock lock(getCallbackLock());
    returnCalibration.cancel(calibrationNoteOff);
    hardware.outputReady.store(ready);
    auto releases=calibrationNoteOff;
    calibrationNoteOff.clear();
    return releases;
}
juce::var CompanionProcessor::state(bool includeRack) const
{
    const juce::ScopedLock callback(getCallbackLock());
    companion::PatchState legacy;legacy.engine=juce::jmin(2,engine(0));legacy.page=juce::jmin(2,page.load());legacy.channel=channel(0);for(int i=0;i<40;++i)legacy.parameters[(size_t)i]=sound[(size_t)i]->get();for(int i=0;i<8;++i)legacy.cc[(size_t)i]=cc[(size_t)i].load();
    auto json=legacy.toJson();auto* o=json.getDynamicObject();o->setProperty("layoutVersion",12);o->setProperty("recordWithTransport",recordWithTransport.load());
    juce::Array<juce::var> grids;for(const auto& grid:curveGrid)grids.add(grid.load());o->setProperty("curveGrid",grids);
    juce::Array<juce::var> beatGrids;for(const auto& grid:curveBeatGrid)beatGrids.add(grid.load());o->setProperty("curveBeatGrid",beatGrids);
    juce::Array<juce::var> sourceMute;for(const auto& muted:hostedSourceMuted)sourceMute.add(muted.load());
    o->setProperty("hostedSourceMuted",sourceMute);o->setProperty("parts",parts->save(partSettings()));o->setProperty("selectedTrack",track());o->setProperty("lastSoundTrack",soundTrack());o->setProperty("modulation",modulation.save());o->setProperty("modulation2",modulation2.save());o->setProperty("hardware",hardware.save());o->setProperty("transportClock",transport.save());
    if(hostingEnabled&&includeRack)
    {
        o->setProperty("returnFx",returnRack.save());
        juce::Array<juce::var> bypass;
        for(const auto& slot:returnBypassed)bypass.add(slot.load());
        o->setProperty("returnFxBypass",bypass);
    }
    auto* monitor=new juce::DynamicObject();monitor->setProperty("enabled",monitorEnabled.load());monitor->setProperty("gain",monitorGain.load());monitor->setProperty("alignmentMs",alignmentMs.load());o->setProperty("monitor",juce::var(monitor));
    auto* mixer=new juce::DynamicObject();mixer->setProperty("channel",mixerChannel.load());mixer->setProperty("master",masterLevel->get());juce::Array<juce::var> inputs;for(auto& input:monitorInputs)inputs.add(input.load());mixer->setProperty("monitorInputs",inputs);o->setProperty("mixer",juce::var(mixer));o->setProperty("recorderRouting",recorderRouting.save());
    juce::Array<juce::var> tracks,pages;
    for(int t=0;t<4;++t)
    {
        auto* tr=new juce::DynamicObject();tr->setProperty("engine",engine(t));tr->setProperty("nativeEngine",engines[(size_t)t]->getIndex());tr->setProperty("channel",channel(t));juce::Array<juce::var> parameters,values,mappings;
        for(auto p:trackSound[(size_t)t])parameters.add(p->get());for(auto p:trackMix[(size_t)t])values.add(p->get());
        tr->setProperty("filterEnvSync",envelopeSync[t][0].load());
        tr->setProperty("ampEnvSync",envelopeSync[t][1].load());
        tr->setProperty("fmIndexDecay",fmIndexDecay[(size_t)t]->get());
        tr->setProperty("filterStages",filterStages[(size_t)t]->getIndex()+1);tr->setProperty("parameters",parameters);tr->setProperty("mix",values);auto* voice=new juce::DynamicObject();voice->setProperty("mono",mono[(size_t)t]->get());voice->setProperty("glide",glide[(size_t)t]->get());tr->setProperty("voice",juce::var(voice));
        if(hostingEnabled&&includeRack)
        {
            auto levels=mixValues(t);
            juce::Array<juce::var> extra;
            for(int i=8;i<12;++i)extra.add(levels[i]);
            tr->setProperty("extraFx",extra);
            tr->setProperty("rack",synthRacks[(size_t)t].save());
            for(int i=0;i<8;++i){auto* m=new juce::DynamicObject();int s=macroSlot[(size_t)t][(size_t)i].load();auto id=synthRacks[(size_t)t].parameterID(s,macroIndex[(size_t)t][(size_t)i].load());m->setProperty("slot",s);m->setProperty("parameterId",id.isEmpty()?macroIds[(size_t)t][(size_t)i]:id);mappings.add(juce::var(m));}tr->setProperty("macros",mappings);
        }
        tracks.add(juce::var(tr));
    }
    for(auto& p:trackPages)pages.add(p.load());o->setProperty("tracks",tracks);o->setProperty("trackPages",pages);return json;
}
bool CompanionProcessor::restore(const juce::var& json,bool notifyHost)
{
    const juce::ScopedLock callback(getCallbackLock());
    auto legacy=companion::PatchState::fromJson(json);if(!legacy)return false;auto tracks=json.getProperty("tracks",{});bool modern=json.hasProperty("layoutVersion");
    if(modern)
    {
        if(!json["layoutVersion"].isInt()||((int)json["layoutVersion"]<2||(int)json["layoutVersion"]>12)||!tracks.isArray()||tracks.size()!=4)return false;
        if(!json["selectedTrack"].isInt()||!number(json["selectedTrack"],0,7)||!json["lastSoundTrack"].isInt()||!number(json["lastSoundTrack"],0,3))return false;
        for(int t=0;t<4;++t){auto tr=tracks[t],params=tr["parameters"],values=tr["mix"];if(!tr["engine"].isInt()||!number(tr["engine"],0,3)||!tr["channel"].isInt()||!number(tr["channel"],1,16)||!params.isArray()||params.size()!=40||!values.isArray()||values.size()!=7)return false;for(auto v:*params.getArray())if(!number(v,0,1))return false;for(auto v:*values.getArray())if(!number(v,0,1))return false;}
        for(int t=0;t<4;++t)
        {
            auto extra=tracks[t]["extraFx"],chain=tracks[t]["rack"];
            if(!extra.isVoid())
            {
                if(!extra.isArray()||extra.size()!=4)return false;
                for(auto v:*extra.getArray())if(!number(v,0,1))return false;
            }
            if(!chain.isVoid()&&(!chain.isArray()||(chain.size()!=3&&chain.size()!=5)))return false;
        }
        if((int)json["layoutVersion"]>=11){auto validator=std::make_unique<ProjectParts>();if(!validator->restore(json["parts"]))return false;}
        for(int t=0;t<4;++t)for(auto key:{"filterEnvSync","ampEnvSync"})if(tracks[t].hasProperty(key)&&!tracks[t][key].isBool())return false;
        for(int t=0;t<4;++t)if(tracks[t].hasProperty("fmIndexDecay")&&!number(tracks[t]["fmIndexDecay"],0,1))return false;
        if((int)json["layoutVersion"]>=9)for(int t=0;t<4;++t)if(!tracks[t]["filterStages"].isInt()||!number(tracks[t]["filterStages"],1,4))return false;
        if((int)json["layoutVersion"]>=5)for(int t=0;t<4;++t){auto v=tracks[t]["voice"];if(!v.isObject()||!v["mono"].isBool()||!number(v["glide"],0,1))return false;}
        if((int)json["layoutVersion"]>=6){auto m=json["mixer"];bool current=(int)json["layoutVersion"]>=7;auto inputs=m[current?"monitorInputs":"inputs"];if(!m.isObject()||!m["channel"].isInt()||!number(m["channel"],1,16)||!number(m["master"],0,1)||!inputs.isArray()||inputs.size()!=(current?2:10))return false;for(auto v:*inputs.getArray())if(!v.isInt()||!number(v,-1,63))return false;if(current){RecorderRouting validator;if(!validator.restore(json["recorderRouting"]))return false;}}
        ModulationCurve validator;if(!validator.restore(json["modulation"]))return false;if((int)json["layoutVersion"]>=3&&!validator.restore(json["modulation2"]))return false;
        if((int)json["layoutVersion"]>=4){TransportClock clock;if(!clock.restore(json["transportClock"]))return false;auto m=json["monitor"];if(!m.isObject()||!m["enabled"].isBool()||!number(m["gain"],0,2)||!number(m["alignmentMs"],-250,250))return false;}
    }
    const auto returnFx=json["returnFx"],returnFxBypass=json["returnFxBypass"];
    if(!returnFx.isVoid()&&(!returnFx.isArray()||returnFx.size()!=inserts::slots||!returnFx[0].isVoid()))return false;
    if(!returnFxBypass.isVoid())
    {
        if(!returnFxBypass.isArray()||returnFxBypass.size()!=inserts::count)return false;
        for(const auto& bypass:*returnFxBypass.getArray())if(!bypass.isBool())return false;
    }
    auto set=[notifyHost](juce::AudioProcessorParameter* p,float value){if(notifyHost)p->setValueNotifyingHost(value);else p->setValue(value);};
    auto validGrid=[&](const char* key,int choices)
    {
        if(!json.hasProperty(key))return true;
        const auto values=json[key];
        if(!values.isArray()||values.size()!=2)return false;
        for(const auto& value:*values.getArray())
            if(!value.isInt()||!juce::isPositiveAndBelow((int)value,choices))return false;
        return true;
    };
    if(!validGrid("curveGrid",(int)companion::modui::grids.size())||
       !validGrid("curveBeatGrid",(int)companion::modui::beatGrids.size()))return false;
    const auto grids=json["curveGrid"],beatGrids=json["curveBeatGrid"];
    for(size_t i=0;i<curveGrid.size();++i)
    {
        curveGrid[i].store(grids.isArray()?(int)grids[(int)i]:1);
        curveBeatGrid[i].store(beatGrids.isArray()?(int)beatGrids[(int)i]:0);
    }
    cancelReturnCalibration();recorder.stop();recordWithTransport.store((bool)json.getProperty("recordWithTransport",true));panic.store(true);keyboard.reset();lastError.clear();for(int i=0;i<8;++i)cc[(size_t)i].store(legacy->cc[(size_t)i]);
    auto oldMix=json.getProperty("mix",{}),oldRacks=json.getProperty("synthRacks",{});int defaults[]={0,1,2,0};int oldSelected=(bool)json.getProperty("hostSelected",false)?3:legacy->engine;
    for(int t=0;t<4;++t)
    {
        auto n=(size_t)t;auto tr=modern?tracks[t]:juce::var();int e=modern?(int)tr["engine"]:!hostingEnabled&&t==0?legacy->engine:t==3&&(bool)json.getProperty("hostSelected",false)?3:defaults[t];
        int native=e<3?e:juce::jlimit(0,2,(int)tr.getProperty("nativeEngine",0));pluginSources[n].store(hostingEnabled&&e==3);
        set(engines[n],engines[n]->convertTo0to1(native));set(channels[n],(modern?(int)tr["channel"]-1:hostingEnabled?(legacy->channel-1+(t-oldSelected+4)%4)%16:t)/15.f);
        for(int i=0;i<40;++i)set(trackSound[n][(size_t)i],modern?(float)(double)tr["parameters"][i]:legacy->parameters[(size_t)i]);
        envelopeSync[n][0].store(modern&&(bool)tr.getProperty("filterEnvSync",false));
        envelopeSync[n][1].store(modern&&(bool)tr.getProperty("ampEnvSync",false));
        set(fmIndexDecay[n],modern?(float)(double)tr.getProperty("fmIndexDecay",0.):0.f);
        set(filterStages[n],modern&&(int)json["layoutVersion"]>=9?((int)tr["filterStages"]-1)/3.f:0);
        set(mono[n],modern&&(int)json["layoutVersion"]>=5&&(bool)tr["voice"]["mono"]?1.f:0.f);set(glide[n],modern&&(int)json["layoutVersion"]>=5?(float)(double)tr["voice"]["glide"]:0);
        auto oldSynthMix=json.getProperty("synthMix",{});auto oldValues=t<3&&oldSynthMix.isArray()&&oldSynthMix.size()==3?oldSynthMix[t]:oldMix;
        for(int i=0;i<7;++i){auto* p=trackMix[n][(size_t)i];float v=modern?(float)(double)tr["mix"][i]:oldValues.isArray()&&oldValues.size()>=7&&number(oldValues[i],0,1)?(float)(double)oldValues[i]:static_cast<juce::AudioProcessorParameter*>(p)->getDefaultValue();set(p,v);}
        if(hostingEnabled)
        {
            auto extra=tr.getProperty("extraFx",{});
            for(int i=0;i<2;++i)
            {
                extraMix[n][i].wet.store(extra.isArray()?(float)(double)extra[i]:1.f);
                extraMix[n][i].bypass.store(extra.isArray()?(float)(double)extra[i+2]:0.f);
            }
            for(int s=0;s<inserts::slots;++s)synthRacks[n].remove(s);juce::var rs;
            if(modern)rs=tr["rack"];else if(t<3&&oldRacks.isArray()&&oldRacks.size()==3)rs=oldRacks[t];else {rs=json.getProperty("rack",{}).clone();if(t<3&&rs.isArray()&&rs.size()==3)rs.getArray()->set(0,juce::var());}
            lastError+=synthRacks[n].restore(rs);resetMacros(t);auto mappings=modern?tr["macros"]:json.getProperty("macros",{});
            if(mappings.isArray()&&mappings.size()==8)for(int i=0;i<8;++i){int slot=juce::jlimit(0,inserts::count,(int)mappings[i].getProperty("slot",0));auto id=mappings[i].getProperty("parameterId",{}).toString();macroSlot[n][(size_t)i].store(slot);macroIndex[n][(size_t)i].store(synthRacks[n].parameterIndex(slot,id));macroIds[n][(size_t)i]=id;}
        }
    }
    const auto sourceMute=json.getProperty("hostedSourceMuted",{});
    for(int i=0;i<4;++i)hostedSourceMuted[(size_t)i].store(sourceMute.isArray()&&sourceMute.size()>i&&sourceMute[i].isBool()&&(bool)sourceMute[i]);
    bool previousLayout=modern&&(int)json["layoutVersion"]==2;
    auto pages=json.getProperty("trackPages",{});for(int i=0;i<8;++i){int source=previousLayout&&i==6?5:i;int stored=modern&&pages.isArray()&&pages.size()==8&&!(previousLayout&&i==5)?(int)pages[source]:0;if((i==4||i==5)&&modern&&(int)json["layoutVersion"]<8)stored=stored==6?1:stored==7?6:stored;trackPages[(size_t)i].store(juce::jlimit(0,pageCount(i)-1,stored));}
    modulation.channel.store(13);modulation2.channel.store(14);
    if(modern)modulation.restore(json["modulation"]);else {ModulationCurve init;modulation.restore(init.save());}
    if(modern&&!previousLayout)modulation2.restore(json["modulation2"]);else {ModulationCurve init;modulation2.restore(init.save());}
    if(modern&&(int)json["layoutVersion"]>=4){transport.restore(json["transportClock"]);auto m=json["monitor"];monitorEnabled.store((bool)m["enabled"]);monitorGain.store((float)(double)m["gain"]);alignmentMs.store((float)(double)m["alignmentMs"]);}else{transport.source.store(TransportClock::digitakt);transport.setTempo(120);transport.reset();monitorEnabled.store(false);monitorGain.store(1);alignmentMs.store(0);}
    if(modern&&(int)json["layoutVersion"]>=6){auto m=json["mixer"];bool current=(int)json["layoutVersion"]>=7;mixerChannel.store((int)m["channel"]);set(masterLevel,(float)(double)m["master"]);for(int i=0;i<2;++i)monitorInputs[(size_t)i].store((int)m[current?"monitorInputs":"inputs"][current?i:8+i]);if(current)recorderRouting.restore(json["recorderRouting"]);else recorderRouting.migrate(m["inputs"]);legacyMonitorInputs.store(!current);}else{mixerChannel.store(16);set(masterLevel,1);for(int i=0;i<2;++i)monitorInputs[(size_t)i].store(i);recorderRouting.replace({});legacyMonitorInputs.store(false);if(!json["modulation2"].hasProperty("rateVersion"))modulation2.midiCC.store(21);}
    auto knownDevice=recorderDevice();recorderRouting.bindLegacy(knownDevice);if(knownDevice.connected&&legacyMonitorInputs.exchange(false))for(auto& input:monitorInputs)input.store(knownDevice.physicalInput(input.load()));
    int selected=modern?(int)json["selectedTrack"]:!hostingEnabled?0:(bool)json.getProperty("hostSelected",false)?3:legacy->engine;
    if(previousLayout)selected=selected==5?6:selected>=6?7:selected;
    if(modern&&(int)json["layoutVersion"]>=11)parts->restore(json["parts"]);else parts->reset();
    if(hostingEnabled)
    {
        for(int slot=1;slot<inserts::slots;++slot)
        {
            returnRack.remove(slot);
            returnBypassed[(size_t)(slot-1)].store(returnFxBypass.isArray()&&(bool)returnFxBypass[slot-1]);
        }
        lastError+=returnRack.restore(returnFx);
    }
    hardware.restore(json.getProperty("hardware",{}));lastSoundTrack.store(modern?(int)json["lastSoundTrack"]:!hostingEnabled?0:(bool)json.getProperty("hostSelected",false)?3:legacy->engine);selectTrack(selected);return true;
}
void CompanionProcessor::getStateInformation(juce::MemoryBlock& data){auto s=juce::JSON::toString(state(hostingEnabled));data.replaceAll(s.toRawUTF8(),(size_t)s.getNumBytesAsUTF8());}
void CompanionProcessor::setStateInformation(const void* data,int bytes){restore(juce::JSON::parse(juce::String::fromUTF8(static_cast<const char*>(data),bytes)),false);}
juce::AudioProcessorEditor* CompanionProcessor::createEditor(){return new PixelEditor(*this);}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new CompanionProcessor();}

