#pragma once
#include "FilterDSP.h"
#include <juce_graphics/juce_graphics.h>
#include <array>
#include <cmath>

namespace companion
{
struct FilterGraphic
{
    static constexpr int samples=212;
    std::array<juce::Point<float>,samples> points;
    double cutoff=0,maximumFrequency=0;
    // Exact small-signal response of the shared TPT core, before drive/envelopes.
    static double gainDb(const DtxFilterCoefficients& c,double morph,double frequency,double rate,int stages=1)
    {
        double r=std::tan(juce::MathConstants<double>::pi*frequency/rate)/c.g;
        double low=juce::jmax(0.,1.-morph),band=1.-std::abs(morph-1.),high=juce::jmax(0.,morph-1.);
        double real=low-high*r*r,imaginary=band*r;
        double denominator=(1.-r*r)*(1.-r*r)+c.k*c.k*r*r;
        double result=10.*std::log10(juce::jmax(1.e-24,(real*real+imaginary*imaginary)/denominator));
        if(stages>1){auto extra=dtx_filter_extra_section(c);result+=(stages-1)*(gainDb(extra,morph,frequency,rate)+20.*std::log10(dtx_filter_extra_morph_gain(morph)));}return result;
    }
    static FilterGraphic make(float frequency,float resonance,float type,double rate,juce::Rectangle<float> bounds,int stages=1)
    {
        if(!std::isfinite(rate)||rate<8000)rate=48000;
        auto c=dtx_filter_coefficients(35.*std::pow(2.,9.1*frequency),resonance,rate);
        FilterGraphic result;result.cutoff=c.cutoff;result.maximumFrequency=juce::jmin(20000.,rate*.49);
        double morph=dtx_filter_morph(type);
        for(int i=0;i<samples;++i){float x=i/(float)(samples-1);double hz=20.*std::pow(result.maximumFrequency/20.,x);double db=juce::jlimit(-36.,36.,gainDb(c,morph,hz,rate,stages));result.points[(size_t)i]={bounds.getX()+x*bounds.getWidth(),bounds.getY()+(float)((36.-db)/72.)*bounds.getHeight()};}
        return result;
    }
};
}
