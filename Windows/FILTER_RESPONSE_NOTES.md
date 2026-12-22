# Filter response investigation — preview 0.12

The previous type control selected the band-pass state at exactly 50%, but the
explicit Chamberlin filter had a substantial high-frequency response error.
It did not approach zero at Nyquist. At higher cutoff settings its response
could rise again toward the top end, even after the earlier stability bound.
The parameter selection itself was not a low-pass/band-pass mix-up.

## Measured result

These are steady sine-response measurements of the actual shared filter core,
before the synth's output drive, at 48 kHz with resonance 18%. Gain is relative
to the input sine, not relative to the filter's centre peak.

| Cutoff | Test frequency | Previous BP | Preview 0.12 BP |
| --- | --- | --- | --- |
| 2 kHz | 12 kHz | -12.75 dB | -17.62 dB |
| 2 kHz | 20 kHz | -15.41 dB | -29.05 dB |
| 2 kHz | 23.9 kHz | -15.70 dB | -61.29 dB |
| 8 kHz | 12 kHz | -0.27 dB | -5.30 dB |
| 8 kHz | 20 kHz | +7.89 dB | -16.22 dB |
| 8 kHz | 23.9 kHz | +14.09 dB | -48.45 dB |

The new trapezoidal state-variable core uses the equations derived in
[Andrew Simper's paper](https://cytomic.com/files/dsp/SvfLinearTrapOptimised2.pdf).
The existing damping/resonance range, cutoff mapping, LP/BP/HP morph parameter,
CC addresses, automation IDs and stored values remain. The old upper-frequency
coefficient cap is removed; the filter follows the requested cutoff up to the
existing 0.35-times-sample-rate limit. This correction changes the sound of
existing patches, especially at high cutoff or resonance.

Both centre CC values, **63 and 64**, now select exact BP. The small centre zone
is flat, and the LP-to-BP and BP-to-HP blends continue on either side. The display
says LP, BP or HP at those positions, and names intermediate blends explicitly.

This remains a two-pole filter: LP/HP have 12 dB/octave asymptotes; BP has
6 dB/octave tails on either side. Low resonance makes a broad band, not a narrow
isolator. The synth's nonlinear output drive follows the filter and can generate
new harmonics. The displayed response is the **base small-signal filter** before
envelope/modulation offsets and output drive, not an audio spectrum analyser.

## Display and verification

FILT replaces the cutoff and resonance knob circles with one response plot.
The left E column still edits cutoff (CC48), and the right F column edits
resonance (CC49). Type (G/CC50) and envelope amount (H/CC51) remain beside it.
Values and MIDI channels stay below their columns. The graph uses a logarithmic
20 Hz–20 kHz axis (limited by the current sample rate), a 0 dB guide and a
-48 to +24 dB display range. Its shape includes the selected type/blend and
resonance peak, using the same coefficients as the audio engine.

DSP tests inject sine waves into the production filter core, check pass/reject
bands at 44.1/48/96 kHz, and retain the previous core only as a numerical baseline.
End-to-end synth tests confirm rejection of notes below/above the BP centre,
identical results for both middle CC values, all three engines at filter
extremes, and the existing retrigger/glide checks. Independent impulse-transform
measurements verify the display's analytic response. UI tests exercise left/right
drag and reset gestures, fixed MIDI type CCs and distinct LP/BP/HP snapshots.
No physical audio-device loopback or listening test is claimed.

## ADSR and modulation display corrections

Sustain now changes only the vertical level of the plateau. Horizontal stage
positions use nominal attack/decay/release times and an illustrative sustain
hold; they are independent of sustain height. This is a control diagram. The
native envelope DSP is unchanged: its full-scale release slope reaches zero
sooner when releasing from a lower level. Subtle yellow shading and a highlighted
edited stage clarify the envelope without adding knob circles.

The LFO result is again a continuous muted-yellow curve, drawn behind the bright
editable curve. Its hide toggle and the stale-shape correction remain.

## Preview 0.13: slope and graph placement

The measurements above describe the default single section, which remains the
default when loading earlier projects. FILT2 now selects one to four cascaded
sections: LP/HP12/24/36/48 dB/oct, BP6/12/18/24 dB/oct per side. Extra sections
use non-resonant Butterworth-Q pairs and normalize BP centre gain to unity;
resonance remains in the first section. This is a cascade with adjustable first-
section resonance, not a claim of an overall Butterworth alignment at every order.
Higher slopes change the level/shape near cutoff as well as stopband rejection.

Both filter plots calculate the complete selected cascade response. The neutral
0 dB line is now halfway down the plot, using a -36 to +36 dB display range;
the main page's line moves from logical y183 to y191. The graph continues to
show the base small-signal response rather than a real-time audio spectrum.
Slope changes clear unused extra-section states and use the existing4 ms output
correction to preserve the switching boundary sample. DSP and integration tests
cover measured rejection, BP centre gain, stable extremes, graph agreement,
held-note stage changes and modulation while preserving stored base controls.

## Preview 0.14: independent envelope stage display

The earlier diagram normalized the whole A/D/R time sum to its available width.
This meant editing decay resized attack and release despite their values being
unchanged. Stage widths now follow their own normalized control ranges. Attack
starts at the left, release ends at the right, and the sustain hold takes the
remaining space. Decay edits preserve both attack and release points exactly.
Attack edits keep decay's width and release's geometry; release edits keep the
attack/decay geometry. Sustain still only changes plateau height. This control
diagram deliberately uses no common seconds axis; actual DSP time labels and
the audio envelope remain unchanged. Pixel comparisons verify the attack and
release regions while sweeping decay from minimum to maximum on FILT and AMP.
