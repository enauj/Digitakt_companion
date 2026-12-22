#pragma once
#include "AdventureService.h"
#include "ShortcutIcons.h"
#include "AdventureLocations.h"

namespace copperwild
{
class PixelButton : public juce::Button
{
public:
    explicit PixelButton(const juce::String& title,int labelY=5):Button(title),textY(labelY){setWantsKeyboardFocus(true);}
    void paintButton(juce::Graphics&,bool,bool) override;
private:
    int textY;
};
class DoorButton final : public PixelButton
{
public:
    DoorButton();
    void paintButton(juce::Graphics&,bool,bool) override;
};
class SlimButton final : public PixelButton
{
public:
    explicit SlimButton(const juce::String& label):PixelButton(label){}
    void paintButton(juce::Graphics&,bool,bool) override;
    void setIcon(const shortcutIcons::Icon* next)
    {
        if(icon!=next){icon=next;repaint();}
    }
    static constexpr int hitHeight=14,inkHeight=12;
private:
    const shortcutIcons::Icon* icon=nullptr;
};
// The description target is a separate child: clicking it never cycles the pack.
class ItemButton final : public PixelButton
{
public:
    explicit ItemButton(const juce::String& label);
    void paintButton(juce::Graphics&,bool,bool) override;
    void resized() override;
    void mouseWheelMove(const juce::MouseEvent&,const juce::MouseWheelDetails&) override;
    PixelButton info {"i"};
    std::function<void(int)> onStep;
    bool cycleAllowed=true;
private:
    double lastWheel=0;
};
class AdventureView final : public juce::Component
{
public:
    explicit AdventureView(std::shared_ptr<Service>);
    void paint(juce::Graphics&) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress&) override;
    void refresh(bool recording,double seconds);
    void setPage(int);
    void entered();
    void showDiscipline(int,bool engine=false);
    void showEquipment(int);
    void showFinding();
    void showCallings();
    void showItemLog();
    int currentPage() const {return page;}
    int displayedLandscape() const;
    int describedEquipment() const {return detail==Detail::item?previewItem:-1;}
    std::function<void()> onClose;
    static constexpr int width=464,height=123;
private:
    void layoutControls();
    void setReader(const juce::String& title,const juce::String& body,const juce::String& context={});
    void drawDetail(juce::Graphics&);
    void chooseApproach(int);
    juce::String sourceEntry() const;
    bool findingPending() const;
    int pendingRoute() const;
    void drawCharacter(juce::Graphics&,int x,int y,int scale);
    void drawWorld(juce::Graphics&);
    void updateLocations(bool changedCharacter);
    void followDiscovery();
    void browseLocation(int direction);
    void requestName(bool createNew);
    void openLibrary();
    void chooseCharacterFile(bool importing);
    std::shared_ptr<Service> service;
    juce::var profile;
    std::array<juce::Image,7> landscapeCache; // Small CPU images prepared before native paint.
    std::array<juce::Array<int>,3> knownPlaces;
    std::array<int,3> selectedPlaces {{0,1,2}},pendingPlaces {{-1,-1,-1}};
    uint64_t revision=~uint64_t(0);
    std::array<PixelButton,4> navigation {{PixelButton("WORLD"),PixelButton("CHARACTER"),PixelButton("JOURNAL"),PixelButton("SETTINGS")}};
    std::array<ItemButton,3> equipment {{ItemButton("TOOL"),ItemButton("WRAP"),ItemButton("RELIC")}};
    PixelButton previous {"<"},next {">"},folder {"OPEN TAKE FOLDER"},enabled {"BACKGROUND PROGRESS"};
    PixelButton profession {"CALLING"},travel {"TRAVEL"};
    PixelButton placePrevious {"<"},placeNext {">"};
    PixelButton save {"SAVE"},load {"LOAD"},exportSave {"EXPORT"},importSave {"IMPORT"};
    std::array<PixelButton,3> disciplines {{PixelButton("WEAVING"),PixelButton("CHANNELING"),PixelButton("LISTENING")}};
    std::array<PixelButton,4> engines {{PixelButton("SYNTH"),PixelButton("METALLIC"),PixelButton("FREQ MOD"),PixelButton("HOST")}};
    std::array<PixelButton,3> rows {{PixelButton("APPROACH 1"),PixelButton("APPROACH 2"),PixelButton("APPROACH 3")}};
    PixelButton back {"RETURN"},readerPrev {"<"},readerNext {">"},primary {"CONTINUE"},findings {"FINDINGS >"},itemLog {"ITEM LOG >"},readIntro {"READ INTRO"},pending {"JOURNAL / 1 NEW >"};
    enum class Detail {none,reader,item,intro,finding,choices,result,calling,log};
    Detail detail=Detail::none;
    juce::String readerTitle,readerBody,readerContext,readerStat;
    juce::StringArray readerLines;
    int readerPage=0,itemSlot=0,previewItem=0;
    bool waitingChoice=false;
    std::unique_ptr<juce::FileChooser> chooser;
    int page=0,journalIndex=-1;
    mutable uint64_t pendingRevision=~uint64_t(0);
    mutable int pendingRouteIndex=-1;
    bool recording=false;
    double seconds=0;
    juce::String note;
};
}
