#ifndef AUDIO_DSP_H
#define AUDIO_DSP_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum { DTX_FM_INDEX_DECAY = 40 };
static inline double dtx_fm_index_decay_seconds(double value){return .005+3.*value*value;}
// Beat counts refer to quarter notes. The same quantizer drives the editor.
static inline double dtx_envelope_beats(float value)
{
    static const double beats[]={1./64.,1./32.,1./16.,1./8.,1./6.,1./4.,1./3.,.5,2./3.,1.,1.5,2.,3.,4.,8.,16.};
    const int index=value<=0?0:value>=1?15:(int)(value*15.f+.5f);
    return beats[index];
}
void synth_set_envelope_clock(void *handle, int filter_sync, int amp_sync, double bpm);
void *synth_create(void);
void synth_destroy(void *handle);
void synth_set_parameter(void *handle, int index, float normalized);
float synth_get_parameter(void *handle, int index);
// Call from the render thread while no synth_render call is in progress.
void synth_all_sounds_off(void *handle);
void synth_set_cc(void *handle, int index, int cc);
void synth_set_channel(void *handle, int channel_one_based);
void synth_set_engine(void *handle, int engine); // 0 dual osc, 1 metallic, 2 four-op FM
// Dual-osc only: last-note-priority mono legato; 0..1 glide maps to 0..2 seconds.
void synth_set_glide(void *handle, int mono_legato, float normalized_time);
// One to four cascaded two-pole sections. Additional sections are non-resonant.
void synth_set_filter_stages(void *handle, int stages);
void synth_set_page(void *handle, int page); // 0 OSC, 1 FILTER, 2 AMP
int synth_handle_midi(void *handle, uint8_t status, uint8_t data1, uint8_t data2);
void synth_render(void *handle, float *left, float *right, uint32_t frames, double sample_rate);
#ifdef __cplusplus
}
#endif
#endif
