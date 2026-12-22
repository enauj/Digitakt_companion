#pragma once
#include "Processor.h"

class PartSettingsPanel final:public juce::Component
{
public:
    explicit PartSettingsPanel(CompanionProcessor& p):processor(p)
    {
        help.setText("16 parts per project. Edits stay with the current part automatically.\nEmpty parts start as a copy of the part you leave. Click the active part to cancel a queued change.\nSwitches occur on an audio buffer boundary. When stopped or no clock is available they apply immediately.\nInternal sounds and both curves vary per part; MIDI input channels, mixer and loaded inserts stay with the project.",juce::dontSendNotification);addAndMakeVisible(help);
        const char* text[]={"Switch mode","Beats / alignment","Program Change channel","First program (1-128 display)"};for(int i=0;i<4;++i){labels[(size_t)i].setText(text[i],juce::dontSendNotification);addAndMakeVisible(labels[(size_t)i]);}
        mode.addItem("Immediate",1);mode.addItem("Next beat grid",2);mode.addItem("After this many beats",3);mode.setSelectedId(p.parts->mode.load()+1);mode.onChange=[this]{processor.parts->mode.store(mode.getSelectedId()-1);};addAndMakeVisible(mode);
        beats.setSliderStyle(juce::Slider::IncDecButtons);beats.setRange(1,64,1);beats.setTextBoxStyle(juce::Slider::TextBoxLeft,false,80,28);beats.setValue(p.parts->length.load());beats.onValueChange=[this]{processor.parts->length.store((int)beats.getValue());};addAndMakeVisible(beats);
        channel.addItem("Off",1);for(int ch=1;ch<=16;++ch)channel.addItem(juce::String(ch),ch+1);channel.setSelectedId(p.parts->programChannel.load()+1);channel.onChange=[this]{processor.parts->programChannel.store(channel.getSelectedId()-1);};addAndMakeVisible(channel);
        base.setSliderStyle(juce::Slider::IncDecButtons);base.setRange(1,113,1);base.setTextBoxStyle(juce::Slider::TextBoxLeft,false,80,28);base.setValue(p.parts->programBase.load()+1);base.onValueChange=[this]{processor.parts->programBase.store((int)base.getValue()-1);};addAndMakeVisible(base);
        note.setText("1 beat = quarter note. Use 4 for the next 4/4 bar, or 3/5/6 for uneven lengths.\nProgram Change uses 0-127 on the wire: displayed program 1 sends wire value 0.\nNewest request wins. Incoming transport/tempo and recording keep running during a part change.",juce::dontSendNotification);addAndMakeVisible(note);setSize(680,410);
    }
    void resized() override {help.setBounds(20,12,640,100);for(int i=0;i<4;++i)labels[(size_t)i].setBounds(20,124+i*40,280,30);mode.setBounds(310,124,340,30);beats.setBounds(310,164,180,30);channel.setBounds(310,204,180,30);base.setBounds(310,244,180,30);note.setBounds(20,298,640,95);}
private:
    CompanionProcessor& processor;juce::Label help,note;std::array<juce::Label,4> labels;juce::ComboBox mode,channel;juce::Slider beats,base;
};
