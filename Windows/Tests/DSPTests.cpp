#include "AudioDSP.h"
#include "FilterDSP.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <vector>
#include <cstring>

static void require(bool condition, const char* description)
{
    if (!condition) { std::fprintf(stderr, "FAIL: %s\n", description); std::exit(1); }
}

struct Synth
{
    void* handle = synth_create();
    Synth() { require(handle != nullptr, "synth allocation"); }
    ~Synth() { synth_destroy(handle); }
    void note(int n, int velocity = 100) { synth_handle_midi(handle, 0x98, (uint8_t)n, (uint8_t)velocity); }
};

static double energy(void* s, int frames, double rate)
{
    std::vector<float> l((size_t)frames), r((size_t)frames);
    synth_render(s, l.data(), r.data(), (uint32_t)frames, rate);
    double e = 0;
    for (int i = 0; i < frames; ++i)
    {
        require(std::isfinite(l[(size_t)i]) && std::isfinite(r[(size_t)i]), "finite stereo output");
        require(std::abs(l[(size_t)i]) <= .751f && std::abs(r[(size_t)i]) <= .751f, "bounded output");
        e += (double)l[(size_t)i] * l[(size_t)i];
    }
    return e;
}

static void clickReport(bool verify)
{
    for(double rate:{44100.,48000.,96000.})for(int engine=0;engine<3;++engine)
    {
        double retrigger=0,steal=0;
        for(int trial=0;trial<32;++trial)
        {
            Synth s;synth_set_engine(s.handle,engine);s.note(48);int frames=1500+trial*139;std::vector<float> l((size_t)frames),r((size_t)frames);synth_render(s.handle,l.data(),r.data(),(uint32_t)frames,rate);float before=l.back(),after=0,right=0;s.note(48);synth_render(s.handle,&after,&right,1,rate);retrigger=std::max(retrigger,(double)std::abs(after-before));
            synth_all_sounds_off(s.handle);for(int n:{48,55,60,64})s.note(n);synth_render(s.handle,l.data(),r.data(),(uint32_t)frames,rate);before=l.back();s.note(67);synth_render(s.handle,&after,&right,1,rate);steal=std::max(steal,(double)std::abs(after-before));
        }
        std::printf("Click boundary engine=%d rate=%.0f retrigger=%.9f steal=%.9f\n",engine,rate,retrigger,steal);
        if(verify)require(retrigger<.000001&&steal<.000001,"voice reset/steal transition preserves its previous output sample");
    }
}
static void cleanTone(void* s)
{
    synth_set_parameter(s,0,0);synth_set_parameter(s,1,0);synth_set_parameter(s,3,0);synth_set_parameter(s,4,0);synth_set_parameter(s,5,0);synth_set_parameter(s,8,1);synth_set_parameter(s,9,0);synth_set_parameter(s,11,.5f);synth_set_parameter(s,16,0);synth_set_parameter(s,18,1);synth_set_parameter(s,20,.5f);synth_set_parameter(s,22,0);synth_set_parameter(s,23,0);
}
static double frequency(const std::vector<float>& audio,int from,int count,double rate)
{
    double first=-1,last=-1;int crossings=0;for(int i=from+1;i<from+count;++i)if(audio[(size_t)i-1]<=0&&audio[(size_t)i]>0){double at=i-1-audio[(size_t)i-1]/(audio[(size_t)i]-audio[(size_t)i-1]);if(first<0)first=at;last=at;++crossings;}require(crossings>=3,"frequency measurement has enough cycles");return (crossings-1)*rate/(last-first);
}
static double filterGain(double cutoff,double probe,double rate,double morph,bool legacy=false,int stages=1)
{
    auto c=dtx_filter_coefficients(cutoff,.18,rate);std::array<double,4> state1 {},state2 {};double output=0,input=0;
    double f=std::min(.95,.98*(std::sqrt(c.k*c.k+4)-c.k));f=std::min(f,2*std::sin(3.141592653589793*cutoff/rate));
    for(int n=0;n<(int)rate;++n){double x=std::sin(6.283185307179586*probe*n/rate),y;
        if(legacy){state2[0]+=f*state1[0];double high=x-state2[0]-c.k*state1[0];state1[0]+=f*high;y=state1[0];}
        else {y=dtx_filter_process(x,&state1[0],&state2[0],&c,morph);auto extra=dtx_filter_extra_section(c);for(int k=1;k<stages;++k)y=dtx_filter_process(y,&state1[(size_t)k],&state2[(size_t)k],&extra,morph)*dtx_filter_extra_morph_gain(morph);}
        require(std::isfinite(y)&&std::abs(y)<100,"filter core stays finite before output clipping");if(n>=(int)(rate/2)){output+=y*y;input+=x*x;}}
    return 10*std::log10(std::max(1.e-30,output/input));
}
static double nativeFilterEnergy(float type,int note,double rate,int stages=1)
{
    Synth s;cleanTone(s.handle);synth_set_filter_stages(s.handle,stages);synth_set_parameter(s.handle,8,(float)(std::log2(440./35)/9.1));synth_set_parameter(s.handle,9,.18f);synth_set_parameter(s.handle,10,type);synth_set_parameter(s.handle,20,.02f);s.note(note);
    int count=(int)rate/2;std::vector<float> l((size_t)count),r((size_t)count);synth_render(s.handle,l.data(),r.data(),(uint32_t)count,rate);double result=0;for(int i=count/2;i<count;++i)result+=(double)l[(size_t)i]*l[(size_t)i];return result;
}
static void filterReport()
{
    require(dtx_filter_morph(63.f/127)==1&&dtx_filter_morph(64.f/127)==1&&dtx_filter_morph(.5)==1,"both centre MIDI values and exact midpoint select pure BP");
    for(double rate:{44100.,48000.,96000.}){
        double centre=filterGain(2000,2000,rate,1),low=filterGain(2000,100,rate,1),high=filterGain(2000,rate*.49,rate,1);
        require(std::abs(centre+20*std::log10(.08+.82*1.65))<.00001&&low<centre-20&&high<centre-35,"BP rejects both low and near-Nyquist frequencies at every sample rate");
        require(filterGain(2000,100,rate,0)>-1&&filterGain(2000,12000,rate,0)<-25&&filterGain(2000,100,rate,2)<-45&&filterGain(2000,12000,rate,2)>-1,"LP and HP retain correct endpoint pass/reject bands");
        double bpLow=nativeFilterEnergy(.5f,45,rate),bpMid=nativeFilterEnergy(.5f,69,rate),bpHigh=nativeFilterEnergy(.5f,117,rate),hpHigh=nativeFilterEnergy(1,117,rate);
        require(bpLow<bpMid*.25&&bpHigh<bpMid*.02&&bpHigh<hpHigh*.01,"actual synth signal chain rejects notes below and above BP centre");
        require(std::abs(nativeFilterEnergy(63.f/127,69,rate)-bpMid)<1.e-10&&std::abs(nativeFilterEnergy(64.f/127,69,rate)-bpMid)<1.e-10,"native synth midpoint and both middle CC values render identically");
        for(int engine=0;engine<3;++engine)for(float cutoff:{0.f,1.f})for(float resonance:{0.f,1.f})for(float type:{0.f,.5f,1.f}){Synth s;synth_set_engine(s.handle,engine);synth_set_parameter(s.handle,8,cutoff);synth_set_parameter(s.handle,9,resonance);synth_set_parameter(s.handle,10,type);s.note(69);energy(s.handle,4096,rate);}
    }
    for(double cutoff:{2000.,8000.})for(double probe:{12000.,20000.,23900.})std::printf("BP response cutoff=%.0f probe=%.0f Hz old=%.2f dB new=%.2f dB\n",cutoff,probe,filterGain(cutoff,probe,48000,1,true),filterGain(cutoff,probe,48000,1));
    require(filterGain(8000,20000,48000,1)<-15&&filterGain(8000,23900,48000,1)<-45,"regression: high cutoff BP cannot amplify the top end as the old core did");
    for(double rate:{44100.,48000.,96000.}){
        double previous=1.e9,centre=filterGain(2000,2000,rate,1);
        for(int stages=1;stages<=4;++stages){double high=filterGain(2000,8000,rate,0,false,stages);require(high<previous-15,"additional sections measurably steepen the LP rejection");previous=high;require(std::abs(filterGain(2000,2000,rate,1,false,stages)-centre)<.00001,"additional BP sections keep unity centre gain");}
        require(nativeFilterEnergy(.5f,117,rate,4)<nativeFilterEnergy(.5f,117,rate,1)*.0001,"four-stage slope affects the real synth signal chain");
        Synth s;cleanTone(s.handle);s.note(69);std::vector<float> l(4096),r(4096);synth_render(s.handle,l.data(),r.data(),4096,rate);
        for(int stages:{2,4,1,3}){float before=l.back(),after=0,right=0;synth_set_filter_stages(s.handle,stages);synth_render(s.handle,&after,&right,1,rate);require(std::abs(before-after)<.000001,"slope changes preserve their first output sample with switch-and-ramp");synth_render(s.handle,l.data(),r.data(),4096,rate);}
        for(int engine=0;engine<3;++engine)for(int stages:{1,4})for(float cutoff:{0.f,1.f}){Synth extreme;synth_set_engine(extreme.handle,engine);synth_set_filter_stages(extreme.handle,stages);synth_set_parameter(extreme.handle,8,cutoff);synth_set_parameter(extreme.handle,9,1);extreme.note(69);energy(extreme.handle,8192,rate);}
    }
    std::puts("PASS: four slope strengths, BP centre gain, actual synth rejection, stable extremes and continuous slope transitions at three sample rates");
    std::puts("PASS: measured LP/BP/HP responses, centre CCs, actual synth band rejection and all engine/filter extremes at three sample rates");
}
int main(int argc,char** argv)
{
    if(argc==2&&std::strcmp(argv[1],"--click-report")==0){clickReport(false);return 0;}
    clickReport(true);
    filterReport();
    for(double rate:{44100.,48000.,96000.})
    {
        Synth s,reference;for(auto p:{s.handle,reference.handle}){cleanTone(p);synth_set_glide(p,1,std::sqrt(.05f));synth_handle_midi(p,0x98,57,100);energy(p,(int)(rate*.25),rate);}
        s.note(69);int count=(int)(rate*.22);std::vector<float> l((size_t)count),r((size_t)count);synth_render(s.handle,l.data(),r.data(),(uint32_t)count,rate);float continuation=0,right=0;synth_render(reference.handle,&continuation,&right,1,rate);require(std::abs(l[0]-continuation)<.000001f,"legato preserves oscillator/filter/envelope continuity on the first sample");
        double early=frequency(l,0,(int)(rate*.025),rate),late=frequency(l,(int)(rate*.12),(int)(rate*.08),rate);std::printf("Glide rate=%.0f early=%.3f Hz late=%.3f Hz\n",rate,early,late);require(early>220&&early<290&&std::abs(late-440)<1,"100 ms legato glide passes intermediate pitches and reaches target");
        synth_handle_midi(s.handle,0x88,69,0);synth_render(s.handle,l.data(),r.data(),(uint32_t)count,rate);require(std::abs(frequency(l,(int)(rate*.12),(int)(rate*.08),rate)-220)<1,"releasing latest note glides back to the older held note");
        synth_handle_midi(s.handle,0x88,57,0);energy(s.handle,(int)(rate*5),rate);require(energy(s.handle,128,rate)==0,"legato releases after all notes end");s.note(69);synth_render(s.handle,l.data(),r.data(),(uint32_t)count,rate);require(std::abs(frequency(l,(int)(rate*.025),(int)(rate*.08),rate)-440)<1,"separate notes start at their own pitch without an unwanted glide");
        synth_all_sounds_off(s.handle);synth_set_glide(s.handle,1,0);s.note(57);energy(s.handle,(int)(rate*.1),rate);s.note(69);synth_render(s.handle,l.data(),r.data(),(uint32_t)count,rate);require(std::abs(frequency(l,0,(int)(rate*.08),rate)-440)<1,"zero glide time makes an immediate legato pitch change");
        synth_all_sounds_off(s.handle);synth_set_glide(s.handle,0,0);s.note(60);energy(s.handle,2048,rate);synth_handle_midi(s.handle,0xb8,64,127);synth_handle_midi(s.handle,0x88,60,0);require(energy(s.handle,(int)rate,rate)>.01,"sustain pedal holds a released key");synth_handle_midi(s.handle,0xb8,64,0);energy(s.handle,(int)(rate*5),rate);require(energy(s.handle,128,rate)==0,"pedal release ends latched voices");
        for(int engine=0;engine<3;++engine){synth_all_sounds_off(s.handle);synth_set_engine(s.handle,engine);for(int n=0;n<300;++n){s.note(45+n%24,20+n%107);energy(s.handle,17,rate);}synth_all_sounds_off(s.handle);require(energy(s.handle,128,rate)==0,"panic clears residual correction after rapid voice stealing");}
    }
    for (auto rate : {44100.0, 48000.0, 96000.0})
        for (int engine = 0; engine < 3; ++engine)
        {
            Synth s;
            synth_set_engine(s.handle, engine);
            require(energy(s.handle, 1024, rate) == 0.0, "silence before note");
            s.note(60);
            require(energy(s.handle, 8192, rate) > .0001, "each engine produces sound at each sample rate");
            synth_handle_midi(s.handle, 0x88, 60, 0);
            energy(s.handle, (int)(rate * 5), rate);
            require(energy(s.handle, 256, rate) == 0.0, "note-off eventually becomes silent");
            s.note(64, 0);
            require(energy(s.handle, 256, rate) == 0.0, "zero-velocity note is note-off");
        }
    {
        Synth s;
        synth_handle_midi(s.handle, 0x90, 60, 100);
        require(energy(s.handle, 1024, 48000) == 0.0, "reject other MIDI channels");
        for (int engine = 0; engine < 3; ++engine)
        {
            synth_set_engine(s.handle, engine);
            for (int page = 0; page < 3; ++page)
            {
                synth_set_page(s.handle, page);
                for (int slot = 0; slot < 8; ++slot)
                {
                    int expected = page == 0 ? (engine == 0 ? slot : (engine == 1 ? 24 : 32) + slot) : page * 8 + slot;
                    require(synth_handle_midi(s.handle, 0xb8, (uint8_t)(20 + slot), 127) == expected, "CC maps to engine and page");
                    require(synth_get_parameter(s.handle, expected) == 1.f, "CC reaches DSP parameter");
                }
            }
        }
        synth_set_cc(s.handle, 0, 40);
        synth_set_page(s.handle, 1);
        require(synth_handle_midi(s.handle, 0xb8, 40, 0) == 8, "custom CC mapping");
        synth_set_parameter(s.handle, 8, std::numeric_limits<float>::quiet_NaN());
        require(synth_get_parameter(s.handle, 8) == 0.f, "reject NaN parameter");
        synth_set_parameter(s.handle, 8, 9.f);
        require(synth_get_parameter(s.handle, 8) == 1.f, "clamp parameter range");
    }
    {
        Synth s;
        s.note(60);
        energy(s.handle, 256, 48000);
        synth_all_sounds_off(s.handle);
        require(energy(s.handle, 2048, 48000) == 0.0, "panic immediately silences voices");
        s.note(60);
        require(energy(s.handle, 2048, 48000) > .0001, "notes work after panic");
    }
    {
        // A fifth held note steals one voice. The stolen note must not return
        // and reset the other voices every subsequent block.
        Synth s;
        for (int n = 60; n < 65; ++n) { s.note(n); energy(s.handle, 128, 48000); }
        synth_set_parameter(s.handle, 16, 1.f); // A new attack needs two seconds.
        double e = 0;
        for (int b = 0; b < 100; ++b) e += energy(s.handle, 128, 48000);
        require(e > 0.1, "held polyphony survives voice stealing without repeated restarts");
        synth_handle_midi(s.handle, 0xb8, 123, 0);
        energy(s.handle, 240000, 48000);
        require(energy(s.handle, 256, 48000) == 0.0, "all notes off releases held polyphony");
    }
    {
        // Zero velocity sensitivity would mask the release gain bug.
        // With full sensitivity, soft notes remain soft during their tails.
        Synth soft, loud;
        for (auto* s : {soft.handle, loud.handle}) { synth_set_parameter(s, 22, 1.f); synth_set_parameter(s, 23, 0.f); }
        soft.note(60, 10); loud.note(60, 100);
        energy(soft.handle, 8192, 48000); energy(loud.handle, 8192, 48000);
        synth_handle_midi(soft.handle, 0x88, 60, 0); synth_handle_midi(loud.handle, 0x88, 60, 0);
        require(energy(soft.handle, 2048, 48000) < energy(loud.handle, 2048, 48000) * .05, "release preserves captured note velocity");
    }
    {
        Synth steady, decaying;
        for(auto* voice:{steady.handle,decaying.handle})
        {
            synth_set_engine(voice,2);
            synth_set_parameter(voice,35,.75f);
            synth_set_parameter(voice,18,1.f);
        }
        synth_set_parameter(decaying.handle,DTX_FM_INDEX_DECAY,.2f);
        steady.note(60);decaying.note(60);
        float cleanL[512],cleanR[512],decayL[512],decayR[512];
        synth_render(steady.handle,cleanL,cleanR,512,48000);
        synth_render(decaying.handle,decayL,decayR,512,48000);
        require(cleanL[0]==decayL[0],"FM index decay begins at the original index");
        double difference=0,remaining=0;
        for(int block=0;block<40;++block)
        {
            synth_render(steady.handle,cleanL,cleanR,512,48000);
            synth_render(decaying.handle,decayL,decayR,512,48000);
        }
        for(int i=0;i<512;++i)
        {
            difference+=std::abs(cleanL[i]-decayL[i]);
            remaining+=std::abs(decayL[i]);
        }
        require(difference>.1&&remaining>.1,"FM index decay changes sustained timbre while the note keeps sounding");
    }

    {
        Synth fast, slow, freeFast, freeSlow;
        for(auto* voice:{fast.handle,slow.handle,freeFast.handle,freeSlow.handle})
        {
            synth_set_parameter(voice,16,9.f/15);
            synth_set_parameter(voice,18,1.f);
        }
        synth_set_envelope_clock(fast.handle,0,1,120);
        synth_set_envelope_clock(slow.handle,0,1,60);
        synth_set_envelope_clock(freeFast.handle,0,0,120);
        synth_set_envelope_clock(freeSlow.handle,0,0,60);
        fast.note(60);slow.note(60);freeFast.note(60);freeSlow.note(60);
        const auto fastEnergy=energy(fast.handle,12000,48000);
        const auto slowEnergy=energy(slow.handle,12000,48000);
        require(fastEnergy>2*slowEnergy,"a synced attack is faster at twice the tempo");
        require(energy(freeFast.handle,12000,48000)==energy(freeSlow.handle,12000,48000),
            "free envelope timing remains independent of BPM");
    }
    std::puts("PASS: three engines, three sample rates, MIDI pages/channels, release, polyphony and panic");
}
