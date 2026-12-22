#include "PixelEditor.h"
#include "PartSettings.h"
#include "PixelFont.h"

namespace {
const char* engineNames[]={"Synth","Metallic","FM"};
juce::File presetRoot(){return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("DTX Companion").getChildFile("Presets");}
}
void PixelEditor::stepPart(int direction)
{
    processor.requestPart((processor.parts->target()+direction+16)%16);
    updateNavigation();
}

void PixelEditor::selectPartMenu()
{
    juce::PopupMenu menu;
    const auto current=processor.parts->current.load(),pending=processor.parts->target();
    for(int i=0;i<16;++i)
    {
        auto label="Part "+juce::String(i+1).paddedLeft('0',2);
        const auto name=processor.parts->name(i);
        if(name.isNotEmpty())label+="  "+name;
        if(i==pending&&i!=current)label+=" (queued)";
        menu.addItem(i+1,label,true,i==current);
    }
    menu.addSeparator();
    menu.addItem(17,"Rename current Part...");
    juce::PopupMenu manage;
    for(int i=0;i<16;++i)
    {
        auto label="Part "+juce::String(i+1).paddedLeft('0',2);
        const auto name=processor.parts->name(i);
        if(name.isNotEmpty())label+="  "+name;
        manage.addItem(100+i,label);
    }
    menu.addSubMenu("Manage Parts",manage);
    menu.addItem(18,"Switch timing / Program Change...");
    menu.showMenuAsync(menuOptions().withTargetComponent(&partSelector),
        [safe=juce::Component::SafePointer<PixelEditor>(this),current](int id)
        {
            if(!safe||id==0)return;
            if(id==17)safe->renamePart(current);
            else if(id==18)safe->partSettings();
            else if(id>=100)safe->partMenu(id-100);
            else {safe->processor.requestPart(id-1);safe->updateNavigation();}
        });
}

void PixelEditor::renamePart(int part)
{
    auto* alert=new juce::AlertWindow("Rename Part "+juce::String(part+1).paddedLeft('0',2),
        "Leave the name empty to show only the Part number.",juce::MessageBoxIconType::NoIcon,this);
    alert->addTextEditor("name",processor.parts->name(part),"Name");
    alert->getTextEditor("name")->setInputRestrictions(ProjectParts::maxNameLength);
    alert->addButton("Save",1,juce::KeyPress(juce::KeyPress::returnKey));
    alert->addButton("Cancel",0,juce::KeyPress(juce::KeyPress::escapeKey));
    alert->enterModalState(true,juce::ModalCallbackFunction::create(
        [safe=juce::Component::SafePointer<PixelEditor>(this),alert,part](int result)
        {
            if(!safe||result!=1)return;
            safe->processor.parts->rename(part,alert->getTextEditorContents("name"));
            safe->updateNavigation();
            safe->repaint();
        }),true);
}

