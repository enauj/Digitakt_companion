#pragma once
#include <array>
#include <atomic>
#include <cmath>
#include <algorithm>
#include <cstdint>

namespace companion
{
// Audio-thread ballistics, published without consuming peaks in the editor.
// Multiple views can read the same indicators; UI never touches audio samples.
template<size_t Count> struct BasicActivityMeters
{
    std::array<std::atomic<float>,Count> level,peak;
    BasicActivityMeters(){reset();}
    void reset(){for(size_t i=0;i<Count;++i){level[i].store(0);peak[i].store(0);held[i]=hold[i]=0;}}
    void publish(int track,float value,double seconds)
    {
        auto i=(size_t)track;if(!std::isfinite(value)||value<0)value=0;
        float next=std::max(value,level[i].load()*(float)std::exp(-seconds/.20));if(next<.00001f)next=0;
        if(value>=held[i]){held[i]=value;hold[i]=.16f;}else if(hold[i]>0)hold[i]=std::max(0.f,hold[i]-(float)seconds);else held[i]=std::max(next,held[i]*(float)std::exp(-seconds/.35));
        if(held[i]<.00001f)held[i]=0;level[i].store(next);peak[i].store(held[i]);
    }
    static float height(float value){return std::pow(std::max(0.f,std::min(1.f,value)),.45f);}
private:
    std::array<float,Count> held {},hold {};
};
using ActivityMeters=BasicActivityMeters<4>;

struct ActivityVisuals
{
    void context(int64_t value){if(value!=identity){identity=value;for(auto& c:controls)c={};}}
    void control(int slot,float base,float effective,bool manual,double now)
    {
        auto& c=controls[(size_t)slot];if(!std::isfinite(base))base=0;if(!std::isfinite(effective))effective=base;
        bool changed=c.ready&&std::abs(base-c.base)>.0001f;
        bool modulated=std::abs(effective-base)>.0001f||std::abs(c.effective-c.base)>.0001f;
        bool moving=c.ready&&modulated&&std::abs(effective-c.effective)>.0001f;
        if(manual)c.until=0;
        else if(changed||(moving&&now>=c.next)){c.until=now+.10;c.next=now+.25;}
        c.base=base;c.effective=effective;c.ready=true;
    }
    float flash(int slot,double now) const{return (float)std::max(0.,std::min(1.,(controls[(size_t)slot].until-now)/.10));}
    void beat(bool running,bool available,double position,double now)
    {
        if(!running||!available||!std::isfinite(position)){beatRunning=false;beatUntil=0;return;}
        double current=std::floor(position);if(!beatRunning||current!=lastBeat)beatUntil=now+.12;lastBeat=current;beatRunning=true;
    }
    float pulse(double now) const{return (float)std::max(0.,std::min(1.,(beatUntil-now)/.12));}
private:
    struct Control {float base=0,effective=0;double until=0,next=0;bool ready=false;};
    std::array<Control,8> controls {};
    int64_t identity=-1;
    bool beatRunning=false;
    double beatUntil=0,lastBeat=0;
};
}
