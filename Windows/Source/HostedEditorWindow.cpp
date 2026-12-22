#include "HostedEditorWindow.h"
#include "WindowSizePreference.h"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "PixelFont.h"
#include "DisplayPalette.h"

namespace
{
const juce::Colour ink(companion::display::yellow);
struct Close final : juce::Button
{
    Close():Button("Close plugin editor"){}
    void paintButton(juce::Graphics& g,bool hover,bool down) override
    {
        g.fillAll(hover||down?juce::Colours::black:ink);
        g.setColour(hover||down?ink:juce::Colours::black);
        pixels::centred(g,"X",getWidth()/2,(getHeight()-14)/2,2);
    }
};
class FrameStyle final : public juce::LookAndFeel_V4
{
    void drawDocumentWindowTitleBar(juce::DocumentWindow& window,juce::Graphics& g,int w,int h,
                                    int,int,const juce::Image*,bool) override
    {
        g.fillAll(ink);g.setColour(juce::Colours::black);
        int start=9;
        if(w>=230)
        {
            g.fillRect(6,5,50,h-10);
            g.setColour(ink);pixels::text(g,"HOST",13,(h-7)/2);
            start=66;g.setColour(juce::Colours::black);
        }
        auto title=window.getName();
        int scale=title.length()*12>w-start-48?1:2;
        int limit=juce::jmax(1,(w-start-48)/(6*scale));
        if(title.length()>limit&&limit>3)title=title.substring(0,limit-3)+"...";
        pixels::text(g,title.substring(0,limit),start,(h-7*scale)/2,scale);
        g.fillRect(w-38,5,2,h-10);
    }
    juce::Button* createDocumentWindowButton(int type) override
    {
        if(type==juce::DocumentWindow::closeButton)return new Close();
        return LookAndFeel_V4::createDocumentWindowButton(type);
    }
    void positionDocumentWindowButtons(juce::DocumentWindow&,int x,int y,int w,int h,
                                        juce::Button*,juce::Button*,juce::Button* close,bool) override
    {
        if(close)close->setBounds(x+w-33,y+2,30,h-4);
    }
};
}

HostedEditorWindow::HostedEditorWindow(std::shared_ptr<juce::AudioProcessor> p, juce::Component* owner)
    : DocumentWindow(p->getName(), juce::Colours::black, closeButton), plugin(std::move(p)), ownerComponent(owner)
{
    windowPercent=companion::windowSize::restore("hosted-plugin");
    frameStyle=std::make_unique<FrameStyle>();
    setLookAndFeel(frameStyle.get());
    setUsingNativeTitleBar(false);
    setTitleBarHeight(32);
    setTitleBarButtonsRequired(closeButton,false);
    setResizable(false, false);
    editor = plugin->createEditorIfNeeded();
    if (!editor) editor = new juce::GenericAudioProcessorEditor(*plugin);
    view.setViewedComponent(editor, true);
    view.setScrollBarsShown(false, false);
    setContentNonOwned(&view, false);
    editor->addComponentListener(this);
    fitEditor();
    if (owner) centreAroundComponent(owner, getWidth(), getHeight());
    else centreWithSize(getWidth(), getHeight());
    addToDesktop();
    if (owner && owner->getPeer() && getPeer())
        SetWindowLongPtrW((HWND)getPeer()->getNativeHandle(), GWLP_HWNDPARENT,
                         (LONG_PTR)owner->getPeer()->getNativeHandle());
    setVisible(true);
    fitEditor();
    toFront(true);
}
HostedEditorWindow::~HostedEditorWindow()
{
    cancelPendingUpdate();
    editor->removeComponentListener(this);
    plugin->editorBeingDeleted(editor);
    clearContentComponent();
    view.setViewedComponent(nullptr); // Destroy the editor before releasing its processor.
    setLookAndFeel(nullptr);
}
void HostedEditorWindow::fitEditor()
{
    if (fitting) return;
    juce::ScopedValueSetter<bool> guard(fitting, true);
    auto* display = juce::Desktop::getInstance().getDisplays().getDisplayForRect(
        isOnDesktop() || !ownerComponent ? getScreenBounds() : ownerComponent->getScreenBounds());
    auto area = display ? display->userArea.reduced(24) : juce::Rectangle<int>(0, 0, 1200, 800);
    const auto key=companion::windowSize::displayKey(*this);
    if(key.isNotEmpty()&&key!=windowDisplay)
    {
        windowDisplay=key;
        windowPercent=companion::windowSize::restore("hosted-plugin",key);
    }
    workArea=area;
    int w = juce::jmin(juce::jmax(64, juce::roundToInt(editor->getWidth()*windowPercent/100.)), juce::jmax(128, area.getWidth()-20));
    int h = juce::jmin(juce::jmax(64, juce::roundToInt(editor->getHeight()*windowPercent/100.)), juce::jmax(128, area.getHeight()-60));
    bool vertical = editor->getHeight() > h, horizontal = editor->getWidth() > w;
    view.setScrollBarsShown(vertical, horizontal);
    setContentComponentSize(w + (vertical ? view.getScrollBarThickness() : 0),
                            h + (horizontal ? view.getScrollBarThickness() : 0));
    if(isVisible())setTopLeftPosition(juce::jlimit(area.getX(),juce::jmax(area.getX(),area.getRight()-getWidth()),getX()),
                                     juce::jlimit(area.getY(),juce::jmax(area.getY(),area.getBottom()-getHeight()),getY()));
}
void HostedEditorWindow::mouseDown(const juce::MouseEvent& event)
{
    if(!event.mods.isPopupMenu())
    {
        DocumentWindow::mouseDown(event);
        return;
    }
    juce::PopupMenu menu;
    menu.addSectionHeader("Plugin window size");
    for(const int percent:companion::windowSize::presets)
        menu.addItem(percent,juce::String(percent)+"%",true,windowPercent==percent);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withMousePosition(),
        [safe=juce::Component::SafePointer<HostedEditorWindow>(this)](int percent)
        {
            if(!safe||percent==0)return;
            safe->windowPercent=percent;
            safe->windowDisplay=companion::windowSize::displayKey(*safe);
            companion::windowSize::save("hosted-plugin",percent,safe->windowDisplay);
            safe->fitEditor();
        });
}
void HostedEditorWindow::moved()
{
    auto* display=juce::Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds());
    if(isOnDesktop()&&display&&display->userArea.reduced(24)!=workArea)triggerAsyncUpdate();
}
void HostedEditorWindow::handleAsyncUpdate()
{
    if(isVisible())fitEditor();
}
void HostedEditorWindow::componentMovedOrResized(juce::Component&, bool, bool resized)
{
    if (resized) fitEditor();
}