void PixelEditor::partSettings()
{
    if(partsWindow){partsWindow->toFront(true);return;}juce::DialogWindow::LaunchOptions o;o.content.setOwned(new PartSettingsPanel(processor));o.content->setLookAndFeel(&settingsStyle);o.dialogTitle="Project parts / Program Change";o.dialogBackgroundColour=juce::Colours::black;o.useNativeTitleBar=true;o.escapeKeyTriggersCloseButton=true;o.componentToCentreAround=this;partsWindow=o.launchAsync();
}
void PixelEditor::partMenu(int part)
{
    juce::PopupMenu menu;menu.addSectionHeader("PART "+juce::String(part+1));menu.addItem(1,"Switch to this part");menu.addItem(2,"Copy current settings here",part!=processor.parts->current.load());menu.addSeparator();menu.addItem(3,"Switch timing / Program Change...");menu.addItem(4,"Rename Part...");
    menu.showMenuAsync(menuOptions(),[safe=juce::Component::SafePointer<PixelEditor>(this),part](int action){if(!safe)return;if(action==1)safe->processor.requestPart(part);if(action==2){const juce::ScopedLock audio(safe->processor.getCallbackLock()),bank(safe->processor.parts->mutex);auto& slot=safe->processor.parts->slots[(size_t)part];slot.settings=safe->processor.partSettings();slot.used=true;safe->toast="COPIED TO PART "+juce::String(part+1);safe->toastTicks=60;}if(action==3)safe->partSettings();if(action==4)safe->renamePart(part);safe->repaint();});
}
void PixelEditor::enginePresetMenu(int track)
{
    juce::PopupMenu menu;menu.addSectionHeader("TRACK "+juce::String(track+1)+" / ENGINE PRESETS");menu.addItem(1,"Save sound as named preset...",!processor.isPluginTrack(track));menu.addItem(2,"Load preset file...");juce::Array<juce::File> files;
    for(int e=0;e<3;++e){juce::PopupMenu group;group.addItem(10+e,"Init "+juce::String(engineNames[e]));auto found=presetRoot().getChildFile(engineNames[e]).findChildFiles(juce::File::findFiles,false,"*.json");found.sort();for(auto file:found){if(files.size()>=256)break;int index=files.size();files.add(file);group.addItem(100+index,file.getFileNameWithoutExtension());}menu.addSubMenu(engineNames[e],group);}
    menu.showMenuAsync(menuOptions(),[safe=juce::Component::SafePointer<PixelEditor>(this),track,files](int action){if(!safe)return;if(action==1||action==2){safe->chooseEnginePreset(track,action==1);return;}juce::var preset;
        if(action>=10&&action<=12){preset=safe->processor.enginePreset(track,"Init "+juce::String(engineNames[action-10]));auto* sound=preset["sound"].getDynamicObject();juce::Array<juce::var> parameters;for(auto* parameter:safe->processor.trackSound[(size_t)track])parameters.add(static_cast<juce::AudioProcessorParameter*>(parameter)->getDefaultValue());sound->setProperty("parameters",parameters);sound->setProperty("engine",action-10);sound->setProperty("mono",false);sound->setProperty("glide",0.);sound->setProperty("fmIndexDecay",0.);sound->setProperty("filterEnvSync",false);sound->setProperty("ampEnvSync",false);sound->setProperty("stages",1);}
        if(action>=100&&action-100<files.size())preset=juce::JSON::parse(files[action-100]);if(!preset.isVoid()){safe->closeHostedEditors();bool ok=safe->processor.loadEnginePreset(track,preset);safe->toast=ok?"PRESET: "+preset["name"].toString().toUpperCase():"INVALID ENGINE PRESET";safe->toastTicks=90;safe->repaint();}});
}
void PixelEditor::chooseEnginePreset(int track,bool save)
{
    if(chooser)return;int engine=processor.engines[(size_t)track]->getIndex();auto folder=presetRoot().getChildFile(engineNames[engine]);if(save&&folder.createDirectory().failed()){toast="CANNOT CREATE PRESET FOLDER";toastTicks=90;return;}
    auto snapshot=save?processor.enginePreset(track,""):juce::var();chooser=std::make_unique<juce::FileChooser>(save?"Name and save engine preset":"Load engine preset",save?folder.getChildFile(juce::String(engineNames[engine])+" preset.json"):presetRoot(),"*.json",false);
    auto flags=juce::FileBrowserComponent::canSelectFiles|(save?juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::warnAboutOverwriting:juce::FileBrowserComponent::openMode);
    chooser->launchAsync(flags,[safe=juce::Component::SafePointer<PixelEditor>(this),track,save,snapshot](const juce::FileChooser& f){if(!safe)return;auto file=f.getResult();if(file!=juce::File()){bool ok=false;if(save){auto preset=snapshot.clone();preset.getDynamicObject()->setProperty("name",file.getFileNameWithoutExtension().substring(0,64));ok=file.withFileExtension("json").replaceWithText(juce::JSON::toString(preset));}else{safe->closeHostedEditors();ok=safe->processor.loadEnginePreset(track,juce::JSON::parse(file));}safe->toast=ok?(save?"ENGINE PRESET SAVED":"ENGINE PRESET LOADED"):(save?"PRESET SAVE FAILED":"INVALID ENGINE PRESET");safe->toastTicks=90;}safe->chooser.reset();safe->repaint();});
}
namespace
{
const juce::Colour yellow(companion::display::yellow),dim(0xff998511),dark(0xff302a04);
constexpr int meterX(int slot){return slot<8?42+slot*30:slot<12?350+(slot-8)*35:291+(slot-12)*24;}

juce::Rectangle<int> strip(int slot,bool hardware)
{
    if(hardware)return {8+slot*58,58,58,204};
    if(slot<4)return {12+slot*84,58,84,204};
    return {348+(slot-4)*60,58,60,204};
}

// The recorder's linear dB scale is shared by the bars and their held peaks.
float meterHeight(float amplitude)
{
    return juce::jlimit(0.f,1.f,1.f+juce::Decibels::gainToDecibels(amplitude,-48.f)/48.f);
}
void levelBar(juce::Graphics& g,int x,int bottom,int width,int steps,float level,float peak,bool available)
{
    const int lit=juce::roundToInt(meterHeight(level)*steps);
    for(int s=0;s<steps;++s)
    {
        g.setColour(!available?juce::Colour(0xff191602):s<lit?yellow:dark);
        g.fillRect(x-width/2,bottom-4*(s+1),width,3);
    }
    const float top=meterHeight(peak);
    if(available&&top>0)
    {
        g.setColour(companion::display::highlight);
        g.fillRect(x-width/2-2,bottom-juce::jmax(1,juce::roundToInt(top*steps*4)),width+4,1);
    }
}
}

