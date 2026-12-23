#pragma once
#include "ReturnCalibration.h"
#include "PluginRack.h"
#include "PatchState.h"
#include "HardwareMidi.h"
#include "ModulationCurve.h"
#include "ModulationLayout.h"
#include "MidiMap.h"
#include "AutoChannel.h"
#include "TransportClock.h"
#include "SessionRecorder.h"
#include "ActivityIndicators.h"
#include "ProjectParts.h"

class CompanionProcessor final : public juce::AudioProcessor
{
public:
    CompanionProcessor();
    ~CompanionProcessor() override;
    const juce::String getName() const override { return "DTX Companion"; }
    void prepareToPlay(double,int) override;
    void releaseResources() override;
    void reset() override { keyboard.reset();panic.store(true);modulation.restart();modulation2.restart(); }
    void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    bool isBusesLayoutSupported(const BusesLayout& l) const override {return l.getMainOutputChannelSet()==juce::AudioChannelSet::stereo()&&(l.getMainInputChannelSet().isDisabled()||(hostingEnabled&&l.getMainInputChannelSet().size()<=64));}
    bool acceptsMidi() const override {return true;}
    bool producesMidi() const override {return true;}
    double getTailLengthSeconds() const override {return 5.;}
    bool hasEditor() const override {return true;}
    juce::AudioProcessorEditor* createEditor() override;
    int getNumPrograms() override {return 16;}
    int getCurrentProgram() override {return parts->current.load();}
    void setCurrentProgram(int program) override {requestPart(program);}
    const juce::String getProgramName(int program) override {return "Part "+juce::String(program+1).paddedLeft('0',2);}
    void changeProgramName(int,const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*,int) override;
    juce::var state(bool includeRack=true) const;
    bool restore(const juce::var&,bool notifyHost=true);
    int track() const {return selectedTrack.load();}
    std::atomic<int> autoChannel {0}; // Standalone MIDI preference, independent of projects.
    std::atomic<int> pageControlChannel {0},pageControlFirstCC {112};
    std::array<std::atomic<int>,8> pageLearnedCC {{-1,-1,-1,-1,-1,-1,-1,-1}};
    std::atomic<int> pageLearnSlot {-1};
    std::array<std::atomic<bool>,4> hostedSourceMuted {};
    std::atomic<bool> pageControlsVisible {true};
    int soundTrack() const {return lastSoundTrack.load();}
    int engine(int t=-1) const {auto n=(size_t)(t<0?soundTrack():juce::jlimit(0,3,t));return hostingEnabled&&pluginSources[n].load()?3:engines[n]->getIndex();}
    int channel(int t=-1) const {return 1+juce::roundToInt(channels[(size_t)(t<0?soundTrack():juce::jlimit(0,3,t))]->get()*15.f);}
    bool isPluginTrack(int t=-1) const {return hostingEnabled&&engine(t)==3;}
    juce::String trackName(int) const;
    void selectTrack(int);
    void setTrackEngine(int,int);
    void setTrackChannel(int,int);
    void setChannel(int c) {setTrackChannel(soundTrack(),c);}
    void setPage(int);
    int pageCount(int track) const;
    bool isVoicePage(int t,int p) const {return t>=0&&t<4&&!isPluginTrack(t)&&engine(t)==0&&p==(hostingEnabled?4:3);}
    bool isVoicePage() const {return isVoicePage(track(),page.load());}
    int filterDetailPage(int t) const {return (hostingEnabled?4:3)+(engine(t)==0?1:0);}
    bool isFilterDetailPage(int t,int p) const {return t>=0&&t<4&&!isPluginTrack(t)&&p==filterDetailPage(t);}
    bool isFilterDetailPage() const {return isFilterDetailPage(track(),page.load());}
    int extraFxPage(int t) const {return filterDetailPage(t)+1;}
    int fxFirst(int t,int p) const
    {
        if(!hostingEnabled||t<0||t>=4||isPluginTrack(t))return 0;
        return p==3?1:p==extraFxPage(t)?3:0;
    }
    int fxFirst() const {return fxFirst(track(),page.load());}
    int fmDetailPage(int t) const {return filterDetailPage(t)+1+(hostingEnabled?1:0);}
    bool isFmDetailPage(int t,int p) const {return t>=0&&t<4&&engine(t)==2&&p==fmDetailPage(t);}
    int ampDetailPage(int t) const {return fmDetailPage(t)+(engine(t)==2?1:0);}
    bool isAmpDetailPage(int t,int p) const {return t>=0&&t<4&&!isPluginTrack(t)&&p==ampDetailPage(t);}
    std::array<std::array<std::atomic<bool>,2>,4> envelopeSync {};
    int nativeSection(int t,int p) const {return (isVoicePage(t,p)||isFmDetailPage(t,p))?0:isFilterDetailPage(t,p)?1:isAmpDetailPage(t,p)?2:fxFirst(t,p)?3:p;}
    void setCC(int,int);
    PluginRack::Mix mixValues(int t=-1) const;
    static constexpr int returnFxTrack=7,returnFxPage=3;
    PluginRack returnRack;
    bool returnFxBypassed(int slot) const {return returnBypassed[(size_t)(slot-1)].load();}
    void setReturnFxBypass(int slot,bool bypass);
    PluginRack& rackForTrack(int t) {if(t==returnFxTrack)return returnRack;return synthRacks[(size_t)juce::jlimit(0,3,t)];}
    const PluginRack& rackForTrack(int t) const {if(t==returnFxTrack)return returnRack;return synthRacks[(size_t)juce::jlimit(0,3,t)];}
    PluginRack& currentRack() {return rackForTrack(soundTrack());}
    const PluginRack& currentRack() const {return rackForTrack(soundTrack());}
    void setFxBypass(int,bool);
    void setFxWet(int,float);
    juce::String controlName(int) const;
    juce::String controlText(int) const;
    int controlCC(int slot) const;
    int controlExtraCC(int slot) const {return isModTrack()?companion::modui::extraCC(page.load(),slot):-1;}
    int controlChannel() const;
    void setControlChannel(int track,int channel);
    juce::String modulationTargetName(int track,int destination) const;
    bool isModTrack() const {return track()==4||track()==5;}
    ModulationCurve& currentModulation() {return track()==5?modulation2:modulation;}
    const ModulationCurve& currentModulation() const {return track()==5?modulation2:modulation;}
    float controlValue(int) const;
    bool controlEnabled(int) const;
    void setControl(int,float,bool realtime=false);
    void beginGesture(int);
    void endGesture(int);
    struct ModulationDisplay
    {
        float value=0;
        int assigned=0,active=0; // One bit per curve.
    };
    ModulationDisplay modulationDisplay(int destination,float base) const;
    float effectiveControlValue(int slot,ModulationDisplay* display=nullptr) const;
    bool toggleTransport() {if(!hostingEnabled)return false;transport.requestToggle();return true;}
    std::unique_ptr<ProjectParts> parts {std::make_unique<ProjectParts>()};
    void requestPart(int part){parts->request(part,beats.load());}
    EngineSettings engineSettings(int track) const;
    PartSettings partSettings() const;
    juce::var enginePreset(int track,const juce::String& name) const;
    bool loadEnginePreset(int track,const juce::var&);
    bool canResetControl(int track,int page,int slot) const;
    bool resetControl(int track,int page,int slot,int vertexId=-1);
    int controlModulationDestination(int track,int page,int slot) const;
    int controlModulationRoute(int track,int page,int slot,int curve) const;
    int addControlModulation(int track,int page,int slot,int curve);
    void removeControlModulation(int track,int page,int slot,int curve);
    void assignMacro(int macro,int rackSlot,int index);
    void resetMacros(int t=-1);
    juce::AudioProcessorParameter* controlParameter(int) const;
    juce::String loadPlugin(int,const HostedDescriptor&,int targetTrack=-1);
    void removePlugin(int,int targetTrack=-1);
    std::array<std::array<juce::AudioParameterFloat*,40>,4> trackSound;
    std::array<juce::AudioParameterFloat*,4> fmIndexDecay;
    std::array<juce::AudioParameterChoice*,4> engines;
    std::array<juce::AudioParameterFloat*,4> channels;
    std::array<juce::AudioParameterBool*,4> mono;
    std::array<juce::AudioParameterFloat*,4> glide;
    std::array<juce::AudioParameterChoice*,4> filterStages;
    std::array<std::array<juce::AudioParameterFloat*,7>,4> trackMix;
    std::array<PluginRack,4> synthRacks;
    PluginRack& rack {synthRacks[3]}; // Legacy project/import API.
    std::array<juce::AudioParameterFloat*,40> sound; // Track 1 legacy automation IDs.
    std::array<juce::AudioParameterFloat*,8> mix;
    juce::AudioParameterChoice* engineParameter=nullptr;
    std::array<std::array<std::atomic<int>,8>,4> macroSlot,macroIndex;
    std::array<std::array<juce::String,8>,4> macroIds;
    std::array<std::atomic<int>,8> cc; // Legacy schema field; MidiMap.h owns current fixed addresses.
    std::array<std::atomic<int>,8> trackPages;
    std::array<std::atomic<float>,4> trackPeaks;
    companion::ActivityMeters activityMeters;
    companion::BasicActivityMeters<64> inputMeters;
    HardwareMidi hardware;
    ModulationCurve modulation,modulation2;
    std::array<std::atomic<int>,2> curveGrid {{1,1}};
    std::array<std::atomic<int>,2> curveBeatGrid {{0,0}};
    TransportClock transport;
    std::atomic<bool> relayClock {false},clockReady {false};
    std::atomic<juce::uint32> lastClockQueued {0};
    juce::String clockStatus() const
    {
        if(!clockReady.load())return "CLOCK OUT OFFLINE";
        if(!isAudioPrepared())return "START AUDIO TO RUN CLOCK";
        if(transport.source.load()==TransportClock::digitakt)
        {
            if(!relayClock.load())return "EXTERNAL / FORWARDING OFF";
            if(!transport.available.load())return "WAITING FOR EXTERNAL CLOCK";
        }
        auto stamp=lastClockQueued.load();
        if(!stamp||juce::Time::getMillisecondCounter()-stamp>650)return "NO CLOCK PULSES";
        return transport.source.load()==TransportClock::companion?"CLOCK OUT / INTERNAL":"CLOCK OUT / FORWARDING";
    }
    // Standalone only. Installed before audio starts and detached after it stops.
    std::function<void(juce::MidiBuffer&,const juce::MidiBuffer&,double)> sendMidiBlock;
    SessionRecorder recorder;
    RecorderRouting recorderRouting;
    std::array<std::atomic<int>,2> monitorInputs;
    void setRecorderDevice(const RecorderDevice&);
    RecorderDevice recorderDevice() const {const juce::ScopedLock lock(deviceMutex);return deviceInfo;}
    std::atomic<int> mixerChannel {16},availableInputs {0};
    juce::AudioParameterFloat* masterLevel=nullptr;
    std::atomic<bool> recordWithTransport {true};
    juce::Result startRecording(const juce::File&,bool followTransport=false);
    std::shared_ptr<copperwild::Service> ensureAdventures(); // UI/control thread only.
    double currentSampleRate() const {return rate;}
    bool isAudioPrepared() const {return audioPrepared.load();}
    std::atomic<bool> monitorEnabled {false};
    std::atomic<float> monitorGain {1},alignmentMs {0},monitorPeak {0};
    using CalibrationState=companion::ReturnCalibration::State;
    struct CalibrationStatus {CalibrationState state;int hits;float milliseconds;};
    CalibrationStatus returnCalibrationStatus() const;
    juce::Result startReturnCalibration(int midiChannel,int midiNote);
    bool applyReturnCalibration();
    void cancelReturnCalibration();
    juce::MidiBuffer changeHardwareOutput(bool ready);
    juce::MidiKeyboardState keyboard;
    std::atomic<int> page {0};
    std::atomic<bool> panic {false};
    std::atomic<float> peak {0};
    std::atomic<double> bpm {120},beats {0};
    std::atomic<bool> playing {false},clockActive {false};
    bool hostingEnabled=false;
    juce::String lastError;
private:
    struct LocalTransport final : juce::AudioPlayHead
    {
        CompanionProcessor& owner;
        explicit LocalTransport(CompanionProcessor& p):owner(p){}
        juce::Optional<PositionInfo> getPosition() const override {PositionInfo i;i.setBpm(owner.bpm.load());i.setPpqPosition(owner.beats.load());i.setIsPlaying(owner.playing.load());i.setTimeSignature(TimeSignature{4,4});return i;}
    } localTransport {*this};
    static constexpr int maximumDelay=PluginRack::maximumDelay;
    std::array<void*,4> synths {};
    std::array<juce::AudioBuffer<float>,4> audio,alignment;
    juce::AudioBuffer<float> inputAudio,inputDelay;
    juce::AudioBuffer<float> deviceAudio;
    mutable juce::CriticalSection deviceMutex;
    RecorderDevice deviceInfo;
    std::array<std::atomic<int>,64> physicalToActive;
    std::atomic<bool> legacyMonitorInputs {false};
    std::array<juce::MidiBuffer,2> curveRecord;
    juce::MidiBuffer curveOutput;
    companion::ReturnCalibration returnCalibration;
    std::array<int,2> calibrationInputs {{-1,-1}};
    juce::MidiBuffer calibrationNoteOff;
    std::array<int,2> lastCurveValue {{-1,-1}},lastCurveCC {{-1,-1}},lastCurveChannel {{-1,-1}};
    std::array<bool,2> lastCurveEnabled {};
    int untilCurveCC=0;
    bool wasRecording=false;
    std::array<uint8_t,2048> adventureLastCC {};
    uint64_t adventureSerial=0;
    std::atomic<bool> audioPrepared {false};
    juce::LinearSmoothedValue<float> masterSmooth;
    juce::MidiBuffer clockOutput;
    int inputDelayPosition=0;
    std::array<juce::MidiBuffer,4> routed;
    companion::midi::AutoChannel autoRouting;
    std::array<int,4> lastEngines {{-1,-1,-1,-1}},delayPosition {};
    std::array<std::array<float,2>,4> previousTrackSample {},partCorrection {};
    std::array<int,4> partRampRemaining {};
    std::array<bool,4> partTransition {};
    std::array<std::atomic<bool>,4> trackPanic;
    std::array<std::atomic<bool>,4> pluginSources;
    // Standalone-only inserts. Avoid changing exported DAW automation ordinals.
    struct ExtraMix { std::atomic<float> wet {1}, bypass {0}; };
    std::array<std::array<ExtraMix,2>,4> extraMix;
    std::array<std::atomic<bool>,inserts::count> returnBypassed {};
    juce::MidiBuffer returnMidi;
    PluginRack::Mix returnFxMix() const;
    std::atomic<int> selectedTrack {0},lastSoundTrack {0};
    double rate=48000;
    int64_t sampleCounter=0;
    juce::AudioProcessorParameter* parameterFor(int t,int p,int slot) const;
    void setTrackControl(int t,int p,int slot,float,bool realtime);
    bool applyPageControl(int track,int page,int slot,float value);
    void processParts();
    void applyEngineSettings(int,const EngineSettings&);
};
