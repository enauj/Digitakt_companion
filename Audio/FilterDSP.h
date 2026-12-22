#ifndef DTX_FILTER_DSP_H
#define DTX_FILTER_DSP_H
#include <math.h>

/* Trapezoidal state-variable filter, following the equations derived by
   Andrew Simper: https://cytomic.com/files/dsp/SvfLinearTrapOptimised2.pdf
   Shared by the native engines, response display and signal-response tests. */
typedef struct { double g,k,a1,a2,a3,cutoff; } DtxFilterCoefficients;
static inline DtxFilterCoefficients dtx_filter_coefficients(double cutoff,double resonance,double rate)
{
    DtxFilterCoefficients c;
    c.cutoff=fmin(rate*.35,fmax(25.,cutoff));
    c.g=tan(3.141592653589793*c.cutoff/rate);
    c.k=.08+(1.-fmax(0.,fmin(1.,resonance)))*1.65;
    c.a1=1./(1.+c.g*(c.g+c.k));c.a2=c.g*c.a1;c.a3=c.g*c.a2;
    return c;
}
static inline DtxFilterCoefficients dtx_filter_extra_section(DtxFilterCoefficients c)
{
    c.k=1.4142135623730951;c.a1=1./(1.+c.g*(c.g+c.k));c.a2=c.g*c.a1;c.a3=c.g*c.a2;return c;
}
static inline double dtx_filter_extra_morph_gain(double morph)
{
    /* Keep the additional BP sections at unity at their centre frequency. */
    return 1.+(1.4142135623730951-1.)*(1.-fabs(morph-1.));
}
/* Both middle MIDI values (63/64) select pure BP. The adjacent morphs remain
   continuous, and all existing 0..1 parameter/CC identities are retained. */
static inline double dtx_filter_morph(double type)
{
    type=fmax(0.,fmin(1.,type));
    if(type<63./127.-1.e-7)return type/(63./127.);
    if(type<=64./127.+1.e-7)return 1.;
    return 1.+(type-64./127.)/(63./127.);
}
static inline double dtx_filter_process(double input,double* state1,double* state2,const DtxFilterCoefficients* c,double morph)
{
    double delta=input-*state2;
    double band=c->a1 * *state1+c->a2*delta;
    double low=*state2+c->a2 * *state1+c->a3*delta;
    double high=input-c->k*band-low;
    *state1=2.*band-*state1;*state2=2.*low-*state2;
    if(!isfinite(*state1)||!isfinite(*state2)){*state1=*state2=0.;return 0.;}
    return morph<1.?low+(band-low)*morph:band+(high-band)*(morph-1.);
}
#endif