void PixelEditor::mouseMove(const juce::MouseEvent& event)
{
    int next=-1;
    if(!home&&processor.track()==7&&processor.page.load()==2&&!adventureIsOpen())
    {
        auto p=logical(event.position);
        for(int i=0;i<14;++i)
            if(juce::Rectangle<int>(meterX(i)-11,145,22,98).contains(p))next=i;
    }
    if(next!=meterHover){meterHover=next;repaint();}
}
void PixelEditor::mouseExit(const juce::MouseEvent&)
{
    if(meterHover!=-1){meterHover=-1;repaint();}
}
void PixelEditor::drawRecorderMeters(juce::Graphics& g,const RecorderDevice& device,const RecorderRouting::Plan& plan,std::array<int,2> main)
{
    g.setColour(dim);
    pixels::centred(g,plan.lanes.empty()?"DEVICE INPUTS":"RECORDER LANES",164,134);
    const bool namedMain=main[0]>=0&&main[1]>=0;
    if(!namedMain)
        for(int i=0;i<2;++i)main[(size_t)i]=processor.monitorInputs[(size_t)i].load();
    pixels::centred(g,namedMain?"MAIN L/R":"RETURN",303,134);
    pixels::centred(g,"COMPANION",403,134);
    g.setColour(dark);
    g.drawHorizontalLine(137,28,112);g.drawHorizontalLine(137,216,264);
    g.drawHorizontalLine(137,340,364);g.drawHorizontalLine(137,443,462);
    g.drawVerticalLine(270,133,240);g.drawVerticalLine(332,133,240);
    for(int k=0;k<=4;++k)
    {
        g.setColour(dim);
        pixels::centred(g,juce::String(-12*k),17,147+18*k);
    }
    juce::String detail="DBFS / HOVER FOR LANE DETAILS";
    for(int i=0;i<14;++i)
    {
        const bool stem=i>=8&&i<12;
        bool available=stem,armed=stem;
        juce::String name,label;
        float level=0,peak=0;
        if(i>=12)
        {
            const int channel=main[(size_t)(i-12)];
            label=i==12?"L":"R";
            available=processor.hostingEnabled&&juce::isPositiveAndBelow(channel,64)&&device.activeInput(channel)>=0;
            armed=available;
            name=juce::String(namedMain?"MAIN ":"RETURN ")+label;
            if(namedMain&&plan.recordMain)name+=" / STEREO TAKE";
            if(available)
            {
                level=processor.inputMeters.level[(size_t)channel].load();
                peak=processor.inputMeters.peak[(size_t)channel].load();
            }
            else name+=" / UNAVAILABLE";
        }
        else if(stem)
        {
            auto slot=(size_t)i-8;
            label="T"+juce::String(i-7);
            name="COMPANION "+juce::String(i-7)+" / "+processor.trackName((int)slot);
            level=processor.activityMeters.level[slot].load();
            peak=processor.activityMeters.peak[slot].load();
        }
        else
        {
            int left=-1,right=-1;
            bool stereo=false;
            if(i<(int)plan.lanes.size())
            {
                const auto& lane=plan.lanes[(size_t)i];
                name=lane.name;stereo=lane.stereo;armed=lane.armed;
                left=lane.physical(0,device);
                if(stereo)right=lane.physical(1,device);
            }
            else if(plan.lanes.empty()&&i<device.inputs.size()){left=i;name=device.inputs[i];}
            auto valid=[&](int index){return juce::isPositiveAndBelow(index,64)&&device.activeInput(index)>=0;};
            available=processor.hostingEnabled&&valid(left)&&(!stereo||valid(right));
            if(available)
            {
                level=processor.inputMeters.level[(size_t)left].load();
                peak=processor.inputMeters.peak[(size_t)left].load();
                if(stereo)
                {
                    level=juce::jmax(level,processor.inputMeters.level[(size_t)right].load());
                    peak=juce::jmax(peak,processor.inputMeters.peak[(size_t)right].load());
                }
            }
            const bool generic=name.isEmpty()||name.startsWithIgnoreCase("Input ")||name.startsWithIgnoreCase("Inp ");
            label=generic?"IN "+juce::String(i+1):name.length()<=5?name:name.substring(0,3)+" "+juce::String(i+1);
            name=juce::String(i+1)+" / "+(name.isEmpty()?"UNASSIGNED":name.substring(0,40))+
                 (!available?" / UNAVAILABLE":!armed?" / UNARMED":stereo?" / STEREO":" / MONO");
        }
        int x=meterX(i);
        levelBar(g,x,222,16,18,level,peak,available);
        if(!available){g.setColour(dim);pixels::centred(g,"--",x,183);}
        g.setColour(available&&armed?yellow:dim);
        pixels::centred(g,label,x,230,1,5);
        if(meterHover==i)
        {
            detail=name;
            if(available)detail+=" / "+(peak>0?juce::String(juce::Decibels::gainToDecibels(peak),1):juce::String("-INF"))+" DBFS";
            g.setColour(yellow);g.fillRect(x-9,240,18,1);
        }
    }
    g.setColour(meterHover>=0?yellow:dim);
    pixels::centred(g,detail,240,245,1,75);
    g.setColour(yellow);
}

