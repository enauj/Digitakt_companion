# Digitakt Companion function overview

Windows preview 0.35.1 with Main L/R recording. Use the standalone app with a
Digitakt and your audio interface, or load the Companion as a VST3 or CLAP
instrument in a DAW.

| Where | What you can do |
| --- | --- |
| **Slots 1–4** | Assign Synth, Metallic, four-operator FM, or a hosted instrument to each slot. |
| **MOD 1 / MOD 2** | Draw modulation curves, assign destinations, add LFOs, and send MIDI CC. |
| **DT FX** | Edit Digitakt I delay, reverb, and the eight hardware tracks’ effect sends via MIDI. |
| **MIX** | Balance the Companion engines, control Digitakt I track levels, monitor the stereo return, and record takes. |
| **Utility** | Select audio and MIDI devices, set up clock and routing, and load or save projects. |

## Sound engines and parts

The four slots play independently while you edit any page. **Synth** has two
oscillators, waveform shaping, and mono-legato glide. **Metallic** has
semitone-snapped tuning for new edits and controls for model, folding, sweep,
and feedback. **FM** has selectable operator algorithms, ratios, and index
controls. Native engines have filter and amp pages with free-time or
tempo-synced envelopes.

Use the **Part** selector for up to 16 named sound and modulation snapshots
per project. The selector shows a pending switch as `P01 > P02`. Parts can
switch immediately or at a configured musical boundary and can be recalled
with MIDI Program Change. Engine presets let you reuse individual sounds.
Plugin chains are shared across parts. [Parts and presets](Windows/PARTS_AND_PRESETS.md)

## Modulation and MIDI

- Each curve has up to eight vertices and eight assignable routes. Use free or
  tempo-synced rates and optional MIDI CC output.
- An LFO can move a curve vertex and modulate a sound or plugin parameter at
  the same time. Set the two amounts independently.
- **MOD 1 / MOD 2** markers open the corresponding editor. Live modulation
  appears around the knob while the base setting stays visible.
- In standalone, enable multiple MIDI inputs, choose separate MIDI and clock
  outputs, and use **Auto Channel** to play the last selected sound slot.
  **A–H MIDI Learn** maps controller knobs to the visible controls. Fixed CC
  assignments remain available for sequencing.

[MIDI CC reference](Windows/MIDI_CC_REFERENCE.md) · [Windows guide](Windows/README.md)

## Plugins and return effects

The standalone app can host a VST3 or CLAP instrument in any sound slot, with
four serial insert slots per sound. Use the power icon to bypass an insert and
the pop-out icon to open its editor. Assign four controls per insert to the
FX page. Each instance saves its assignments with the project, and new
instances reuse the last layout for that plugin.

**MIX → RETURN FX** has a separate insert chain for the stereo device return.
The project saves the chain. Monitoring compensates for reported plugin
latency. Individual Digitakt stems and `DT-Main.wav` capture the direct inputs.
Enable **Record Companion mix** to include the processed return in the final mix.

## Recording a take

1. Select the audio device in **Utility → Audio**.
2. Open **MIX → REC → INPUTS**. Assign and arm the mono or stereo device lanes
   you want to record, then click **Enable assigned inputs**.
3. Click **MAIN OFF** to enable **MAIN ON** for a separate stereo
   `DT-Main.wav`. Both named Main inputs must be enabled. For drivers with
   generic channel names, you can assign the pair manually as a stereo lane.
4. Choose a takes folder, including an external SSD. The app remembers it.
5. Use **REC: FREE** for manual recording or **REC: SYNC** to arm a take for
   transport start. The take folder contains aligned 24-bit WAVs, two
   modulation CC lanes in `Modulation.mid`, and a `Recording.json` manifest.

The recorder always captures the four Companion stems. The standalone app
also owns hardware device input selection, monitoring, and plugin hosting.
Inside a DAW, the exported Companion runs as an instrument and follows the
host transport. [Recording and routing guide](Windows/RECORDING.md)

## Copperwild

Click the small ruin rune on **MIX → REC** to open the optional recording RPG.
Choose Weaver, Channeler, or Listener and bring one tool, one wrap, and one relic
on each expedition. Completed takes earn progression through recording time,
modulation, and audible engine use. Discoveries and equipment hints appear in
the journal. Characters can be saved and exported. [Copperwild guide](Windows/COPPERWILD.md)
