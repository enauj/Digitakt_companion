#pragma once
#include "MidiPorts.h"
#include "Processor.h"
#include "PixelFont.h"
#include "DisplayPalette.h"

class MidiPortSettings final : public juce::Component,private juce::Timer
{
public:
    MidiPortSettings(CompanionProcessor& p,companion::MidiPorts& config,std::function<void()> changed,
                     std::function<bool(const juce::String&)> connected)
        :processor(p),ports(config),apply(std::move(changed)),online(std::move(connected))
    {
        viewport.setViewedComponent(&inputPanel,false);
        viewport.setScrollBarsShown(true,false);
        addAndMakeVisible(viewport);
        for(auto* box:{&mode,&sync,&clock,&control,&automatic,&pageChannel,&firstCC})
        {
            addAndMakeVisible(box);
            box->setColour(juce::ComboBox::backgroundColourId,juce::Colours::black);
            box->setColour(juce::ComboBox::textColourId,ink);
            box->setColour(juce::ComboBox::outlineColourId,dim);
            box->setColour(juce::ComboBox::arrowColourId,ink);
        }
        for(int i=0;i<4;++i)
        {
            auto& box=channels[i];
            box.setComponentID("engine-channel-"+juce::String(i+1));
            box.setTitle("Track "+juce::String(i+1)+" receive channel");
            for(int ch=1;ch<=16;++ch)box.addItem("CH "+juce::String(ch),ch);
            box.onChange=[this,i]{processor.setTrackChannel(i,channels[i].getSelectedId());};
            addAndMakeVisible(box);
        }
        automatic.setComponentID("auto-channel");
        automatic.setTitle("Auto channel for the selected engine");
        automatic.addItem("Off",1);
        for(int ch=1;ch<=16;++ch)automatic.addItem("CH "+juce::String(ch),ch+1);
        automatic.setSelectedId(ports.autoChannel+1,juce::dontSendNotification);
        automatic.onChange=[this]{
            ports.autoChannel=automatic.getSelectedId()-1;
            processor.autoChannel.store(ports.autoChannel);
            repaint();
        };
        pageChannel.addItem("Off",1);
        for(int ch=1;ch<=16;++ch)pageChannel.addItem("CH "+juce::String(ch),ch+1);
        for(int cc=0;cc<=112;++cc)firstCC.addItem("CC "+juce::String(cc)+"-"+juce::String(cc+7),cc+1);
        pageChannel.setTitle("Page knobs MIDI channel");
        firstCC.setTitle("Page knobs CC range");
        pageChannel.setSelectedId(ports.pageControlChannel+1,juce::dontSendNotification);
        firstCC.setSelectedId(ports.pageControlFirstCC+1,juce::dontSendNotification);
        pageChannel.onChange=[this]{
            ports.pageControlChannel=pageChannel.getSelectedId()-1;
            processor.pageControlChannel.store(ports.pageControlChannel);
        };
        firstCC.onChange=[this]{
            ports.pageControlFirstCC=firstCC.getSelectedId()-1;
            processor.pageControlFirstCC.store(ports.pageControlFirstCC);
        };
        for(int i=0;i<8;++i)
        {
            auto& button=learnButtons[(size_t)i];
            addAndMakeVisible(button);
            button.onClick=[this,i]{
                processor.pageLearnSlot.store(processor.pageLearnSlot.load()==i?-1:i);
                updateStatus();
            };
        }
        clearLearn.setButtonText("Clear learned");
        clearLearn.onClick=[this]{
            processor.pageLearnSlot.store(-1);
            for(auto& address:processor.pageLearnedCC)address.store(-1);
            updateStatus();
        };
        addAndMakeVisible(clearLearn);
        mode.addItem("External MIDI input",1);
        mode.addItem("Companion / internal tempo",2);
        mode.onChange=[this]{processor.transport.source.store(mode.getSelectedId()-1);updateStatus();};
        sync.onChange=[this]{int i=sync.getSelectedId()-1;if(juce::isPositiveAndBelow(i,ports.inputs.size())){ports.syncInput=ports.inputs[i];apply();}};
        clock.onChange=[this]{select(clock,ports.clockOut);};
        control.onChange=[this]{select(control,ports.controlOut);};
        forward.setButtonText("Forward external clock and transport to Clock Out");
        forward.setColour(juce::ToggleButton::textColourId,ink);
        forward.setToggleState(ports.relay,juce::dontSendNotification);
        forward.onClick=[this]{ports.relay=forward.getToggleState();apply();updateStatus();};
        addAndMakeVisible(forward);
        setSize(750,775);
        refresh();startTimer(250);
    }
    ~MidiPortSettings() override {processor.pageLearnSlot.store(-1);}
    void resized() override
    {
        viewport.setBounds(24,46,getWidth()-48,98);
        inputPanel.setSize(viewport.getWidth()-18,juce::jmax(96,32*(int)rows.size()));
        for(int i=0;i<(int)rows.size();++i)rows[i]->setBounds(0,32*i,inputPanel.getWidth(),32);
        for(int i=0;i<4;++i)channels[i].setBounds(68+i*178,188,115,31);
        automatic.setBounds(210,225,115,31);
        pageChannel.setBounds(210,266,115,31);
        firstCC.setBounds(345,266,145,31);
        for(int i=0;i<8;++i)learnButtons[(size_t)i].setBounds(24+i*88,341,82,28);
        clearLearn.setBounds(24,375,135,27);
        mode.setBounds(210,444,getWidth()-234,32);
        sync.setBounds(210,487,getWidth()-234,32);
        clock.setBounds(210,530,getWidth()-234,32);
        forward.setBounds(206,572,getWidth()-234,30);
        control.setBounds(210,692,getWidth()-234,32);
    }
    void paint(juce::Graphics& g) override
    {
        g.fillAll(juce::Colours::black);
        auto heading=[&](juce::String s,int y){
            g.setColour(ink);pixels::text(g,s,24,y,2);
            g.setColour(dim);g.drawHorizontalLine(y+7,36.f+12.f*s.length(),getWidth()-24.f);
        };
        auto label=[&](juce::String s,int y){g.setColour(ink);pixels::text(g,s,24,y,2);};
        auto hint=[&](juce::String s,int y){g.setColour(companion::display::text);pixels::text(g,s,24,y);};
        heading("MIDI INPUTS",22);
        if(rows.empty())hint("NO MIDI INPUTS FOUND / CONNECT A DEVICE TO BEGIN",92);
        heading("ENGINE CHANNELS",157);
        g.setColour(companion::display::text);
        for(int i=0;i<4;++i)pixels::text(g,"T"+juce::String(i+1),24+i*178,197,2);
        label("AUTO CHANNEL",234);
        g.setColour(companion::display::text);
        if(ports.autoChannel==0)
            pixels::text(g,"PLAY THE SELECTED SLOT FROM ONE CHANNEL",345,237);
        else
        {
            const int track=processor.soundTrack();
            pixels::text(g,"T"+juce::String(track+1)+" / "+processor.trackName(track),345,229,2);
            pixels::text(g,"AUTO TAKES PRIORITY ON THIS CHANNEL",345,248);
        }
        label("PAGE KNOBS",275);
        hint("EIGHT CONSECUTIVE CCS FOLLOW CONTROLS A-H ON THE OPEN PAGE.",308);
        hint("THE SELECTED CHANNEL AND RANGE TAKE PRIORITY OVER FIXED CCS.",322);
        pixels::text(g,processor.pageLearnSlot.load()>=0?"TURN A KNOB TO LEARN / CLICK AGAIN TO CANCEL":"CLICK A-H, THEN TURN A KNOB TO LEARN ITS CHANNEL AND CC",173,385);
        heading("CLOCK / TRANSPORT",410);
        label("SOURCE",453);label("SYNC INPUT",496);label("CLOCK OUT",539);
        hint(processor.transport.source.load()==TransportClock::companion?
            "SET BPM AND START PLAYBACK IN TEMPO. CLOCK RUNS WHILE THE AUDIO DEVICE IS ACTIVE.":
            "ONLY THE SYNC INPUT CONTROLS TEMPO. AVOID FORWARDING CLOCK BACK TO ITS SOURCE.",618);
        auto clockText=processor.clockReady.load()?processor.clockStatus():status(ports.clockOut,false);
        if(processor.clockReady.load()&&processor.transport.source.load()==TransportClock::companion)
            clockText+=" / "+juce::String(processor.transport.tempo.load(),1)+" BPM / 24 PPQN";
        hint(clockText,636);
        heading("CONTROL OUTPUT",659);
        label("MIDI OUT",701);
        hint("DIGITAKT FX, TRACK LEVELS AND ENABLED CURVE CC. INPUT NOTES ARE NEVER ECHOED.",742);
        hint(status(ports.controlOut,processor.hardware.outputReady.load()),760);
    }
private:
    static juce::String status(const juce::String& id,bool ready)
    {
        return id.isEmpty()?"OUTPUT OFF":ready?"OUTPUT READY":"DISCONNECTED OR BUSY / RETRYING";
    }
    static juce::String name(const juce::Array<juce::MidiDeviceInfo>& list,const juce::String& id)
    {
        for(auto& d:list)if(d.identifier==id)return d.name;
        return "Disconnected / "+id;
    }
    void select(juce::ComboBox& box,juce::String& current)
    {
        const int i=box.getSelectedId()-2;
        if(i>=outputs.size())return;
        current=i<0?juce::String():outputs[i].identifier;
        apply();updateStatus();
    }
    void fill(juce::ComboBox& box,const juce::String& current)
    {
        box.clear(juce::dontSendNotification);box.addItem("Off",1);
        int chosen=current.isEmpty()?1:0;
        for(int i=0;i<outputs.size();++i)
        {
            box.addItem(outputs[i].name,i+2);
            if(outputs[i].identifier==current)chosen=i+2;
        }
        if(!chosen){chosen=outputs.size()+2;box.addItem(name(outputs,current),chosen);}
        box.setSelectedId(chosen,juce::dontSendNotification);
    }
    void fillSync()
    {
        sync.clear(juce::dontSendNotification);
        sync.setTextWhenNothingSelected("Enable a MIDI input above");
        for(int i=0;i<ports.inputs.size();++i)sync.addItem(name(inputs,ports.inputs[i]),i+1);
        sync.setSelectedId(ports.inputs.indexOf(ports.syncInput)+1,juce::dontSendNotification);
    }
    void updateStatus()
    {
        for(int i=0;i<8;++i)
        {
            const int address=processor.pageLearnedCC[(size_t)i].load();
            auto label=juce::String::charToString('A'+i);
            if(processor.pageLearnSlot.load()==i)label+=" ...";
            else if(address>=0)label+=" CC "+juce::String(address%128);
            auto& button=learnButtons[(size_t)i];
            button.setButtonText(label);
            button.setTooltip(address<0?"Click to learn MIDI CC":"CH "+juce::String(address/128+1)+" / CC "+juce::String(address%128));
        }
        for(int i=0;i<4;++i)if(!channels[i].isPopupActive())
            channels[i].setSelectedId(processor.channel(i),juce::dontSendNotification);
        const bool external=processor.transport.source.load()==TransportClock::digitakt;
        mode.setSelectedId(external?1:2,juce::dontSendNotification);
        sync.setEnabled(external&&!ports.inputs.isEmpty());
        forward.setEnabled(external&&!ports.inputs.isEmpty()&&ports.clockOut.isNotEmpty());
        for(size_t i=0;i<rows.size();++i)
        {
            auto id=ids[(int)i];
            rows[i]->setButtonText(name(inputs,id)+(ports.inputs.contains(id)&&!online(id)?"   /   unavailable":""));
        }
        repaint();
    }
    void refresh()
    {
        inputs=juce::MidiInput::getAvailableDevices();outputs=juce::MidiOutput::getAvailableDevices();
        rows.clear();ids.clear();
        for(auto& d:inputs)ids.addIfNotAlreadyThere(d.identifier);
        for(auto& id:ports.inputs)ids.addIfNotAlreadyThere(id);
        for(auto id:ids)
        {
            auto& row=*rows.emplace_back(std::make_unique<juce::ToggleButton>());
            row.setColour(juce::ToggleButton::textColourId,ink);
            row.setToggleState(ports.inputs.contains(id),juce::dontSendNotification);
            row.onClick=[this,id,button=&row]{
                ports.enable(id,button->getToggleState());apply();fillSync();updateStatus();
            };
            inputPanel.addAndMakeVisible(row);
        }
        fillSync();fill(clock,ports.clockOut);fill(control,ports.controlOut);
        resized();updateStatus();
    }
    void timerCallback() override
    {
        if(sync.isPopupActive()||mode.isPopupActive()||clock.isPopupActive()||control.isPopupActive()||pageChannel.isPopupActive()||firstCC.isPopupActive())return;
        if(inputs!=juce::MidiInput::getAvailableDevices()||outputs!=juce::MidiOutput::getAvailableDevices())refresh();
        else updateStatus();
    }
    const juce::Colour ink=companion::display::yellow,dim=companion::display::outline;
    std::array<juce::ComboBox,4> channels;
    CompanionProcessor& processor;
    companion::MidiPorts& ports;
    std::function<void()> apply;
    std::function<bool(const juce::String&)> online;
    juce::Component inputPanel;
    juce::Viewport viewport;
    juce::ComboBox mode,sync,clock,control,automatic,pageChannel,firstCC;
    juce::ToggleButton forward;
    std::array<juce::TextButton,8> learnButtons;
    juce::TextButton clearLearn;
    juce::Array<juce::MidiDeviceInfo> inputs,outputs;
    juce::StringArray ids;
    std::vector<std::unique_ptr<juce::ToggleButton>> rows;
};
