#include "MainComponent.h"
#include "SettingsStyle.h"
#include "MidiPortSettings.h"
#include "TransportSettings.h"
#include "RoutingSettings.h"
#include "RecorderSettings.h"

namespace
{
class HardwareSettings final : public juce::Component
{
public:
    explicit HardwareSettings(HardwareMidi& model):hardware(model)
    {
        help.setText("DIGITAKT I\nEnable MIDI CONFIG > PORT CONFIG > RECEIVE CC/NRPN on the Digitakt.\nMatch FX CONTROL CH and audio TRACK 1-8 channels under MIDI CONFIG > CHANNELS.\nOnly edited controls are transmitted. Each page has fixed incoming CCs. -- means the value has not been set here.",juce::dontSendNotification);addAndMakeVisible(help);
        outputLabel.setText("Choose the control output in MIDI I/O > MIDI Out.",juce::dontSendNotification);addAndMakeVisible(outputLabel);
        for(int i=0;i<9;++i)
        {
            labels[(size_t)i].setText(i==0?"FX CONTROL CH":"Track "+juce::String(i)+" channel",juce::dontSendNotification);addAndMakeVisible(labels[(size_t)i]);
            auto& box=channels[(size_t)i];box.addItem("OFF",1);for(int c=1;c<=16;++c)box.addItem(juce::String(c),c+1);
            box.setSelectedId((i==0?hardware.fxChannel.load():hardware.trackChannels[(size_t)(i-1)].load())+1,juce::dontSendNotification);addAndMakeVisible(box);
            box.onChange=[this,i]{hardware.discardPending();int ch=channels[(size_t)i].getSelectedId()-1;if(i==0)hardware.fxChannel.store(ch);else hardware.trackChannels[(size_t)(i-1)].store(ch);};
        }
        inputLabel.setText("Companion FX input CH",juce::dontSendNotification);addAndMakeVisible(inputLabel);for(int c=1;c<=16;++c)inputChannel.addItem(juce::String(c),c);inputChannel.setSelectedId(hardware.inputChannel.load(),juce::dontSendNotification);inputChannel.onChange=[this]{hardware.inputChannel.store(inputChannel.getSelectedId());};addAndMakeVisible(inputChannel);
        calibrationLabel.setText("Display-to-MIDI correction",juce::dontSendNotification);addAndMakeVisible(calibrationLabel);for(int p=0;p<4;++p)for(int k=0;k<8;++k)calibrationTarget.addItem(juce::String(p==0?"DELAY ":p==1?"REVERB ":"SEND ")+HardwareMidi::label(p,k),1+p*8+k);calibrationTarget.setSelectedId(1);addAndMakeVisible(calibrationTarget);
        correction.setRange(-2,2,1);correction.setSliderStyle(juce::Slider::IncDecButtons);correction.setTextBoxStyle(juce::Slider::TextBoxLeft,false,45,28);correction.setValue(hardware.offset(0,0));addAndMakeVisible(correction);calibrationTarget.onChange=[this]{int i=calibrationTarget.getSelectedId()-1;correction.setValue(hardware.offset(i/8,i%8),juce::dontSendNotification);};correction.onValueChange=[this]{int i=calibrationTarget.getSelectedId()-1;hardware.setOffset(i/8,i%8,(int)correction.getValue());};
        status.setText("FX pages: DELAY / REVERB\nTrack send pages: DLY SEND / REV SEND\nDelay TIME defaults to +1 wire correction for the reported display offset. Other controls default to 0. Companion does not query current hardware values. CC payloads are 0-127; correction can reduce the available display range.",juce::dontSendNotification);addAndMakeVisible(status);
        setSize(760,640);
    }
    void resized() override
    {
        help.setBounds(24,15,710,105);outputLabel.setBounds(24,135,710,30);
        labels[0].setBounds(24,193,170,30);channels[0].setBounds(195,193,110,30);inputLabel.setBounds(380,193,195,30);inputChannel.setBounds(600,193,100,30);
        for(int i=1;i<9;++i){int x=24+((i-1)%2)*365,y=251+((i-1)/2)*56;labels[(size_t)i].setBounds(x,y,165,30);channels[(size_t)i].setBounds(x+175,y,150,30);}
        calibrationLabel.setBounds(24,485,180,30);calibrationTarget.setBounds(210,485,320,30);correction.setBounds(550,485,150,30);status.setBounds(24,535,710,90);
    }
private:
    HardwareMidi& hardware;
    juce::ComboBox inputChannel,calibrationTarget;
    juce::Slider correction;
    std::array<juce::ComboBox,9> channels;
    std::array<juce::Label,9> labels;
    juce::Label help,outputLabel,status,inputLabel,calibrationLabel;
};
class AudioSettings final : public juce::Component
{
public:
    AudioSettings(juce::AudioDeviceManager& manager,CompanionProcessor& p)
        :deviceSelector(manager,0,64,0,2,false,false,true,false),processor(p)
    {
        deviceViewport.setViewedComponent(&deviceSelector,false);addAndMakeVisible(deviceViewport);
        panic.setButtonText("PANIC / ALL SOUND OFF");panic.onClick=[this]{processor.reset();};addAndMakeVisible(panic);
        help.setText("Choose the audio device and enable its input channels above.\nUse Routing to monitor the return and Recorder to assign recording lanes.\nMIDI I/O contains the input ports, engine channels and clock output.",juce::dontSendNotification);addAndMakeVisible(help);setSize(760,640);
    }
    void resized() override
    {
        deviceViewport.setBounds(16,12,728,440);deviceSelector.setBounds(0,0,710,440);
        panic.setBounds(24,465,300,32);help.setBounds(20,512,706,90);
    }
private:
    juce::AudioDeviceSelectorComponent deviceSelector;juce::Viewport deviceViewport;
    CompanionProcessor& processor;juce::Label help;juce::TextButton panic;
};

}
MainComponent::MainComponent()
{
    processor.hostingEnabled=true;
    processor.ensureAdventures();
    for(int t=0;t<4;++t)processor.setTrackChannel(t,9+t);
    auto state=juce::JSON::parse(sessionFile());processor.restore(state);
    auto audio=juce::parseXML(state.getProperty("audioDevice",{}).toString());
    auto error=devices.initialise(2,2,audio.get(),true);
    player.onDeviceStart=[this](juce::AudioIODevice* device){processor.setRecorderDevice(RecorderDevice::from(*device));};
    player.onDeviceStop=[this]{auto device=processor.recorderDevice();device.connected=false;processor.setRecorderDevice(device);};
    ports.read(state);
    processor.autoChannel.store(ports.autoChannel);
    processor.pageControlChannel.store(ports.pageControlChannel);
    processor.pageControlFirstCC.store(ports.pageControlFirstCC);
    ports.restorePageLearn(state,processor.pageLearnedCC);
    // The enabled list in older audio XML is superseded by the MIDI I/O panel.
    for(auto& d:juce::MidiInput::getAvailableDevices())
        if(!ports.inputs.contains(d.identifier))devices.setMidiInputDeviceEnabled(d.identifier,false);
    processor.sendMidiBlock=[this](juce::MidiBuffer& data,const juce::MidiBuffer& timing,double rate){
        bool hasPulse=false;
        if(clockPort)for(auto event:timing)
        {
            const auto code=event.data[0];
            if(code==0xf8)hasPulse=true;
            if(code==0xfa||code==0xfb)sentStart.store(true);
            if(code==0xfc)sentStart.store(false);
        }
        companion::sendMidi(control,clockPort,data,timing,rate);
        if(clockPort&&hasPulse)processor.lastClockQueued.store(juce::Time::getMillisecondCounter());
    };
    player.setProcessor(&processor);devices.addAudioCallback(&player);
    refreshPorts();
    editor=std::make_unique<PixelEditor>(processor);editor->onUtility=[this]{showSettings();};editor->onRecorderSettings=[this]{showSettings(4);};
    editor->onResizeWindow=[this](int width,int height){
        if(auto* window=findParentComponentOfClass<juce::ResizableWindow>())window->setContentComponentSize(width,height);
    };
    addAndMakeVisible(*editor);setSize(editor->getWidth(),editor->getHeight());
    startTimerHz(30);
    if(error.isNotEmpty())juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,"Audio device",error+"\nOpen UTILITY to choose an output.");
}
MainComponent::~MainComponent()
{
    stopTimer();
    if(settings)delete settings.getComponent();editor->closeHostedEditors();
    auto state=processor.state();ports.write(*state.getDynamicObject());
    juce::Array<juce::var> learned;
    for(const auto& address:processor.pageLearnedCC)learned.add(address.load());
    state.getDynamicObject()->setProperty("pageLearnedCC",learned);
    if(auto xml=devices.createStateXml())state.getDynamicObject()->setProperty("audioDevice",xml->toString());
    auto file=sessionFile();if(file.getParentDirectory().createDirectory().wasOk())file.replaceWithText(juce::JSON::toString(state));
    editor.reset();devices.removeAudioCallback(&player);disconnectPorts();
    player.setProcessor(nullptr);devices.closeAudioDevice();
}
juce::File MainComponent::sessionFile() const
{
#if JUCE_MAC
    const auto* name="macos-session.json";
#else
    const auto* name="windows-session.json";
#endif
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("DigitaktCompanion").getChildFile(name);
}
void MainComponent::resized(){if(editor)editor->setBounds(getLocalBounds());}
void MainComponent::showSettings(int tab)
{
    if(tab<0)tab=processor.hardware.active.load()?3:0;
    if(settings)
    {
        if(auto* tabs=dynamic_cast<juce::TabbedComponent*>(settings->getContentComponent()))tabs->setCurrentTabIndex(tab);
        settings->toFront(true);return;
    }
    auto* tabs=new companion::Preferences();
    const auto bg=juce::Colours::black;
    tabs->addTab("Audio",bg,new AudioSettings(devices,processor),true);
    tabs->addTab("Routing",bg,new RoutingSettings(devices,processor),true);
    tabs->addTab("Tempo",bg,new TransportSettings(processor),true);
    tabs->addTab("DT FX",bg,new HardwareSettings(processor.hardware),true);
    tabs->addTab("Recorder",bg,new RecorderSettings(processor,&devices),true);
    tabs->addTab("MIDI I/O",bg,new MidiPortSettings(processor,ports,[this]{refreshPorts();},
                  [this](const juce::String& id){return feeds.count(id)>0;}),true);
    tabs->setSize(760,819);tabs->setCurrentTabIndex(tab);
    juce::DialogWindow::LaunchOptions options;options.content.setOwned(tabs);
    options.dialogTitle="DTX Companion - Audio / MIDI / CC";options.dialogBackgroundColour=bg;
    options.useNativeTitleBar=true;options.escapeKeyTriggersCloseButton=true;options.componentToCentreAround=this;
    settings=options.launchAsync();
}

