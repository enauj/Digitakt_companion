# Digitakt Companion for Windows — preview 0.35.1

A native Windows x64 standalone synth and VST3/CLAP instrument, controlled from
Digitakt MIDI or a DAW. This folder contains the Windows project and its native
C audio engine.

[Function overview](FUNCTION_OVERVIEW.md)

## Building on macOS

Install the Xcode Command Line Tools (`xcode-select --install`) and CMake
3.22 or newer. From the repository root, run:

```bash
bash MacOS/build-macos.sh
```

Add `universal` to build for Apple Silicon and Intel. Find the app and plugins
in `MacOS/dist/<architecture>/`. The build also installs the CLAP plugin in your
user plugin folder. [Full macOS build guide](MacOS/README.md)

The original project source and documentation are licensed under the
[MIT License](LICENSE), copyright 2026 Elias Naujoks. Third-party dependencies
retain their own licenses; see [dependency notices](Windows/THIRD_PARTY.md).
The MIT license does not relicense JUCE, ASIO or the combined compiled binaries.

## Run

Close the running Companion, then open `Windows/dist/0.35.1/Digitakt Companion.exe`.

Track 8 has vertical faders on COMP MIX and DT MIX. REC shows twelve vertical
meters with held peaks. Hover over a bar for its source and peak in dBFS.
Pixel knobs and refreshed 5×7 lettering share the same grid. Envelopes,
filter plots and modulation curves scale smoothly with the window.
Click M1 or M2 beside a parameter to open its curve. On each LFO page,
use VERTEX for curve points and ENGINE for direct parameter modulation.
Right-click an FX knob to assign its parameter. The outer arc
tracks the live result while the knob pointer stays at the base setting.

Open **Utility > MIDI I/O** to enable input ports and set T1–T4 under
**Engine Channels**. To play whichever slot you select, set **Auto Channel**
to an unused channel and send notes on it. Selecting REC or a curve editor
keeps the last sound slot active. Auto defaults to Off.

For a USB clock
output choose **Companion** as Source, then select the USB interface under
**Clock Out**. Set BPM in **Tempo**. Leave **MIDI Out** off or select the
device that should receive Digitakt and curve CCs. External clock forwarding
is optional. Keep the receiver's clock output out of the sync input path.

On **ASSIGN**, each route connects one curve to one parameter on one track.
Click a destination and adjust its signed amount below. The R keyboard
shortcut restarts the curve.

COMP MIX gives the four engines wider strips. Return and Master stay on the
right. You can mix the Digitakt on the hardware and leave DT MIX untouched.

The standalone app has four serial effects per track. On built-in engines,
click **FX** again to switch between inserts 1–2 and 3–4. HOST shows the
entire chain. Click the pop-out arrow to open a loaded plugin's window.
Click its name to manage the slot. Save a separate project copy if you
also use versions before 0.32.
The [optional Copperwild game](Windows/COPPERWILD.md) stays behind the REC rune.

Preview 0.30 retains the reviewed interface in the native app. Four slim REC
shortcuts open the actual sound slots; two bottom bars open the actual curve
editors. Their visible strips are 12 logical pixels high, versus 18-pixel RPG
tabs, with larger hit areas. The Ferrite landmark is the app icon and the
rune on REC only. Returning from an editor keeps the RPG closed.

CHARACTER shows four engine practices including Host. Cycle a tool, wrap or
relic in place and use the small i for its description. After two recorded
minutes, A Path Under Roots offers three item approaches in JOURNAL.
The Coilkeeper chapter uses the chosen class, skills and equipment packed
at departure. The World arrows revisit discovered scenery within the region.
Preparation outside a saved take earns no XP.

Preview 0.25 keeps the world as a quiet landscape with recording time, XP,
depth and explored-path progress. The approved traveller appears only on the
character sheet. Encounter sightings are listed at the end of completed journal
entries, with no live enemies or HP display. Scenery stays static and the unused
motion toggle is removed. Existing progression and character saves are retained.

