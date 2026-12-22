#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#ifndef NOMINMAX
 #define NOMINMAX
#endif
#include <windows.h>
#include <array>

namespace companion::windowSize
{
inline constexpr std::array<int,7> presets {75,85,100,125,150,175,200};

inline juce::String displayKey(const juce::Component& component)
{
    const auto* peer=component.getPeer();
    if(peer==nullptr)return {};
    const auto hwnd=static_cast<HWND>(peer->getNativeHandle());
    const auto monitor=MonitorFromWindow(hwnd,MONITOR_DEFAULTTONULL);
    MONITORINFOEXW monitorInfo {};
    monitorInfo.cbSize=sizeof(monitorInfo);
    if(!GetMonitorInfoW(monitor,reinterpret_cast<MONITORINFO*>(&monitorInfo)))return {};
    DISPLAY_DEVICEW device {};
    device.cb=sizeof(device);
    const auto id=EnumDisplayDevicesW(monitorInfo.szDevice,0,&device,EDD_GET_DEVICE_INTERFACE_NAME)&&device.DeviceID[0]!=0
        ?juce::String(device.DeviceID):juce::String(monitorInfo.szDevice);
    return juce::String::toHexString(id.hashCode64());
}
inline juce::File preferenceFile(const char* window,const juce::String& display={})
{
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("DigitaktCompanion").getChildFile(juce::String(window)+"-window-size"+(display.isEmpty()?juce::String():"-"+display)+".txt");
}

inline bool isPreset(int percent)
{
    for(int preset:presets)if(preset==percent)return true;
    return false;
}

inline int restore(const char* window,const juce::String& display={})
{
    const auto text=preferenceFile(window,display).loadFileAsString().trim();
    const int percent=text.getIntValue();
    if(isPreset(percent)&&text==juce::String(percent))return percent;
    return display.isEmpty()?100:restore(window);
}

inline void save(const char* window,int percent,const juce::String& display={})
{
    const auto file=preferenceFile(window,display);
    if(file.getParentDirectory().createDirectory().wasOk())
        file.replaceWithText(juce::String(percent));
}
}
