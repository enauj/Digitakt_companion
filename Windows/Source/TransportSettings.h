#pragma once
#include "Processor.h"

class TransportSettings final : public juce::Component,private juce::Timer
{
public:
    explicit TransportSettings(CompanionProcessor& p):processor(p)
    {
        sourceLabel.setText("Clock / transport source",juce::dontSendNotification);addAndMakeVisible(sourceLabel);
        source.addItem("External MIDI input (follow clock and transport)",1);source.addItem("Companion (send clock / transport)",2);source.setSelectedId(p.transport.source.load()+1,juce::dontSendNotification);addAndMakeVisible(source);
        source.onChange=[this]{processor.transport.source.store(source.getSelectedId()-1);refresh();};
        tempoLabel.setText("Companion tempo (BPM)",juce::dontSendNotification);addAndMakeVisible(tempoLabel);tempo.setRange(20,300,.1);tempo.setSliderStyle(juce::Slider::LinearHorizontal);tempo.setTextBoxStyle(juce::Slider::TextBoxRight,false,90,28);tempo.setValue(p.transport.tempo.load());tempo.onValueChange=[this]{processor.transport.setTempo(tempo.getValue());};addAndMakeVisible(tempo);
        start.setButtonText("START / RESTART");resume.setButtonText("CONTINUE");stop.setButtonText("STOP");start.onClick=[this]{processor.transport.requestStart();};resume.onClick=[this]{processor.transport.requestContinue();};stop.onClick=[this]{processor.transport.requestStop();};for(auto* b:{&start,&resume,&stop})addAndMakeVisible(b);
        help.setText(p.hostingEnabled?"Choose input ports and a clock output in Utility > MIDI I/O.\nCompanion generates clock at 24 pulses per beat, even while stopped. Start, Continue and Stop control the receiver.\nExternal follows the selected sync input. To pass incoming clock and transport to another device, enable forwarding in MIDI I/O. Avoid routing a clock back to its source.":"The DAW controls tempo and transport for this plugin.\nUse the DAW's BPM and play/stop controls.\nStandalone Companion can instead act as MIDI clock master.",juce::dontSendNotification);addAndMakeVisible(help);addAndMakeVisible(status);
        source.setEnabled(p.hostingEnabled);setSize(650,395);refresh();startTimer(250);
    }
    void resized() override
    {
        const int w=getWidth()-40,button=(w-24)/3;
        sourceLabel.setBounds(20,15,w,25);source.setBounds(20,45,w,30);
        tempoLabel.setBounds(20,90,200,28);tempo.setBounds(220,90,w-200,28);
        start.setBounds(20,140,button,34);resume.setBounds(32+button,140,button,34);
        stop.setBounds(44+2*button,140,w-24-2*button,34);
        status.setBounds(20,190,w,30);help.setBounds(20,230,w,150);
    }
private:
    void timerCallback() override {refresh();}
    void refresh()
    {
        if(!source.isPopupActive())source.setSelectedId(processor.transport.source.load()+1,juce::dontSendNotification);
        if(!tempo.isMouseButtonDown()&&!tempo.hasKeyboardFocus(true))tempo.setValue(processor.transport.tempo.load(),juce::dontSendNotification);
        bool master=processor.hostingEnabled&&processor.transport.source.load()==TransportClock::companion;tempo.setEnabled(master);for(auto* b:{&start,&resume,&stop})b->setEnabled(processor.hostingEnabled);
        status.setText(juce::String(processor.hostingEnabled?processor.transport.displayBpm.load():processor.bpm.load(),1)+" BPM / "+(processor.playing.load()?"PLAYING":"STOPPED")+(processor.hostingEnabled?" / "+processor.clockStatus():""),juce::dontSendNotification);
    }
    CompanionProcessor& processor;juce::Label sourceLabel,tempoLabel,help,status;juce::ComboBox source;juce::Slider tempo;juce::TextButton start,resume,stop;
};