Preview 0.24 uses the approved copper-pack character artwork itself, replacing
the simplified redraw. The hood, scarf, coat, backpack and staff now retain the
original design. Richer Ferrite/Oscillator scenery adds mossy board fragments,
contacts and clearer footing. All scene layers share one logical pixel canvas
before nearest-neighbour display scaling. Artwork preparation stays on the UI
side; recording progress, character saves and audio/MIDI behaviour are retained.

Preview 0.23 brings the approved art studies into Copperwild's native pixel grid:
a compact hooded traveller with a distinct copper backpack, long fuller coat,
staff and one yellow eye glint. Ferrite Ruins now has a single broken gateway,
a faint winding, sparse traces and moss, leaving most of the view dark. Distant
forms use subdued colours. Static scenery is cached per region on the UI side.
The existing rewards, saved characters and recorder behaviour are retained.

Preview 0.22 reworks the world as open circuit-board terrain: copper roads recede
between freestanding temples, huge coils and moss-covered ruins. Oscillator Fields
contains stationary sine ribs, triangle scarps and square-wave aqueducts, like LFOs
that moved long ago. The tiny scavenger keeps a soft folded hood, yellow tunic and
Moss Cape. Source references and the ancient-waveform lore are in the lore ledger.

Preview 0.21 makes the scavenger smaller and gently cute, with more yellow,
a living Moss Cape and a Twig Blade. The wider, sparse landscape shows distant
ruins, open sky and more ivy. Opening finds arrive after 2, 5, 10 and 20 cumulative
recording minutes, then every thirty; level 2 takes about five quiet minutes.
Short takes count together. The World view shows time remaining to the next find.

Preview 0.20 restores Copperwild's compact world layout with a DT-yellow interface,
red copper salvage, blue-grey ruins and green plants. Slim scavengers train through
Weaving, Channeling and Listening. Slower XP, deeper encounters and increasingly
attuned salvage support ongoing progression. Settings adds named local character
saves, new characters and portable JSON export/import. Existing progress migrates
with backups. See the [lore and item ledger](COPPERWILD_LORE.md).

Preview 0.18 adds Copperwild, an optional recording RPG hidden behind a small
moss-covered doorway on track 8 > REC. Saved recordings quietly develop a pixel
adventurer through curve use, mapped incoming CC changes and engine activity.
It opens only when clicked; all rewards are automatic. See
[Copperwild](Windows/COPPERWILD.md) for scope, settings and performance safeguards.

Preview0.17 adds sixteen persistent project parts below the Home cards,
click/Program Change selection with beat-grid or relative waits, named native
engine presets and twelve recorder meters. See [parts, presets and meters](Windows/PARTS_AND_PRESETS.md).

The eight-track pixel interface contains four independent sound tracks,
two independent modulation curve editors on tracks 5–6, Digitakt I effects/send
controls on track 7, and mixer/recorder track 8. Home uses two rows of four tiles.
Assign Synth, Metallic or FM to tracks 1–4 by
right-clicking a tile or clicking its **...** button. The standalone also supports
VST3/CLAP instruments and four insert effects per sound track with floating editors.

Preview0.16 adds a narrow activity bezel on every page: four segmented track
meters on the left, two signed modulation outputs on the right, a beat pulse
beside transport, and brief value flashes for MIDI/automation or modulation.
The original control area keeps its size; the default window is 1008 x 600.

Preview0.12 refines the continuous filter/amp ADSR graphics: sustain changes
only height. The cutoff/resonance columns share a response plot showing filter
type and resonance. A corrected filter core removes the old band-pass top-end
boost; existing patches can sound different. Both middle type CC values select
pure BP. The optional LFO preview is continuous muted yellow again. Values and
fixed CC/channel addresses remain below each control column. See
[measured filter results](Windows/FILTER_RESPONSE_NOTES.md).

Preview0.13 puts Synth voice controls on **OSC2** and adds **FILT2** for
12/24/36/48 dB/oct slopes. Click the same section again to switch pages. Knobs
support double-click reset and right-click reset/add/edit/remove modulation
actions. The filter reference line is lower; the response graph follows slope.
Existing patches keep their original one-section filter and fixed CCs.

