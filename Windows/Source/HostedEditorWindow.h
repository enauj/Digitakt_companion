#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

// A separate, owned native window. Oversized fixed plugin editors can be scrolled.
class HostedEditorWindow final : public juce::DocumentWindow, private juce::ComponentListener, private juce::AsyncUpdater
{
public:
    HostedEditorWindow(std::shared_ptr<juce::AudioProcessor>, juce::Component* owner);
    ~HostedEditorWindow() override;
    void closeButtonPressed() override { setVisible(false); }
    juce::AudioProcessorEditor* pluginEditor() const { return editor; }
private:
    void fitEditor();
    void moved() override;
    void mouseDown(const juce::MouseEvent&) override;
    int windowPercent=100;
    juce::String windowDisplay;
    void handleAsyncUpdate() override;
    juce::Rectangle<int> workArea;
    void componentMovedOrResized(juce::Component&, bool, bool resized) override;
    std::shared_ptr<juce::AudioProcessor> plugin;
    juce::Viewport view;
    juce::AudioProcessorEditor* editor = nullptr;
    juce::Component::SafePointer<juce::Component> ownerComponent;
    std::unique_ptr<juce::LookAndFeel> frameStyle;
    bool fitting = false;
};
