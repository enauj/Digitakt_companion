#include "AdventureView.h"
#include "AdventureArt.h"
#include "AdventureContent.h"
#include "AdventureStory.h"
#include "PixelFont.h"

namespace copperwild
{
using namespace palette;
namespace
{
int index(const juce::var& value,int maximum=2){return juce::jlimit(0,maximum,(int)value);}
int bits(int mask){int n=0;for(int i=0;i<16;++i)if(mask&(1<<i))++n;return n;}


}
void PixelButton::paintButton(juce::Graphics& g,bool hover,bool down)
{
    g.fillAll(juce::Colours::black);g.setColour(!isEnabled()?yellow.withAlpha(.45f):yellow);g.drawRect(getLocalBounds(),getToggleState()||hasKeyboardFocus(true)?2:1);
    if(hover||down){g.setColour(yellow.withAlpha(.10f));g.fillRect(getLocalBounds().reduced(2));g.setColour(yellow);}
    float scale=getHeight()/18.f;g.addTransform(juce::AffineTransform::scale(scale));int w=juce::roundToInt(getWidth()/scale);
    auto label=getButtonText().isEmpty()?getName():getButtonText();int available=juce::jmax(1,(w-8+1)/6);
    if(label.length()>available&&available>=4)label=label.substring(0,available-3)+"...";
    if(label=="i")pixels::text(g,label,w/2-2,textY,1,true);else pixels::centred(g,label,w/2,textY,1,available);
}
DoorButton::DoorButton():PixelButton("Copperwild / open the circuitry")
{
    setTooltip("Copperwild - a world inside your recordings");
    (void)assets::icon(); // Prepare before a native host enters its paint callback.
}
void DoorButton::paintButton(juce::Graphics& g,bool hover,bool)
{
    g.fillAll(juce::Colours::black);g.setImageResamplingQuality(juce::Graphics::lowResamplingQuality);
    g.drawImageWithin(assets::icon(),1,1,getWidth()-2,getHeight()-2,juce::RectanglePlacement::centred);
    if(hover||hasKeyboardFocus(true)){g.setColour(yellow);g.drawRect(getLocalBounds());}
}
void SlimButton::paintButton(juce::Graphics& original,bool hover,bool)
{
    const float frameScale=getHeight()/(float)hitHeight;
    const auto box=getLocalBounds().toFloat().reduced(0.f,frameScale);
    original.setColour(getToggleState()?yellow:juce::Colours::black);
    original.fillRect(box);
    original.setColour(hover||hasKeyboardFocus(true)?yellow:yellow.withAlpha(.75f));
    original.drawRect(box);
    if(getToggleState())original.setColour(juce::Colours::black);

    auto label=getButtonText();
    if(icon!=nullptr)
    {
        constexpr int iconSize=13,gap=4;
        constexpr float iconScale=.8f;
        const int textWidth=6*label.length()-1;
        const int iconWidth=11;
        const int groupWidth=iconWidth+gap+textWidth;
        const float scale=juce::jmin(frameScale,(getWidth()-2*frameScale)/(groupWidth+8));
        juce::Graphics::ScopedSaveState saved(original);
        original.addTransform(juce::AffineTransform::scale(scale).translated(
            (getWidth()-groupWidth*scale)*.5f,(getHeight()-7*scale)*.5f));
        for(int y=0;y<iconSize;++y)
            for(int x=0;x<iconSize;++x)
                if((*icon)[(size_t)y]&(1u<<(iconSize-1-x)))
                    original.fillRect(x*iconScale,(7.f-iconSize*iconScale)*.5f+y*iconScale,iconScale,iconScale);
        pixels::text(original,label,iconWidth+gap,0);
        return;
    }
    // Give long labels room inside wide shortcuts, even at taller heights.
    const float textScale=juce::jmin(frameScale,getWidth()/(6.f*label.length()+12.f));
    juce::Graphics::ScopedSaveState saved(original);
    original.addTransform(juce::AffineTransform::scale(textScale)
                              .translated(0.f,(getHeight()-8*textScale)*.5f));
    const int width=juce::roundToInt(getWidth()/textScale);
    pixels::centred(original,label,width/2,0,1,juce::jmax(1,(width-11)/6));
}
ItemButton::ItemButton(const juce::String& label):PixelButton(label)
{
    addAndMakeVisible(info);info.setName("Item information");info.setTitle("Read selected equipment description");info.setButtonText("i");setTooltip("Click or scroll to cycle owned items; i reads the description");info.setTooltip("Read the currently equipped item description");
    onClick=[this]{if(cycleAllowed&&onStep)onStep(1);};
}
void ItemButton::resized(){int w=juce::roundToInt(getHeight()*24.f/18.f);info.setBounds(getWidth()-w,0,w,getHeight());}
void ItemButton::paintButton(juce::Graphics& original,bool hover,bool down)
{
    original.fillAll(juce::Colours::black);original.setColour(cycleAllowed?yellow:yellow.withAlpha(.45f));original.drawRect(getLocalBounds(),1);
    float scale=getHeight()/18.f;juce::Graphics::ScopedSaveState saved(original);original.addTransform(juce::AffineTransform::scale(scale));auto& g=original;
    int w=juce::roundToInt(getWidth()/scale),labelWidth=w-24;
    if(cycleAllowed&&(hover||down)){g.setColour(yellow.withAlpha(.10f));g.fillRect(1,1,labelWidth-1,16);}
    if(hasKeyboardFocus(false)){g.setColour(yellow);g.drawRect(2,2,labelWidth-4,14);}
    auto label=getButtonText();
    int available=juce::jmax(1,(labelWidth-16+1)/6);if(label.length()>available&&available>=4)label=label.substring(0,available-3)+"...";
    g.setColour(cycleAllowed?yellow:yellow.withAlpha(.45f));pixels::centred(g,label,labelWidth/2,5,1,available);
}
void ItemButton::mouseWheelMove(const juce::MouseEvent&,const juce::MouseWheelDetails& wheel)
{
    double now=juce::Time::getMillisecondCounterHiRes();if(!cycleAllowed||!onStep||std::abs(wheel.deltaY)<.01f||now-lastWheel<120)return;
    lastWheel=now;onStep(wheel.deltaY<0?1:-1);
}
AdventureView::AdventureView(std::shared_ptr<Service> s):service(std::move(s))
{
    setOpaque(true);setWantsKeyboardFocus(true);setTitle("Copperwild expedition");
    for(int i=0;i<(int)landscapeCache.size();++i)landscapeCache[(size_t)i]=assets::location(i);
    landscapeCache[2]=juce::Image(juce::Image::RGB,196,76,true,juce::SoftwareImageType());
    {juce::Graphics g(landscapeCache[2]);g.addTransform(juce::AffineTransform::translation(0.f,-23.f));art::landscape(g,2,0,false);}
    for(int i=0;i<4;++i){addAndMakeVisible(navigation[(size_t)i]);navigation[(size_t)i].onClick=[this,i]{setPage(i);};}
    for(int i=0;i<3;++i)
    {
        auto& item=equipment[(size_t)i];addChildComponent(item);item.setComponentID("equipment-cycle-"+juce::String(i));item.info.setComponentID("equipment-info-"+juce::String(i));
        item.onStep=[this,i](int direction){if(!recording)service->cycleEquipment(i,direction);};item.info.onClick=[this,i]{showEquipment(i);};
        for(auto* button:{&disciplines[(size_t)i],&rows[(size_t)i]})addChildComponent(*button);
        disciplines[(size_t)i].onClick=[this,i]{showDiscipline(i);};
        rows[(size_t)i].onClick=[this,i]{if(detail==Detail::calling){if(!recording){service->selectClass(i);detail=Detail::none;layoutControls();repaint();}return;}if(detail==Detail::choices)chooseApproach(i);};
    }
    for(int i=0;i<4;++i){addChildComponent(engines[(size_t)i]);engines[(size_t)i].setComponentID("practice-"+juce::String(i));engines[(size_t)i].onClick=[this,i]{showDiscipline(i,true);};}
    for(auto* b:{&previous,&next,&folder,&enabled,&profession,&travel,&placePrevious,&placeNext,&save,&load,&exportSave,&importSave,&back,&readerPrev,&readerNext,&primary,&findings,&itemLog,&readIntro,&pending})addChildComponent(*b);
    placePrevious.setComponentID("place-previous");placeNext.setComponentID("place-next");travel.setComponentID("expedition-travel");
    placePrevious.setTitle("View previous discovered place");placeNext.setTitle("View next discovered place");
    placePrevious.setTooltip("Browse known scenery in this region; expedition destination stays the same");placeNext.setTooltip(placePrevious.getTooltip());
    placePrevious.onClick=[this]{browseLocation(-1);};placeNext.onClick=[this]{browseLocation(1);};
    previous.onClick=[this]{journalIndex=juce::jmax(0,journalIndex-1);note.clear();layoutControls();repaint();};next.onClick=[this]{journalIndex=juce::jmin(profile["journal"].size()-1,journalIndex+1);note.clear();layoutControls();repaint();};
    folder.onClick=[this]{auto path=profile["journal"][journalIndex]["folder"].toString();if(juce::File::isAbsolutePath(path)&&juce::File(path).isDirectory())juce::File(path).startAsProcess();else{note="TAKE FOLDER MOVED OR UNAVAILABLE";repaint();}};
    enabled.onClick=[this]{service->setEnabled(!service->enabled());};profession.onClick=[this]{showCallings();};profession.setTooltip("Equipped class for your next expedition");profession.setComponentID("equipped-class");itemLog.setComponentID("item-log");
    travel.onClick=[this]{int available=unlockedRegions((double)profile["seconds"],juce::jmax(1,(int)profile["legacyRegions"]));service->selectRegion((index(profile["region"])+1)%available);};
    save.onClick=[this]{requestName(false);};load.onClick=[this]{openLibrary();};exportSave.onClick=[this]{chooseCharacterFile(false);};importSave.onClick=[this]{chooseCharacterFile(true);};
    back.onClick=[this]{detail=Detail::none;waitingChoice=false;note.clear();layoutControls();repaint();};
    readerPrev.onClick=[this]{readerPage=juce::jmax(0,readerPage-1);layoutControls();repaint();};readerNext.onClick=[this]{++readerPage;layoutControls();repaint();};
    primary.onClick=[this]
    {
        if(readerPage+1<(readerLines.size()+3)/4){++readerPage;layoutControls();repaint();return;}
        if(detail==Detail::intro){if(!(bool)profile["narrative"]["introSeen"])service->acknowledgeIntro(profile["id"].toString());detail=Detail::none;}
        else if(detail==Detail::finding)detail=Detail::choices;
        layoutControls();repaint();
    };
    auto intro=[this]{detail=Detail::intro;setReader("THE COPPERWILD",content::intro);layoutControls();repaint();};readIntro.onClick=intro;
    itemLog.onClick=[this]{showItemLog();};findings.onClick=[this]{showFinding();};pending.onClick=[this]{auto route=pendingRoute();auto id=findingPending()||route<0?sourceEntry():profile["journal"][route]["id"].toString();for(int i=0;i<profile["journal"].size();++i)if(profile["journal"][i]["id"].toString()==id){journalIndex=i;break;}setPage(2);showFinding();};setPage(0);
}
void AdventureView::setPage(int value){page=juce::jlimit(0,3,value);detail=Detail::none;note.clear();followDiscovery();layoutControls();repaint();}
int AdventureView::displayedLandscape() const {return selectedPlaces[(size_t)index(profile["region"])];}
void AdventureView::updateLocations(bool changedCharacter)
{
    for(int region=0;region<3;++region)
    {
        auto places=locations::available(profile,region);bool added=false;
        for(int place:places)if(!knownPlaces[(size_t)region].contains(place))added=true;
        knownPlaces[(size_t)region]=places;
        if(changedCharacter||!places.contains(selectedPlaces[(size_t)region]))selectedPlaces[(size_t)region]=region;
        if(changedCharacter)pendingPlaces[(size_t)region]=-1;
        if(added||changedCharacter)pendingPlaces[(size_t)region]=locations::latest(profile,region);
    }
}
void AdventureView::followDiscovery()
{
    int region=index(profile["region"]);auto& pending=pendingPlaces[(size_t)region];
    if(!recording&&page==0&&detail==Detail::none&&pending>=0){selectedPlaces[(size_t)region]=pending;pending=-1;}
}
void AdventureView::browseLocation(int direction)
{
    int region=index(profile["region"]);const auto& places=knownPlaces[(size_t)region];if(places.size()<2)return;
    int position=places.indexOf(displayedLandscape());selectedPlaces[(size_t)region]=places[(position+(direction<0?-1:1)+places.size())%places.size()];
    // Browsing is presentation only: no service command, profile write or award.
    pendingPlaces[(size_t)region]=-1;layoutControls();repaint();
}
void AdventureView::resized(){layoutControls();}
void AdventureView::layoutControls()
{
    // Do not hide and re-show active buttons on the refresh timer: visibility
    // changes reset JUCE's mouse-down state, cancelling clicks before mouse-up.
    std::array<juce::Component*,40> shown {};int count=0;
    float sx=getWidth()/(float)width,sy=getHeight()/(float)height;auto place=[&](juce::Component& c,int x,int y,int w,int h){c.setBounds(juce::roundToInt(x*sx),juce::roundToInt(y*sy),juce::roundToInt(w*sx),juce::roundToInt(h*sy));shown[(size_t)count++]=&c;c.setVisible(true);};
    auto finish=[&]{for(auto* child:getChildren())child->setVisible(std::find(shown.begin(),shown.begin()+count,child)!=shown.begin()+count);};
    int x=0;for(int i=0;i<4;++i){place(navigation[(size_t)i],x,0,i==3?116:114,18);x+=116;navigation[(size_t)i].setToggleState(page==i,juce::dontSendNotification);}
    if(detail==Detail::none)
    {
        if(page==0)
        {
            place(placePrevious,0,103,24,18);place(placeNext,28,103,24,18);bool several=knownPlaces[(size_t)index(profile["region"])].size()>1;placePrevious.setEnabled(several);placeNext.setEnabled(several);
            place(travel,280,103,184,18);if(findingPending()||pendingRoute()>=0){pending.setButtonText("FINDINGS >");place(pending,146,103,128,18);}
        }
        if(page==1)
        {
            for(int i=0;i<3;++i){place(equipment[(size_t)i],108,27+i*23,220,18);equipment[(size_t)i].cycleAllowed=!recording;place(disciplines[(size_t)i],338,26+i*17,126,15);}
            constexpr int starts[]={100,180,276,386},widths[]={76,92,106,78};for(int i=0;i<4;++i)place(engines[(size_t)i],starts[i],103,widths[i],18);
            place(profession,0,103,96,18);profession.setEnabled(!recording);
        }
        if(page==2){place(previous,0,103,25,18);place(next,29,103,25,18);place(folder,288,103,176,18);place(itemLog,172,103,112,18);if(profile["journal"][journalIndex]["story"].isObject()||profile["journal"][journalIndex]["finding"].isObject()||((double)profile["seconds"]>=120&&profile["journal"][journalIndex]["id"].toString()==sourceEntry()))place(findings,58,103,110,18);}
        if(page==3){place(enabled,124,31,216,18);place(save,12,56,104,18);place(load,124,56,104,18);place(exportSave,236,56,104,18);place(importSave,348,56,104,18);place(readIntro,12,99,156,18);}
        finish();return;
    }
    int pages=juce::jmax(1,(readerLines.size()+3)/4);readerPage=juce::jlimit(0,pages-1,readerPage);
    place(back,8,99,150,18);back.setButtonText(detail==Detail::finding||detail==Detail::choices?"LEAVE FOR LATER":"RETURN");
    if(detail==Detail::calling)
    {
        for(int i=0;i<3;++i){rows[(size_t)i].setButtonText(juce::String(content::callingNames[(size_t)i])+(index(profile["class"])==i?" / SELECTED":""));rows[(size_t)i].setToggleState(index(profile["class"])==i,juce::dontSendNotification);rows[(size_t)i].setEnabled(!recording);place(rows[(size_t)i],8+i*150,47,146,18);}finish();return;
    }
    if(detail==Detail::choices)
    {
        for(int i=0;i<3;++i){rows[(size_t)i].setButtonText(content::traceActions[(size_t)i]);rows[(size_t)i].setToggleState(false,juce::dontSendNotification);rows[(size_t)i].setEnabled(!recording&&!waitingChoice&&firstTraceSource(profile,i)>=0);place(rows[(size_t)i],8,36+i*21,448,18);}finish();return;
    }
    if(pages>1){place(readerPrev,164,99,26,18);place(readerNext,194,99,26,18);readerPrev.setEnabled(readerPage>0);readerNext.setEnabled(readerPage+1<pages);}
    if(detail==Detail::intro||detail==Detail::finding){place(primary,274,99,182,18);primary.setButtonText(readerPage+1<pages?"NEXT PAGE >":detail==Detail::intro?((bool)profile["narrative"]["introSeen"]?"RETURN":"FOLLOW THE TRACE"):"CHOOSE AN APPROACH >");primary.setEnabled(readerPage+1<pages||detail!=Detail::intro||!recording);}
    finish();
}
void AdventureView::setReader(const juce::String& title,const juce::String& body,const juce::String& context)
{
    note.clear();readerTitle=title;readerBody=body;readerContext=context;readerStat.clear();readerLines.clear();readerPage=0;
    int columns=74;juce::StringArray paragraphs;paragraphs.addLines(body);
    for(auto paragraph:paragraphs){if(paragraph.trim().isEmpty()){readerLines.add("");continue;}juce::String line;for(auto word:juce::StringArray::fromTokens(paragraph," ","")){if(line.length()+word.length()+1>columns&&line.isNotEmpty()){readerLines.add(line);line.clear();}while(word.length()>columns){readerLines.add(word.substring(0,columns));word=word.substring(columns);}if(line.isNotEmpty())line+=" ";line+=word;}if(line.isNotEmpty())readerLines.add(line);}
}
void AdventureView::showDiscipline(int which,bool engine)
{
    which=juce::jlimit(0,engine?3:2,which);detail=Detail::reader;setReader(engine?content::engineTitles[(size_t)which]:content::disciplineTitles[(size_t)which],engine?content::engineText[(size_t)which]:content::disciplineText[(size_t)which]);
    double xp=(double)profile[engine?"engines":"skills"][which];readerStat="RANK "+juce::String(skillRank(xp))+" / "+juce::String(xp,1)+" XP";
    readerContext=engine?(which==3?juce::String("RECORDED HOSTED-INSTRUMENT USE"):"RECORDED "+juce::String(content::engineNames[(size_t)which])+" USE"):which==0?"TRAINED BY CURVE 1":which==1?"TRAINED BY CURVE 2":"TRAINED BY APPLIED MIDI CC";if(engine){readerContext+=" / SLOTS ";for(int i=0;i<4;++i)readerContext+=juce::String(i+1)+":"+juce::String((double)profile["slots"][i],1)+" ";}layoutControls();repaint();
}
void AdventureView::showEquipment(int slot)
{
    refresh(recording,seconds); // Read the worker's latest committed selection, even between UI ticks.
    itemSlot=juce::jlimit(0,2,slot);previewItem=index(profile["equipped"][itemSlot],itemCount-1);detail=Detail::item;setReader(items[(size_t)previewItem].name,content::itemLore[(size_t)previewItem],content::itemUses[(size_t)previewItem]);layoutControls();repaint();
}
void AdventureView::showItemLog()
{
    detail=Detail::log;auto events=story::itemLog(profile);setReader("ITEM LOG / NEWEST FIRST","","SAVED FINDS, DUPLICATES AND STORY GIFTS");
    for(auto event:events)
    {
        auto date=event["date"].toString().replaceCharacter('T',' ');readerLines.add((date.isEmpty()?juce::String():date+" / ")+event["reason"].toString());
        int item=index(event["item"],itemCount-1),low=(int)event["low"],high=(int)event["high"];
        readerLines.add("+"+juce::String((int)event["count"])+" "+items[(size_t)item].name+" / GRADE "+juce::String(low)+(high>low?"-"+juce::String(high):juce::String()));
    }
    if(readerLines.isEmpty())readerLines.add("NO SAVED FINDS YET. RECORD A TAKE TO EXPLORE.");layoutControls();repaint();
}

void AdventureView::showCallings(){detail=Detail::calling;note.clear();layoutControls();repaint();}
int AdventureView::pendingRoute() const
{
    if(pendingRevision==revision)return pendingRouteIndex;
    pendingRevision=revision;pendingRouteIndex=-1;
    pendingRouteIndex=story::latestNotice(profile);
    return pendingRouteIndex;
}

void AdventureView::entered()
{
    if(service->waitUntilReady()){refresh(recording,seconds);if(detail==Detail::none&&!recording&&!(bool)profile["narrative"]["introSeen"]){detail=Detail::intro;setReader("THE COPPERWILD",content::intro);layoutControls();repaint();}}
}
juce::String AdventureView::sourceEntry() const
{
    if(!profile["journal"].isArray())return {};double elapsed=0;for(auto& entry:*profile["journal"].getArray()){elapsed+=(double)entry["seconds"];if(elapsed+1e-6>=120)return entry["id"].toString();}return profile["journal"].size()>0?profile["journal"][profile["journal"].size()-1]["id"].toString():juce::String();
}
bool AdventureView::findingPending() const{return (double)profile["seconds"]>=120&&sourceEntry().isNotEmpty()&&!profile["narrative"]["choices"]["first_trace"].isObject();}
void AdventureView::showFinding()
{
    auto encounter=profile["journal"][journalIndex]["finding"];
    if(encounter.isObject())
    {
        detail=Detail::result;int route=index(encounter["route"]);auto carried=profile["journal"][journalIndex]["kit"];juce::String pack;
        for(int slot=0;slot<3;++slot){if(slot)pack+=" / ";pack+=items[(size_t)index(carried[slot],itemCount-1)].name;}
        if(encounter["site"].isString())service->acknowledgeFinding(profile["id"].toString(),profile["journal"][journalIndex]["id"].toString());
        setReader(encounter["title"].isString()?encounter["title"].toString():juce::String(content::routeTitles[(size_t)route]),encounter["text"].toString()+(profile["journal"][journalIndex]["annotation"].isString()?"\n\n"+profile["journal"][journalIndex]["annotation"].toString():juce::String()),"BROUGHT: "+pack);layoutControls();repaint();return;
    }
    auto result=profile["narrative"]["choices"]["first_trace"];detail=result.isObject()?Detail::result:Detail::finding;setReader("A PATH UNDER ROOTS",result.isObject()?result["text"].toString():juce::String(content::firstTrace),result.isObject()?"RECORDED IN JOURNAL":"");layoutControls();repaint();
}
void AdventureView::chooseApproach(int which)
{
    if(recording||waitingChoice||!findingPending())return;waitingChoice=true;service->resolveFirstTrace(profile["id"].toString(),which);layoutControls();repaint();
}
void AdventureView::drawDetail(juce::Graphics& g)
{
    auto text=[&](juce::String t,int x,int y){g.setColour(yellow);pixels::text(g,t,x,y,1);};
    if(detail==Detail::calling){text("CHOOSE YOUR CLASS FOR THE NEXT EXPEDITION",8,25);text("ONE TOOL / ONE WRAP / ONE RELIC",8,77);text(recording?"PACK IS FIXED UNTIL THIS TAKE ENDS":"SELECT HERE; PREPARE YOUR KIT ON CHARACTER",8,88);return;}
    if(detail==Detail::choices){text("A PATH UNDER ROOTS",8,25);text(waitingChoice?"SAVING CHOICE":recording?"AFTER THIS TAKE":note.substring(0,34),250,25);return;}
    text(readerTitle.substring(0,44),8,25);
    if(detail==Detail::item){text("GRADE "+juce::String((int)profile["grades"][previewItem])+" / +"+juce::String(itemPower(previewItem,juce::jmax(1,(int)profile["grades"][previewItem]))),8,34);}
    else if(readerStat.isNotEmpty())text(readerStat,300,25);
    if(readerLines.size()>4)text(juce::String(readerPage+1)+" / "+juce::String((readerLines.size()+3)/4),420,25);
    for(int i=0;i<4;++i){int n=readerPage*4+i;if(n<readerLines.size())text(readerLines[n],8,(detail==Detail::item?42:40)+i*11);}
    text((note.isNotEmpty()?note:readerContext).substring(0,74),8,84);
}
void AdventureView::requestName(bool createNew)
{
    auto* alert=new juce::AlertWindow(createNew?"New scavenger":"Save scavenger","Name your local character. Completed progress is saved.",juce::MessageBoxIconType::NoIcon,this);
    alert->addTextEditor("name",createNew?"TRACEWALKER":profile["name"].toString(),"Name");alert->getTextEditor("name")->setInputRestrictions(32);
    alert->addButton(createNew?"Create":"Save",1,juce::KeyPress(juce::KeyPress::returnKey));alert->addButton("Cancel",0,juce::KeyPress(juce::KeyPress::escapeKey));
    alert->enterModalState(true,juce::ModalCallbackFunction::create([safe=juce::Component::SafePointer<AdventureView>(this),alert,createNew](int result){if(!safe||result!=1)return;auto name=alert->getTextEditorContents("name");if(createNew)safe->service->newCharacter(name);else safe->service->saveCharacter(name);}),true);
}
void AdventureView::openLibrary()
{
    juce::PopupMenu menu;menu.addItem(1,"New scavenger...");menu.addSeparator();auto characters=profile["characters"].clone();
    if(characters.isArray())for(int i=0;i<characters.size();++i)menu.addItem(100+i,characters[i]["name"].toString()+" / LV "+juce::String(level((double)characters[i]["xp"])));
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&load),[safe=juce::Component::SafePointer<AdventureView>(this),characters](int choice){if(!safe)return;if(choice==1)safe->requestName(true);if(choice>=100&&choice-100<characters.size())safe->service->restoreCharacter(juce::File(characters[choice-100]["file"].toString()));});
}
void AdventureView::chooseCharacterFile(bool importing)
{
    if(chooser)return;auto base=juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
    chooser=std::make_unique<juce::FileChooser>(importing?"Import Copperwild character":"Export Copperwild character",importing?base:base.getChildFile(profile["name"].toString()+".copperwild.json"),"*.json",true);
    int flags=juce::FileBrowserComponent::canSelectFiles|(importing?juce::FileBrowserComponent::openMode:juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::warnAboutOverwriting);
    chooser->launchAsync(flags,[safe=juce::Component::SafePointer<AdventureView>(this),importing](const juce::FileChooser& file){if(!safe)return;auto selected=file.getResult();if(selected!=juce::File()){if(importing)safe->service->importCharacter(selected);else safe->service->exportCharacter(selected.withFileExtension("json"));}safe->chooser.reset();});
}
void AdventureView::refresh(bool live,double elapsed)
{
    recording=live;seconds=elapsed;
    if(revision!=service->revision())
    {
        auto observed=service->revision();auto oldId=profile["id"].toString();int oldSize=profile["journal"].size();profile=service->snapshot();revision=observed;
        updateLocations(oldId!=profile["id"].toString());
        if(oldId!=profile["id"].toString()||journalIndex<0||journalIndex==oldSize-1)journalIndex=profile["journal"].size()-1;
        if(oldId.isNotEmpty()&&oldId!=profile["id"].toString()){detail=Detail::none;waitingChoice=false;}
        if(detail==Detail::none||waitingChoice)note=service->status();
        if(waitingChoice&&profile["narrative"]["choices"]["first_trace"].isObject()){waitingChoice=false;showFinding();}else if(waitingChoice&&note.isNotEmpty())waitingChoice=false;
        enabled.setButtonText(service->enabled()?"PROGRESS: ON":"PROGRESS: OFF");
        profession.setButtonText(juce::String(content::callingNames[(size_t)index(profile["class"])])+" >");profession.setTitle("Equipped class: "+juce::String(content::callingNames[(size_t)index(profile["class"])]));
        for(int i=0;i<3;++i){int item=index(profile["equipped"][i],itemCount-1),grade=juce::jmax(1,(int)profile["grades"][item]);equipment[(size_t)i].setButtonText(juce::String(i==0?"TOOL / ":i==1?"WRAP / ":"RELIC / ")+items[(size_t)item].name+(grade>1?" +"+juce::String(grade):"")+" >");}
        for(int i=0;i<3;++i)disciplines[(size_t)i].setButtonText(juce::String(i==0?"WEAVING ":i==1?"CHANNELING ":"LISTENING ")+juce::String(skillRank((double)profile["skills"][i]))+" >");
        for(int i=0;i<4;++i)engines[(size_t)i].setButtonText(juce::String(i==2?"FREQ MOD":content::engineNames[(size_t)i])+" "+juce::String(skillRank((double)profile["engines"][i]))+" >");
        int available=unlockedRegions((double)profile["seconds"],juce::jmax(1,(int)profile["legacyRegions"]));travel.setEnabled(available>1);travel.setButtonText(available>1?"TRAVEL / "+juce::String(available)+" >":"NEXT RUIN: 2 HOURS");
    }
    followDiscovery();previous.setEnabled(journalIndex>0);next.setEnabled(journalIndex+1<profile["journal"].size());folder.setEnabled(journalIndex>=0);load.setEnabled(!recording);importSave.setEnabled(!recording);layoutControls();repaint();
}
void AdventureView::drawCharacter(juce::Graphics& g,int x,int y,int scale)
{
    std::array<int,3> gear {};for(int i=0;i<3;++i)gear[(size_t)i]=index(profile["equipped"][i],itemCount-1);art::character(g,x,y,scale,index(profile["class"]),gear,0,false);
}
void AdventureView::drawWorld(juce::Graphics& g)
{
    auto text=[&](juce::String s,int x,int y){g.setColour(yellow);pixels::text(g,s,x,y,1);};
    int region=index(profile["region"]);double progress=(double)profile["regionProgress"][region];auto e=encounter(progress);
    const auto& place=locations::places[(size_t)displayedLandscape()];const auto& background=landscapeCache[(size_t)displayedLandscape()];
    {juce::Graphics::ScopedSaveState scope(g);g.setImageResamplingQuality(juce::Graphics::lowResamplingQuality);g.drawImageAt(background,0,23);}
    text(place.title,204,26);g.setColour(yellow.withAlpha(.60f));pixels::text(g,"REGION / "+juce::String(regions[(size_t)region].name),204,38,1);
    juce::String line;int y=50;for(auto word:juce::StringArray::fromTokens(place.description," ","")){if(line.length()+word.length()+1>43){text(line,204,y);line.clear();y+=10;}if(line.isNotEmpty())line+=" ";line+=word;}text(line,204,y);
    double mapped=juce::jlimit(0.,1.,(progress-depthDistance((double)e.bosses))/(depthDistance((double)e.bosses+1.)-depthDistance((double)e.bosses)));
    text((recording?"ROAMING "+juce::String(seconds,1)+" SEC":service->enabled()?"CAMP / LV "+juce::String(level((double)profile["xp"])):"PROGRESS OFF")+" / PATH "+juce::String((int)std::floor(mapped*100))+"%",204,73);
    g.setColour(shadow);g.fillRect(204,86,260,3);g.setColour(yellow);g.fillRect(204,86,juce::roundToInt(mapped*260),3);
    double remaining=std::max(0.,lootInterval((juce::int64)profile["lootRoll"])-(double)profile["lootCarry"]);int total=(int)std::ceil(remaining);text(note.isNotEmpty()?note.substring(0,43):"NEXT FIND / "+juce::String(total/60)+":"+juce::String(total%60).paddedLeft('0',2)+" REC",204,93);
    const auto& places=knownPlaces[(size_t)region];text("PLACE "+juce::String(juce::jmax(0,places.indexOf(displayedLandscape()))+1)+"/"+juce::String(juce::jmax(1,places.size())),60,108);
}
void AdventureView::paint(juce::Graphics& original)
{
    original.fillAll(juce::Colours::black);juce::Graphics::ScopedSaveState saved(original);original.addTransform(juce::AffineTransform::scale(getWidth()/(float)width,getHeight()/(float)height));auto& g=original;
    auto text=[&](juce::String s,int x,int y){g.setColour(yellow);pixels::text(g,s,x,y,1);};
    if(detail!=Detail::none){drawDetail(g);return;}
    if(page==0)drawWorld(g);
    if(page==1)
    {
        drawCharacter(g,23,25,2);text("LV "+juce::String(level((double)profile["xp"])),396,78);
        int power=0;for(int i=0;i<3;++i){int item=index(profile["equipped"][i],itemCount-1);power+=itemPower(item,(int)profile["grades"][item]);}text("GEAR +"+juce::String(power),338,78);
        text("CLASS",0,92);text(note.isNotEmpty()?note.substring(0,59):"ENGINE PRACTICE",108,92);
    }
    if(page==2)
    {
        if(journalIndex<0)text("YOUR FIRST SAVED TAKE BEGINS THE JOURNAL",8,43);
        else
        {
            auto j=profile["journal"][journalIndex];text("EXPEDITION "+juce::String(journalIndex+1)+" / "+juce::String(profile["journal"].size())+"   "+j["date"].toString().substring(0,19).replaceCharacter('T',' '),8,26);
            text(juce::String(regions[(size_t)index(j["region"])].name)+" / "+content::callingNames[(size_t)index(j["class"])]+"  +"+juce::String((double)j["xp"],1)+" XP",8,40);
            text("WEAVE +"+juce::String((double)j["skills"][0],1)+"  CHANNEL +"+juce::String((double)j["skills"][1],1)+"  LISTEN +"+juce::String((double)j["skills"][2],1),8,54);
            juce::String loot;if(j["loot"].isArray())for(auto& i:*j["loot"].getArray())loot+=juce::String(items[(size_t)index(i,itemCount-1)].name)+"  ";text("ENCOUNTERS "+j["defeated"].toString()+" / "+(loot.isEmpty()?"THE PATH CONTINUES":loot.substring(0,44)),8,68);
            text(note.isNotEmpty()?note.substring(0,74):"TRACE ROOMS +"+juce::String(bits((int)j["discoveries"]))+" / "+juce::String((double)j["seconds"],1)+" RECORDED SEC",8,82);
            juce::String sightings;if(j["sightings"].isArray())for(auto& kind:*j["sightings"].getArray()){if(sightings.isNotEmpty())sightings+=" / ";sightings+=regions[(size_t)index(j["region"])].creatures[(size_t)index(kind)];}
            if(sightings.isNotEmpty())text("SIGHTED / "+sightings,8,92);
        }
    }
    if(page==3)text(note.isNotEmpty()?note.substring(0,70):"ACTIVE: "+profile["name"].toString(),12,82);
}
bool AdventureView::keyPressed(const juce::KeyPress& k){if(k==juce::KeyPress::escapeKey){if(detail!=Detail::none){detail=Detail::none;layoutControls();repaint();}else if(onClose)onClose();return true;}return false;}
}
