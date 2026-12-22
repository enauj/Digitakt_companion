# Digitakt Companion - Windows feature report

Windows preview 0.35.0 adds clickable curve markers, direct LFO engine and
plugin destinations, and configurable FX knob mappings per insert.

Windows preview 0.34.1 adds per-parameter M1/M2 markers, live knob arcs,
filter and envelope overlays, and signed route meters on ASSIGN.

Windows preview 0.34.0 adds an optional Auto Channel to standalone MIDI I/O.
Notes and CCs follow the last selected engine, including a hosted instrument.
Held keys and sustain release on the slots where they were played.

Windows preview 0.33.1 fixes delayed MIDI scheduling, shows clock output
activity and groups the four engine channels in MIDI I/O. It supports multiple enabled MIDI inputs, a single
external sync input, independent clock and CC ports, and optional clock
forwarding. Each curve has eight clearly labeled routes. Knobs, plugin
title bars and pop-out icons use the yellow pixel grid.

Windows preview 0.32.0 adds two more standalone inserts per track. The four
engine faders show slot numbers and engine types. Pop-out arrows open loaded
plugins. Labels have more space around borders, graphs and controls.

Windows preview 0.31.0 adds vertical faders to COMP MIX and DT MIX, vertical REC
meters with peak readouts, and direct plugin editor buttons on HOST and FX.
Knobs, envelopes, filter plots and modulation curves render at window resolution.
Existing projects, recording formats, fixed CCs and Copperwild rules still apply.

Preview 0.30.1 fixes equipment-info pointer clicks across UI refreshes, uses a
lowercase i and reads the latest selected item. Header counters and beat pulses
have separate positions; the REC return label is slightly lower.

Preview 0.30 adds the approved First Winding, Underbus Gardens, Memory
Orchard and Ceramic Rain landscapes. Known-place arrows browse scenery within
the selected region without changing the expedition destination or progression.
The REC-only rune is beside recording status on the right, below the controls.

Preview 0.29 adds a dated item acquisition log, explicit equipped-class
and engine-practice headers, and the connected First Winding / branch / Open
Turn / Unlit Return chapter with optional Ceramic Rain. Player progression,
physical item gates and one-time chapter gifts settle on the reward worker.
Preparation XP and Host story integration remain absent.
Version 0.35.1 targets Windows x64 standalone, VST3 instrument and CLAP instrument.

## Preview 0.28 - Host and equipment interaction
Host is an engine practice, not a fourth calling. It exposes the existing
hosted-instrument XP counter under The Borrowed Presence: an outside voice can
be powerful, but something may listen back through the invitation. The danger
and unusual rewards are lore and future possibilities only; Host is not added
to the story graph. Weaver, Channeler and Listener remain the three choices.
Preparation XP remains out.
Equipment selection cycles in place with a click or scroll. A separate I target
inside the right edge opens the equipped item's description without changing
the loadout. The previous inventory/EQUIP menu below is superseded. Musical
shortcuts remain slim at 12 visible pixels, with clear space around the letters;
paired page counters use smaller text and a wider gap.
Preview 0.27 restricted the RPG entrance to REC and added explicit calling
selection and three prepared-return encounters. Exact departure item identities
remain in the journal. The broader narrative graph is still draft. Preparation
outside recorded takes does not earn XP.
Preview 0.26 implements the slim native recorder shortcuts, shared landmark
rune and application icon, discipline/engine reading cards, item inspection with
unlocked inventory, explicit equipment selection, first-entry note and first
persistent journal choice. Schema-4 migration retains existing progress; later
narrative chapters remain drafts. Audio processing/telemetry is unchanged.
Preview 0.25 removes traveller, creature and companion overlays from the World
page. Cached landscape art sits beside expedition/path progress instead of enemy
HP. The approved sprite stays on the character sheet. Completed journal entries
record encountered species in an optional sightings field; older entries remain
readable. No audio collection or progression rules change.
Preview 0.24 imports the approved traveller sheet unchanged and prepares a small
24-by-34 RGBA sprite from its actual artwork. Outer black matte becomes transparent
while the enclosed face remains opaque. Richer cached backgrounds add footing and
ruin fragments in Ferrite Ruins/Oscillator Fields. World layers are composited on
one logical-pixel canvas before final scaling. Images decode only on the UI side;
the audio activity collector, reward rules and character format are unchanged.
Preview 0.23 implements the approved copper-pack traveller as a fixed 16-by-18
native sprite with one right-shifted yellow eye, dark hood, long coat and staff.
Sparse dark scenery follows the approved first-level background; other regions
share the reduced detail and distance palette. UI-owned per-region scene caches
avoid rebuilding static architecture during animation. Runtime art uses native
pixel data/primitives rather than loading the large generated concept pictures.
Preview 0.22 replaces side-on scenery with open circuit-board ground, receding
copper traces, freestanding temples and coils. Oscillator Fields has stationary
sine, triangle and square-wave architecture. The scavenger retains a soft folded
hood and existing gear. Rendering remains native pixel primitives, without copied
reference assets or live modulation driving the ancient structures.
Preview 0.21 adds a smaller, gently rounded scavenger with more yellow and a little
moss green. Twig Blade/Moss Cape starters return; the wider vignette has sparse
horizons, distant structures and more overgrowth. First finds arrive at 2/5/10/20
cumulative recorded minutes, then every thirty; level 2 costs 10 XP and the first
discipline rank costs 5 skill XP. A next-find countdown uses completed recorded
time. Existing inventory/XP and character portability are retained.
Preview 0.20 adds the DT-yellow interface, red copper salvage, blue-grey structures
and slim circuit scavengers. Weaving/Channeling/Listening callings, thirty items,
slow recording rewards, scaling encounter depths and salvage grades support
ongoing progression. Named character snapshots, portable export/import and
outgoing recovery copies are available in SETTINGS. Schema-1/2 migration preserves
XP, inventory, identity and previously unlocked regions. Lore and future strata
are tracked in `COPPERWILD_LORE.md`; draft strata are not playable regions.
Preview 0.18 adds the first three Copperwild RPG milestones in the standalone:
bounded recording/curve/CC/engine progression, persistent automatic awards and a
hidden REC-page World/Character/Journal/Settings view. The recorder controls stay
available, the game starts closed, and reward work runs off the audio thread.
See `Windows/COPPERWILD.md` and `Windows/VALIDATION.md` for scope and checks.

