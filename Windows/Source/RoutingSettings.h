#pragma once
#include "Processor.h"

class RoutingSettings final:public juce::Component,private juce::Timer
{
public:
    RoutingSettings(juce::AudioDeviceManager& d,CompanionProcessor& p):devices(d),processor(p)
    {
        monitor.setButtonText("Monitor assigned device return inputs");monitor.setToggleState(p.monitorEnabled.load(),juce::dontSendNotification);monitor.onClick=[this]{processor.monitorEnabled.store(monitor.getToggleState());};addAndMakeVisible(monitor);
        gainLabel.setText("Return level",juce::dontSendNotification);addAndMakeVisible(gainLabel);gain.setRange(0,200,.1);gain.setTextValueSuffix(" %");gain.setValue(p.monitorGain.load()*100);gain.onValueChange=[this]{processor.monitorGain.store((float)gain.getValue()/100);};addAndMakeVisible(gain);
        alignmentLabel.setText("Relative timing adjustment",juce::dontSendNotification);addAndMakeVisible(alignmentLabel);alignment.setRange(-250,250,.1);alignment.setTextValueSuffix(" ms");alignment.setValue(p.alignmentMs.load());alignment.onValueChange=[this]{processor.alignmentMs.store((float)alignment.getValue());};addAndMakeVisible(alignment);
        for(int ch=1;ch<=16;++ch)channel.addItem("CH "+juce::String(ch),ch);
        const int firstTrackChannel=p.hardware.trackChannels[0].load();
        channel.setSelectedId(firstTrackChannel>0?firstTrackChannel:1);
        note.setRange(0,127,1);note.setValue(60);note.setSliderStyle(juce::Slider::IncDecButtons);note.setTextBoxStyle(juce::Slider::TextBoxLeft,false,48,28);
        channelLabel.setText("Trigger channel",juce::dontSendNotification);noteLabel.setText("MIDI note",juce::dontSendNotification);
        for(auto* c:std::array<juce::Component*,8>{{&channelLabel,&noteLabel,&channel,&note,&measure,&apply,&calibrationStatus,&calibrationTitle}})addAndMakeVisible(c);
        calibrationTitle.setText("Measure Digitakt return",juce::dontSendNotification);
        measure.onClick=[this]{
            if(processor.returnCalibrationStatus().state==CompanionProcessor::CalibrationState::measuring)
            {
                processor.cancelReturnCalibration();feedback="Measurement cancelled.";
            }
            else
            {
                const auto result=processor.startReturnCalibration(channel.getSelectedId(),juce::roundToInt(note.getValue()));
                feedback=result.wasOk()?juce::String():result.getErrorMessage();
            }
            refresh();
        };
        apply.onClick=[this]{
            if(processor.applyReturnCalibration())
            {
                alignment.setValue(processor.alignmentMs.load(),juce::dontSendNotification);
                feedback="Applied and saved with the project.";
            }
            refresh();
        };
        help.setText("Stop the transport. Set MIDI Out to the Digitakt, then put a short, dry click on the track at the selected channel and note. Keep the return quiet and click Measure. Companion sends five hits and listens to the assigned return inputs before FX. Apply uses the median to delay the earlier path.\n\nMeasure again after changing the interface, buffer or MIDI route. You can also adjust the timing by ear. Positive delays Companion when the hardware path needs more time.\n\nTo hear Return FX, enable monitoring and listen to Companion's mixed output. Disable direct monitoring of the same signal. When returning USB playback to the Digitakt, choose a recording source that excludes it to avoid feedback.",juce::dontSendNotification);
        addAndMakeVisible(help);addAndMakeVisible(status);setSize(760,640);startTimer(150);refresh();
    }
    ~RoutingSettings() override {if(processor.returnCalibrationStatus().state==CompanionProcessor::CalibrationState::measuring)processor.cancelReturnCalibration();}
    void resized() override
    {
        monitor.setBounds(24,20,710,32);
        gainLabel.setBounds(24,75,225,30);gain.setBounds(275,75,455,30);
        alignmentLabel.setBounds(24,130,225,30);alignment.setBounds(275,130,455,30);
        status.setBounds(24,175,710,60);calibrationTitle.setBounds(24,240,710,32);
        channelLabel.setBounds(24,280,112,30);channel.setBounds(137,280,85,30);
        noteLabel.setBounds(239,280,72,30);note.setBounds(314,280,100,30);
        measure.setBounds(446,280,132,30);apply.setBounds(590,280,140,30);
        calibrationStatus.setBounds(24,320,710,38);help.setBounds(24,367,710,244);
    }
private:
    void refresh()
    {
        juce::String text="No audio device selected";if(auto* d=devices.getCurrentAudioDevice()){double r=d->getCurrentSampleRate();text="Buffer: "+juce::String(d->getCurrentBufferSizeSamples())+" samples / input latency: "+juce::String(d->getInputLatencyInSamples()*1000/juce::jmax(1.,r),2)+" ms / output latency: "+juce::String(d->getOutputLatencyInSamples()*1000/juce::jmax(1.,r),2)+" ms\nActive input channels: "+juce::String(d->getActiveInputChannels().countNumberOfSetBits())+" / return peak: "+juce::String(juce::Decibels::gainToDecibels(processor.monitorPeak.load(),-100.f),1)+" dBFS";}status.setText(text,juce::dontSendNotification);
        using State=CompanionProcessor::CalibrationState;
        const auto result=processor.returnCalibrationStatus();
        const bool measuring=result.state==State::measuring;
        measure.setButtonText(measuring?"Cancel":"Measure");
        apply.setEnabled(result.state==State::ready);
        channel.setEnabled(!measuring);note.setEnabled(!measuring);
        switch(result.state)
        {
            case State::idle:text=feedback;break;
            case State::measuring:text="Listening for hit "+juce::String(result.hits+1)+" of 5…";break;
            case State::ready:text="Measured "+juce::String(result.milliseconds,2)+" ms. Click Apply to use it.";break;
            case State::noSignal:text="No hit detected within 250 ms. Check the note, MIDI Out and return inputs.";break;
            case State::noisy:text="Return was active before the trigger. Stop other sounds and try again.";break;
            case State::unstable:text="Hits arrived at inconsistent times. Use a short click and try again.";break;
        }
        calibrationStatus.setText(text,juce::dontSendNotification);
    }
    void timerCallback() override {refresh();}
    juce::AudioDeviceManager& devices;CompanionProcessor& processor;juce::ToggleButton monitor;juce::Slider gain,alignment;juce::Label gainLabel,alignmentLabel,status,help;
    juce::Label channelLabel,noteLabel,calibrationTitle,calibrationStatus;
    juce::ComboBox channel;
    juce::Slider note;
    juce::TextButton measure{"Measure"},apply{"Apply"};
    juce::String feedback;
};