Preview0.14 brightens the yellow modulation preview, adds bottom section page
counters and makes ADSR stage widths independent so decay edits no longer
reshape attack or release. These changes affect display only.

Preview0.15 enlarges the footer counters, adds standalone play/stop in the top
right corner, and expands each curve to four LFO pages. Amount sits below
Destination; Trigger selects Free, Transport or MIDI Note on the curve's receive
channel. CURVE2 adds a continuous direction/reverse control. In Digitakt-clock
mode the corner sends transport without generating clock; enable DT Transport
Receive and select its Clock Out port. DAW transport stays host-controlled.

Preview0.10 groups modulation into CURVE, ASSIGN, LFO and MIDI sections. Click
CURVE/ASSIGN/LFO again for its second page. Curve rate/setup live on CURVE2;
each LFO has its own multiplier with FREE/BPM ranges, without Active/Sync knobs.
Filter ADSR is above cutoff/resonance/type/env amount on all native engines.
Existing CC functions, synth automation IDs and saved modulation values persist.

Preview0.9 made the recorder device-based: detected input/output inventories,
up to64 named mono/stereo input lanes, external-input capture, automatic mono/pair
allocation, explicit input enabling and an optional final Companion mix. Routes
follow physical channel identities instead of shifting with enabled channels.
See `Windows/RECORDING.md` for setup and migration.

Preview 0.8 added odd beat lengths and independent rate multipliers on a common
RATE page, live modulation CC outputs, and track 8's Companion/Digitakt mixer
and multitrack recorder. Select enabled Overbridge ASIO inputs for the eight
hardware tracks and stereo main; the four Companion stems and two modulation
CC lanes record alongside them. See `Windows/RECORDING.md` for setup and limits.

Preview 0.7 added eight stable, individually CC-addressed vertices per curve,
two vertex LFOs per curve, a simple-synth Mono Legato/glide page, and native
retrigger/filter stability corrections. See `Windows/DSP_RETRIGGER_NOTES.md`
for the click investigation and before/after measurements.

Preview 0.6 added fixed, page-independent CC addresses, eight freely assigned
signed routes per curve, modulation CC/channel labels, Companion master clock
and transport, a steadier tempo display, optional stereo input monitoring with
manual timing alignment, configurable hardware display correction and standard
plugin-folder shortcuts. Read `Windows/MIDI_CC_REFERENCE.md` before updating
Digitakt parameter locks: the previous page-following CC assignments are retired.

DAW plugin builds are in `Windows/dist/0.35.1/Plugins/`. Copy the complete VST3 bundle
or the CLAP file to a location scanned by your DAW.

## Build

Install CMake 3.22+, Git and recent Visual Studio C++ Build Tools with a Windows
SDK, then run from this folder:

```powershell
.\Windows\build.ps1
```

The script builds the app and both plugin formats, runs the test suites and
packages the outputs into `Windows/dist/`. It also installs the CLAP plugin in
`%LOCALAPPDATA%\Programs\Common\CLAP`. Use `-DSPOnly` to build the native
C audio engine and its tests without JUCE.

## Folder layout

- `Audio/`: native C DSP implementation and public header, required by Windows.
- `Windows/Source/`: Windows app, plugin processor, UI, hosting, modulation and MIDI.
- `Windows/Tests/`: DSP, project-state and plugin integration tests.
- `Windows/Patches/`: factory patch.
- `Windows/third_party/`: pinned JUCE and CLAP dependencies with their notices.
- `Windows/build/`: generated build products.
- `Windows/dist/`: ready-to-run executable, DAW plugins and documentation.
- `Windows/previews/`: UI snapshots generated by the integration tests.

See `Windows/README.md` for operation and MIDI setup, `Windows/VALIDATION.md`
for completed checks, and `Windows/THIRD_PARTY.md` for dependency notices.

See `FUTURE_IDEAS.md` for the remaining animated interface ideas and implementation
status, and `Windows/MIDI_CC_REFERENCE.md` for all page control maps.
