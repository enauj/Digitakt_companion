#pragma once
#include "PixelEditor.h"
#include "MidiPorts.h"
#include <map>

class MainComponent final : public juce::Component, private juce::Timer
{
public:
    MainComponent();
    ~MainComponent() override;
    void resized() override;
private:
    void showSettings(int tab=-1);
    void timerCallback() override;
    void refreshPorts();
    void disconnectPorts();
    juce::File sessionFile() const;
    juce::AudioDeviceManager devices;
    class DevicePlayer final : public juce::AudioProcessorPlayer
    {
    public:
        std::function<void(juce::AudioIODevice*)> onDeviceStart;
        std::function<void()> onDeviceStop;
        void audioDeviceAboutToStart(juce::AudioIODevice* device) override {if(onDeviceStart)onDeviceStart(device);juce::AudioProcessorPlayer::audioDeviceAboutToStart(device);}
        void audioDeviceStopped() override {juce::AudioProcessorPlayer::audioDeviceStopped();if(onDeviceStop)onDeviceStop();}
    } player;
    CompanionProcessor processor;
    std::unique_ptr<PixelEditor> editor;
    companion::MidiPorts ports;
    std::map<juce::String,std::unique_ptr<companion::MidiFeed>> feeds;
    std::map<juce::String,std::unique_ptr<juce::MidiOutput>> outputs;
    juce::MidiOutput *control=nullptr,*clockPort=nullptr;
    std::atomic<bool> sentStart{false};
    int reconnectTicks=0;
    juce::Component::SafePointer<juce::DialogWindow> settings;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