void MainComponent::refreshPorts()
{
    const auto inputs=juce::MidiInput::getAvailableDevices();
    const auto available=juce::MidiOutput::getAvailableDevices();
    auto present=[](const auto& list,const auto& id){
        return std::any_of(list.begin(),list.end(),[&](const auto& d){return d.identifier==id;});
    };
    bool syncChanged=false;
    for(auto it=feeds.begin();it!=feeds.end();)
    {
        const auto& id=it->first;
        auto& feed=*it->second;
        if(!ports.inputs.contains(id)||!present(inputs,id)||!devices.isMidiInputDeviceEnabled(id))
        {
            devices.removeMidiInputDeviceCallback(id,&feed);
            devices.setMidiInputDeviceEnabled(id,false);
            syncChanged|=feed.sync.load();
            it=feeds.erase(it);
            processor.reset();
        }
        else
        {
            if(id!=ports.syncInput&&feed.sync.exchange(false))syncChanged=true;
            ++it;
        }
    }
    for(auto& id:ports.inputs)
    {
        if(!present(inputs,id))continue;
        if(!feeds.count(id))
        {
            devices.setMidiInputDeviceEnabled(id,true);
            if(!devices.isMidiInputDeviceEnabled(id))continue;
            auto& feed=feeds[id];
            feed=std::make_unique<companion::MidiFeed>(player);
            devices.addMidiInputDeviceCallback(id,feed.get());
        }
        if(id==ports.syncInput)feeds[id]->sync.store(true);
    }
    // Opening USB devices can block. Do that outside the audio callback lock.
    auto open=[&](const juce::String& id)->juce::MidiOutput* {
        if(id.isEmpty()||!present(available,id))return nullptr;
        if(auto it=outputs.find(id);it!=outputs.end())return it->second.get();
        auto port=juce::MidiOutput::openDevice(id);
        if(!port)return nullptr;
        port->startBackgroundThread();
        return (outputs[id]=std::move(port)).get();
    };
    auto* nextControl=open(ports.controlOut);
    auto* nextClock=ports.clockOut==ports.controlOut?nextControl:open(ports.clockOut);
    auto* previous=clockPort;
    auto* previousControl=control;
    juce::MidiBuffer calibrationReleases;
    bool external=processor.transport.source.load()==TransportClock::digitakt;
    bool stopExternal=external&&(syncChanged||(processor.relayClock.load()&&!ports.relay));
    bool stopPrevious=false;
    if(control!=nextControl||clockPort!=nextClock||processor.relayClock.load()!=ports.relay||syncChanged)
    {
        const juce::ScopedLock lock(processor.getCallbackLock());
        if(previous&&(previous!=nextClock||stopExternal))stopPrevious=sentStart.exchange(false);
        if(control!=nextControl)
        {
            calibrationReleases=processor.changeHardwareOutput(nextControl!=nullptr);
            processor.hardware.discardPending();
        }
        if(clockPort!=nextClock||stopExternal)processor.lastClockQueued.store(0);
        if(nextClock&&nextClock!=clockPort&&!external&&processor.transport.running.load())
            processor.transport.resumeOutput();
        control=nextControl;clockPort=nextClock;
        processor.clockReady.store(clockPort!=nullptr);
        processor.relayClock.store(ports.relay);
        if(syncChanged&&external)processor.transport.reset();
    }
    if(previousControl)
        for(const auto event:calibrationReleases)previousControl->sendMessageNow(event.getMessage());
    if(previous&&(previous!=clockPort||stopExternal))
    {
        if(previous!=clockPort)previous->clearAllPendingMessages();
        if(stopPrevious)previous->sendMessageNow(juce::MidiMessage::midiStop());
    }
    for(auto it=outputs.begin();it!=outputs.end();)
        if(it->second.get()!=control&&it->second.get()!=clockPort)it=outputs.erase(it);else ++it;
}
void MainComponent::disconnectPorts()
{
    for(auto& [id,feed]:feeds)devices.removeMidiInputDeviceCallback(id,feed.get());
    feeds.clear();
    if(clockPort&&sentStart.load())
    {
        clockPort->clearAllPendingMessages();
        clockPort->sendMessageNow(juce::MidiMessage::midiStop());
    }
    outputs.clear();
    control=clockPort=nullptr;
}
void MainComponent::timerCallback()
{
    if(!devices.getCurrentAudioDevice()||!devices.getCurrentAudioDevice()->isPlaying())
    {
        if(clockPort&&sentStart.exchange(false))
        {
            clockPort->clearAllPendingMessages();
            clockPort->sendMessageNow(juce::MidiMessage::midiStop());
        }
        auto messages=processor.hardware.takeMessages();
        if(control)for(const auto event:messages)control->sendMessageNow(event.getMessage());
    }
    if(++reconnectTicks>=60){reconnectTicks=0;refreshPorts();}
}
