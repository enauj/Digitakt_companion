#include "MainComponent.h"
#include "AdventureAssets.h"
#if JUCE_MAC
#import <AVFoundation/AVFoundation.h>
#endif

class CompanionApplication final : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "Digitakt Companion"; }
    const juce::String getApplicationVersion() override { return DTX_APP_VERSION; }
    bool moreThanOneInstanceAllowed() override { return false; }
    void initialise(const juce::String&) override
    {
#if JUCE_MAC
        if([AVCaptureDevice authorizationStatusForMediaType:AVMediaTypeAudio]==AVAuthorizationStatusNotDetermined)
        {
            [AVCaptureDevice requestAccessForMediaType:AVMediaTypeAudio completionHandler:^(BOOL)
            {
                juce::MessageManager::callAsync([]
                {
                    if(auto* app=static_cast<CompanionApplication*>(juce::JUCEApplication::getInstance()))
                        app->openWindow();
                });
            }];
            return;
        }
#endif
        openWindow();
    }
    void shutdown() override { window.reset(); }
    void systemRequestedQuit() override { quit(); }
    void anotherInstanceStarted(const juce::String&) override {}
private:
    void openWindow(){window=std::make_unique<Window>(getApplicationName());}
    class Window final : public juce::DocumentWindow
    {
    public:
        explicit Window(const juce::String& name)
            : DocumentWindow(name, juce::Colour(0xff101110), allButtons)
        {
            setUsingNativeTitleBar(true);
            setIcon(copperwild::assets::icon());
            setContentOwned(new MainComponent(), true);
            setResizable(true, false);
            setResizeLimits(756, PixelEditor::frameHeight*3/2, 2016, PixelEditor::frameHeight*4);
            getConstrainer()->setFixedAspectRatio(PixelEditor::aspectRatio);
            centreWithSize(getWidth(), getHeight());
            setVisible(true);
        }
        void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }
    };
    std::unique_ptr<Window> window;
};

START_JUCE_APPLICATION(CompanionApplication)
