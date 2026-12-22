#pragma once
#include "Processor.h"
#include "SettingsStyle.h"
#include "AdventureView.h"

class HostedEditorWindow;
struct ControlGraphics;

class PixelEditor final : public juce::AudioProcessorEditor,private juce::Timer,public juce::FileDragAndDropTarget
{
public:
    static constexpr int coreWidth=480,frameWidth=504,railHeight=30,frameHeight=300+2*railHeight,bezelWidth=12;
    static constexpr int defaultWidth=1008,defaultHeight=2*frameHeight;
    static constexpr double aspectRatio=frameWidth/(double)frameHeight;
    explicit PixelEditor(CompanionProcessor&);
    ~PixelEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseMove(const juce::MouseEvent&) override;
    void mouseExit(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;
    bool keyPressed(const juce::KeyPress&) override;
    bool keyStateChanged(bool) override;
    bool isInterestedInFileDrag(const juce::StringArray&) override;
    void filesDropped(const juce::StringArray&,int,int) override;
    std::function<void(int,int)> onResizeWindow;
    std::function<void()> onUtility;
    std::function<void()> onRecorderSettings;
    void showHome(){home=true;closeAdventure();repaint();}
    void showPerformance(){home=false;closeAdventure();repaint();}
    void showHardwarePage(int p){processor.selectTrack(6);processor.setPage(p);home=false;closeAdventure();repaint();}
    static juce::Rectangle<int> trackBounds(int t) {return {12+(t%4)*117,48+(t/4)*86,105,78};}
    void closeHostedEditors();
    juce::String sectionLabel(int tab) const;
    juce::PopupMenu controlMenu(int slot) const;
    void performControlAction(int track,int page,int slot,int action,int vertexId=-1);
    juce::Point<float> coreToView(juce::Point<float>) const;
    void refreshIndicators();
    void openAdventure();
    void closeAdventure();
    void toggleAdventure();
    void openSoundSlot(int);
    void openCurveEditor(int);
    void returnToRecorder();
    bool adventureIsOpen() const {return adventureView&&adventureView->isVisible();}
    float controlFlash(int slot) const {return visuals.flash(slot,visualTime);}
private:
    companion::SettingsStyle settingsStyle;
    juce::Point<int> logical(juce::Point<float>) const;
    void drawScreen(juce::Graphics&);
    void drawBezel(juce::Graphics&);
    void drawRoutes(juce::Graphics&,int page);
    void drawCurve(juce::Graphics&);
    void showCurveGridMenu(int track);
    float snapKnob(int slot,float value,int delta) const;
    void drawEnvelope(juce::Graphics&);
    void drawFilter(juce::Graphics&);
    void drawRecorderMeters(juce::Graphics&,const RecorderDevice&,const RecorderRouting::Plan&,std::array<int,2> main);
    void drawMixer(juce::Graphics&,bool hardware);
    static constexpr int faderTop=86,faderBottom=216,faderTravel=faderBottom-faderTop;
    int mixerSlotAt(juce::Point<int>) const;
    void knob(juce::Graphics&,int,int,float,bool,const juce::String&,const juce::String&,int,float);
    void drawModulationArc(juce::Graphics&,int slot,int cx,int cy,int radius,float base);
    void drawFilterResponse(juce::Graphics&,bool detail);
    void drawAddress(juce::Graphics&,int slot,int x,int y,int position=-1);
    void activateModSection(int section);
    void activateNativeSection(int section);
    void updateNavigation();
    void addWindowSizeMenu(juce::PopupMenu&) const;
    bool handleWindowSize(int choice);
    void applyWindowSize(int percent);
    void refreshWindowDisplay();
    juce::String windowDisplay;
    int displayCheckTicks=0;
    void showWindowSizeMenu();
    struct ChildResizeMenu final : juce::MouseListener
    {
        explicit ChildResizeMenu(PixelEditor& editor):owner(editor){}
        void mouseDown(const juce::MouseEvent& event) override
        {
            if(event.originalComponent!=&owner&&event.mods.isPopupMenu())owner.showWindowSizeMenu();
        }
        PixelEditor& owner;
    } childResizeMenu {*this};
    void showControlMenu(int slot);
    void drawFilterDetail(juce::Graphics&);
    void timerCallback() override;
    void choosePatch(bool save);
    void utility();
    void transportSettings();
    void recorderSettings();
    void chooseRecordingFolder();
    void trackMenu(int);
    void partMenu(int);
    void partSettings();
    void enginePresetMenu(int);
    void chooseEnginePreset(int,bool save);
    void modAssignMenu(int route,int lfo=-1);
    void fxKnobMenu(int slot,int knob);
    std::array<std::array<juce::Rectangle<int>,2>,8> modBadges {};
    void lfoAssignMenu(int);
    void slotMenu(int,bool returnFx=false);
    void choosePlugin(int,juce::File folder = {},int target=-1);
    void loadFile(int,const juce::File&,int targetTrack=-1);
    void assignMenu(int);
    void openEditor(int,bool returnFx=false);
    bool onReturnFx() const {return !home&&processor.hostingEnabled&&processor.track()==7&&processor.page.load()==CompanionProcessor::returnFxPage;}
    int tabCount() const;
    int knobAt(juce::Point<int>) const;
    int pointAt(juce::Point<int>) const;
    juce::PopupMenu::Options menuOptions();
    CompanionProcessor& processor;
    std::unique_ptr<copperwild::DoorButton> adventureDoor;
    std::unique_ptr<copperwild::AdventureView> adventureView;
    std::array<copperwild::SlimButton,4> soundShortcuts {{copperwild::SlimButton("1 / SYNTH"),copperwild::SlimButton("2 / SYNTH"),copperwild::SlimButton("3 / SYNTH"),copperwild::SlimButton("4 / SYNTH")}};
    std::array<copperwild::SlimButton,2> curveShortcuts {{copperwild::SlimButton("MOD 1"),copperwild::SlimButton("MOD 2")}};
    copperwild::SlimButton recorderReturn {"MIX"}, hardwareShortcut {"DT FX"};
    copperwild::SlimButton previousPart {"<"}, partSelector {"PART 01"}, nextPart {">"};
    void selectPartMenu();
    void renamePart(int part);
    void stepPart(int direction);
    class InterfaceButton final : public juce::Button
    {
    public:
        InterfaceButton():Button("Open plugin interface"){setButtonText({});setWantsKeyboardFocus(true);}
        void paintButton(juce::Graphics&,bool,bool) override;
    };
    std::array<InterfaceButton,inserts::slots> editorButtons;
    std::array<bool,4> extraInserts {};
    std::unique_ptr<ControlGraphics> graphics;
    int adventureTick=0;
    int meterHover=-1;
    juce::Image screen {juce::Image::RGB,480,300,true};
    juce::Image frame {juce::Image::RGB,frameWidth,frameHeight,true};
    juce::Rectangle<float> viewport;
    std::array<CompanionProcessor::ModulationDisplay,8> modulationIndicators {};
    companion::ActivityVisuals visuals;
    uint64_t displayedPartSwitch=0;
    double partFlashStart=0;
    double visualTime=0;
    bool home=false,noteHeld=false;
    std::array<std::array<int,3>,2> modSectionPages {};
    std::array<std::array<int,3>,4> nativeSectionPages {};
    std::array<bool,2> lfoPreview {{true,true}};
    int dragSlot=-1,dragPoint=-1,noteChannel=1;
    float dragValue=0;
    juce::Point<int> dragOrigin;
    juce::String toast;
    juce::File lastPluginFolder;
    int toastTicks=0;
    std::unique_ptr<juce::FileChooser> chooser;
    std::unique_ptr<HostedEditorWindow> pluginWindow;
    juce::Component::SafePointer<juce::DialogWindow> utilityWindow;
    juce::Component::SafePointer<juce::DialogWindow> transportWindow;
    juce::Component::SafePointer<juce::DialogWindow> partsWindow;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PixelEditor)
};
