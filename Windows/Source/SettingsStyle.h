#pragma once
#include "DisplayPalette.h"
#include "PixelFont.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace companion
{
// Scope the preferences colours to our panels. Plugin editors own their theme.
class SettingsStyle final : public juce::LookAndFeel_V4
{
public:
    SettingsStyle():LookAndFeel_V4(ColourScheme{
        juce::Colours::black,juce::Colours::black,juce::Colours::black,
        display::outline,display::text,display::yellow,juce::Colours::black,
        display::yellow,display::yellow})
    {
        setColour(juce::ComboBox::textColourId,display::yellow);
        setColour(juce::ComboBox::arrowColourId,display::yellow);
        setColour(juce::TextButton::textColourOffId,display::yellow);
        setColour(juce::ToggleButton::tickColourId,display::yellow);
        setColour(juce::Slider::backgroundColourId,juce::Colour(0xff3d3609));
        setColour(juce::Slider::trackColourId,display::outline);
        setColour(juce::ScrollBar::thumbColourId,display::outline);
        setColour(juce::TabbedComponent::outlineColourId,display::outline);
    }
    int getTabButtonOverlap(int) override {return 0;}
    int getTabButtonSpaceAroundImage() override {return 0;}
    int getTabButtonBestWidth(juce::TabBarButton& button,int) override
    {
        auto& bar=button.getTabbedButtonBar();
        const int n=juce::jmax(1,bar.getNumTabs()),i=button.getIndex(),w=bar.getWidth();
        return juce::jmax(110,(i+1)*w/n-i*w/n);
    }
    void drawTabButton(juce::TabBarButton& button,juce::Graphics& g,bool over,bool down) override
    {
        auto box=button.getLocalBounds();
        const bool front=button.isFrontTab();
        g.fillAll(front?display::yellow:juce::Colours::black);
        g.setColour(over||down||front?display::yellow:display::outline);
        g.drawRect(box);
        g.setColour(front?juce::Colours::black:display::yellow);
        pixels::centred(g,button.getButtonText(),box.getCentreX(),box.getCentreY()-7,2);
    }
};

class Preferences final : public juce::TabbedComponent
{
public:
    Preferences():TabbedComponent(juce::TabbedButtonBar::TabsAtTop)
    {
        setLookAndFeel(&style);
        setTabBarDepth(40);
    }
    ~Preferences() override {clearTabs();setLookAndFeel(nullptr);}
private:
    SettingsStyle style;
};
}