## Current features
| Area | Implementation |
| --- | --- |
| Parts / presets | Sixteen persistent internal-engine/curve parts; timestamped click/PC requests with immediate, aligned or relative beat switching; named native engine sound presets |
| Recorder meters | Eight mapped device/recorder-lane meters plus four Companion stem meters before and during capture; disabled/missing inputs are marked unavailable |
| Tracks | Four independent sound tracks with separate voices, patches, engine assignments, MIDI channels and inserts; modulation on tracks 5–6, hardware FX on track 7, track 8 mixer and recorder |
| Engines | Synth, Metallic and Four-op FM assignable to each sound track; four-voice polyphony plus optional Synth mono-legato glide; 4 ms retrigger correction and corrected trapezoidal SVF |
| Sound controls | Paired OSC/voice and FILT/slope sections; actual units/choices and fixed CC/channel labels; independently sized ADSR stages, shared cutoff/resonance plot with lower reference line, selectable12/24/36/48 dB/oct cascades; double-click defaults and right-click modulation actions |
| UI | Yellow/black 480 x 300 control canvas inside a 504 x 300 activity bezel, original bitmap font, two rows of four home tiles, one page visible at a time; four audio meters, two signed curve strips, beat pulse and MIDI/modulation value flashes |
| Modulation | Two independent editable curves with up to 8 stable CC-addressed vertices and outgoing curvature, free/tempo sync, loop/one-shot, eight free native/insert routes per curve, signed amounts with exact neutral centre; four vertex LFOs per curve with free/synced rates, wave/phase/smoothing; preserves base parameter values; quarter-beat sync and /16–x16 multipliers; source-local MULT controls with FREE/BPM ranges; paired Curve/Assign sections and a four-page LFO section, source trigger modes and continuous reverse playback |
| MIDI | Per-track receive channels, fixed page-independent CCs for every function, separate curve channels, optional live modulation CC outputs and recorded CC lanes; incoming or generated 24-PPQN clock/start/continue/stop, corner transport toggles in either standalone clock mode, steady BPM display and panic |
| Stereo return | Optional mono/stereo input monitoring, return gain and signed relative timing adjustment; reported device latencies; no automatic hardware calibration |
| Standalone hosting | Per-track Windows VST3/CLAP instrument and four serial inserts, macros, wet mix, bypass, saved plugin state, standard Common Files/user folder shortcuts and owned floating editors |
| Digitakt I controls | Delay/reverb parameters plus all eight hardware audio tracks' delay/reverb sends, configurable output/channels and per-control display-to-wire correction |
| Recorder / mixer | Up to64 named mono/stereo device lanes, four Companion stems and optional app mix; detected input/output inventory, external-input capture, stable physical assignments, two tempo-aware CC lanes and full source manifest; track/master/return and Digitakt I hardware faders |
| DAW builds | Four native sound tracks, modulation, per-track automation, host transport and full project state |
| State | Complete project/session save and restore, earlier Windows preview migration and missing-plugin state retention |

## Architecture
`Audio/AudioDSP.c` provides the native C synthesis library. The JUCE processor in
`Windows/Source/Processor.cpp` owns four DSP instances, MIDI routing, stereo mixing,
insert chains and modulation. The standalone adds audio/MIDI device management.
VST3 and CLAP exports share the processor and pixel editor, with device access
and nested third-party hosting reserved for standalone use.

## Validation and remaining work
See `Windows/VALIDATION.md` for actual tests and verification boundaries. The DSP,
legacy patch-state and plugin integration suites cover simultaneous tracks,
modulation, project migration, exported formats and floating editor lifecycle.
Metallic/FM are independent approximations. Physical Digitakt/ASIO operation,
listening quality, broad DAW/plugin compatibility and moving editors between
mixed-DPI displays, physical clock/audio alignment and firmware-specific control display mapping still need real-world checks. Modulation runs once per audio
buffer and targets native synth parameters and the eight insert knobs. Pattern banks, sequencing,
note-triggered envelopes and broader mixer/routing features remain future work.
Recorder implementation status and the remaining visual animation concepts are in
`FUTURE_IDEAS.md`. Recording setup is in `Windows/RECORDING.md`.