int PixelEditor::mixerSlotAt(juce::Point<int> p) const
{
    bool hardware=processor.page.load()==1;
    for(int i=0;i<(hardware?8:6);++i)
        if(strip(i,hardware).contains(p))return i;
    return -1;
}

void PixelEditor::drawMixer(juce::Graphics& g,bool hardware)
{
    const bool monitor=processor.monitorEnabled.load();
    g.setColour(dim);
    auto info=hardware?(processor.hostingEnabled?"DT LEVEL / CC95":"DT LEVEL / STANDALONE ONLY")
                      :(monitor?"RETURN MONITOR ON":"RETURN MONITOR OFF");
    pixels::text(g,info,15,44);
    auto channel="MIXER CH "+juce::String(processor.controlChannel());
    pixels::text(g,channel,465-6*channel.length(),44);
    g.setColour(dark);
    g.drawHorizontalLine(56,12,468);
    for(int i=0;i<(hardware?8:6);++i)
    {
        auto bounds=strip(i,hardware);
        const int centre=bounds.getCentreX(),rail=centre-(hardware?0:8);
        const bool enabled=processor.controlEnabled(i);
        const bool known=enabled&&(!hardware||processor.hardware.levelKnown[(size_t)i].load());
        const float value=processor.controlValue(i);
        const int y=faderBottom-juce::roundToInt(value*faderTravel);
        const auto ink=enabled?yellow:dim;
        if(i>0)
        {
            g.setColour(!hardware&&i==4?dim:dark);
            g.drawVerticalLine(bounds.getX(),61,263);
        }
        g.setColour(ink);
        static constexpr const char* names[]={"SYNTH","METALLIC","FM","HOST"};
        auto label=hardware?processor.controlName(i):i<4?juce::String(i+1)+" / "+names[processor.engine(i)]
                                                           :juce::String(i==4?"RETURN":"MASTER");
        pixels::centred(g,label,centre,65);
        g.setColour(dark);
        g.fillRect(rail-2,faderTop,4,faderTravel+1);
        for(int j=0;j<=10;++j)
        {
            const int w=j%5==0?7:4;
            g.setColour(j%5==0?dim:dark);
            int tick=faderTop+faderTravel*j/10;
            g.fillRect(rail-7-w,tick,w,1);
            if(hardware)g.fillRect(rail+7,tick,w,1);
        }
        if(known)
        {
            g.setColour(ink);
            g.fillRect(rail-2,y,4,faderBottom-y);
            g.setColour(dragSlot==i?companion::display::highlight:ink);
            g.fillRect(rail-11,y-4,22,9);
            g.setColour(juce::Colours::black);
            g.fillRect(rail-9,y,18,1);
        }
        if(!hardware)
        {
            float level=i<4?processor.activityMeters.level[(size_t)i].load():
                        !processor.isAudioPrepared()?0:i==4?processor.monitorPeak.load():processor.peak.load();
            float peak=i<4?processor.activityMeters.peak[(size_t)i].load():0;
            levelBar(g,centre+14,215,7,32,level,peak,i!=4||processor.hostingEnabled);
        }
        auto text=known?processor.controlText(i):juce::String("--");
        if(!hardware&&text.endsWith(".0%"))text=text.dropLastCharacters(3)+"%";
        g.setColour((known?yellow:dim).interpolatedWith(companion::display::highlight,controlFlash(i)));
        pixels::centred(g,text,centre,228,(!hardware&&i>=4)||text.length()>6?1:2);

        g.setColour(dim);
        auto address=juce::String::charToString((juce::juce_wchar)('A'+i))+" CC"+juce::String(processor.controlCC(i));
        pixels::centred(g,address,centre,253);
    }
    g.setColour(yellow);
}
