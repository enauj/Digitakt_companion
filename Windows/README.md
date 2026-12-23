# DTX Companion for Windows — preview 0.35.1

Original Companion code and documentation: MIT, copyright 2026 Elias Naujoks.
See `LICENSE.txt` in the package, or `../LICENSE` in the source. JUCE, ASIO and
other dependencies retain their own terms in THIRD_PARTY.md; the compiled app
and plugins are not licensed solely under MIT.

Open the packaged `Digitakt Companion.exe` in `dist/0.35.1/`. Close the current Companion before
launching the new version (the app allows one instance). The standalone app and VST3/CLAP instrument
exports share a single-page yellow/black pixel interface. Home arranges the
tracks in two rows of four.

Preview 0.35.1 separates LFO engine and vertex depth and remembers FX knob defaults across projects.

Preview 0.35.0 adds clickable M1 and M2 markers, an ENGINE destination
on every LFO page and assignable FX knobs. Click a marker beside a
MIDI address to open the matching curve designer.

Preview 0.34.1 shows M1 and M2 beside modulation destinations, adds live
knob arcs and graph overlays, and shows each route's output on ASSIGN.

Preview 0.34.0 adds **Auto Channel** under **Utility > MIDI I/O**. Play the
selected engine or hosted instrument without changing your controller's channel.

Preview 0.33.1 fixes delayed Windows MIDI clock and transport messages.
The interface uses a slightly softer yellow, with matching dim labels in
Preferences. Find all four engine channels under **Utility > MIDI I/O**.

Preview 0.33 restores pixel knobs and revises the 5×7 letterforms. The
plugin window has a pixel title bar and close button. The editor inside
belongs to the plugin. Open **Utility > MIDI I/O** for inputs and clock.
The ASSIGN page now pairs each destination with its own Amount knob.

Preview 0.32 widens the four engine strips in COMP MIX and keeps Return and
Master compact. Use the Digitakt itself for the hardware mix or open DT MIX
for remote control. REC meters only display levels. The standalone app now
supports four effects per track. Save a separate copy of older projects if
you plan to reopen them in older versions. The new project layout is v12.

Preview 0.31 adds vertical mixer faders, twelve vertical recording meters and
one-click plugin windows. Graphs scale smoothly with the window.
The yellow pixel labels, control mappings and REC-only [Copperwild](COPPERWILD.md)
entrance stay in place.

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

Preview 0.21 gives Copperwild a smaller yellow-clad scavenger, Moss Cape and Twig
Blade, with a wider open landscape and ivy-covered ruins. Early finds arrive at
2, 5, 10 and 20 cumulative recorded minutes before settling into thirty-minute
intervals. Level 2 needs about five quiet minutes; short takes accumulate normally.
The World view shows time remaining to the next find. Save/export controls remain
in Copperwild SETTINGS, and the Coilkeeper lore remains in the item ledger.

Preview 0.20 revises the optional recording RPG: click the small planted doorway
in track 8 > REC to visit Copperwild. The yellow interface uses slim scavengers,
red copper salvage and blue-grey circuit ruins. Weaving, Channeling and Listening,
slow XP, endless encounter depths and thirty salvage objects replace the earlier
fantasy classes and fast progression. SETTINGS provides SAVE, LOAD (including a
new scavenger), EXPORT and IMPORT. See [Copperwild](COPPERWILD.md) and the
[lore and item ledger](../COPPERWILD_LORE.md).

## Parts and engine presets

Home now has sixteen part buttons below its cards. Edits stay with their part;
click or send Program Change to switch immediately, on a beat grid or after a
beat wait. Right-click a part for copying and timing/PC configuration.
Right-click a sound track and choose **Engine presets** to save a named sound
or load one. Track 8 REC now shows eight routed hardware input meters and four
Companion stem meters. See [parts, presets and meters](PARTS_AND_PRESETS.md).

## Activity bezel

Every page, including Home, has four numbered segmented audio meters on the
left and two signed modulation strips on the right. The extra border widens
the default window to 1008 x 600; the 480 x 300 control area keeps its size.
The whole interface scales together when resized.

Audio meters show each Companion sound track after its insert chain, output
level and alignment, before the master level. They rise immediately, fall
smoothly and briefly hold peaks. The unlabelled height is perceptual; there is
no dB scale. These four meters measure Companion tracks, not the hardware
Digitakt inputs. Device stop clears them.

The two curve strips show each curve's signed output after Depth. The centre
notch is zero; a bypassed curve dims at zero. A small yellow square beside
transport pulses on each beat while a clock is available and playing. In a
DAW it follows host transport; in standalone it follows the selected clock.

### Reading modulation

Look for **M1** on the left of the CC address and **M2** on the right.
A filled marker means that curve contributes a nonzero offset. An outline
means it is assigned but currently contributes zero, including when bypassed.
An unassigned control has no marker.

The outer arc on a knob runs from the base pointer to a small square at the
combined live value. When the offsets cancel, hit a limit or stay within the
same discrete step, both markers can be lit without the pointer moving.
On FILT and AMP, a pale line shows the live shape over the darker base graph.
On ASSIGN, each route's bar shows its signed output before combination.
Left is negative, right is positive and the centre tick is zero.

Visible knob values briefly brighten on MIDI/host parameter
changes or changing effective modulation, including vertex modulation. Moving
modulation pulses at most four times per second. Manual drags suppress the
flash; switching pages does not create false activity. Text retains the stored
base value and flashing does not write parameters, MIDI or project state.

## Tracks and navigation

- **1–4:** independent Synth, Metallic or Four-op FM engines, each with four
  voices, its own patches, receive channel and insert chain. Defaults are
  Synth / Metallic / FM / Synth. Standalone can also use a VST3/CLAP source.
- **5–6:** two independent modulation curve editors with eight free routes each.
- **7:** Digitakt I delay/reverb and all eight hardware tracks' own sends.
- **8:** Companion/Digitakt mixer and multitrack recorder.

Right-click a sound tile, click its **...**, or right-click its page title to
assign an engine. Right-click tracks 1–8 to set their input channels. Yellow title
or Escape returns home. Space plays a test note on the last sound track; **!**
sends panic. LOAD/SAVE stores projects. **Ctrl+,** (**Cmd+,** on Mac) opens Utility for device/routing/transport
settings. All four sound tracks keep sounding while you edit other pages.

Native tracks use **OSC / FILT / AMP / FX** sections (FX is standalone-only).
Click **OSC again** on the Synth engine for its second page with Mode and Glide;
the separate VOICE tab is removed. Click **FILT again** on any native engine for
its second page with Slope. The header shows 1/2 or 2/2, and sections remember
their last subpage per track while the editor remains open. Metallic/FM have
one OSC page. The plugin-host chain pages retain their existing navigation.
Paired bottom buttons now show the current or remembered subpage inline, such
as **OSC2/2**, **FILT1/2**, **CURVE2/2** and **ASSIGN1/2**. The section name and page counter now use the same large pixel lettering.

## Fixed MIDI addresses

**Incoming parameter locks no longer depend on the selected page.** Each function
has its own CC; numbers and channels appear beneath the knobs, including the
curve editors. Use [MIDI_CC_REFERENCE.md](MIDI_CC_REFERENCE.md) for the complete
map and update the Digitakt's CC assignments. Earlier eight page-following CC
assignments are retired; old patches still load their sound settings.

Standalone sound channels default to 9–12; DAW sound channels to 1–4. Curve
channels default to 13/14; Companion hardware-FX input to 15. Share channels only
for intentional layering. Synth OSC uses CC16–23, Metallic OSC24–31, FM40–47,
filter48–55, amp56–63 and inserts 72–79 and 102–109. Source PARAM macros use80–87; MIX88–95.

Built-in OSC/FILT/AMP pages display DSP units and choices. FILT places filter
Attack/Decay/Sustain/Release on its top row and Cutoff/Resonance/Type/Env Amount
on its bottom row for Synth, Metallic and FM. Their CC numbers and automation
parameter IDs are unchanged. FILT and AMP replace the upper four knob drawings
with a continuous ADSR envelope. Drag vertically anywhere in the four original
Attack/Decay/Sustain/Release columns to edit that stage; values and CC/channel
labels remain below. Each A/D/R segment has its own width range, with attack
anchored left and release anchored right. Changing decay cannot reshape those
two segments; sustain only raises/lowers the plateau. The sustain hold fills
the space between stages and is illustrative, since a held note can sustain
indefinitely. This is a control diagram, not a common seconds axis; time labels
still show actual DSP values. Shading and an edited-stage highlight
clarify the envelope. Shift gives fine adjustment. Double-click a sound parameter to
reset it. Waveform/filter
type are continuous morphs; model/algorithm/tuning/ratios/sync are stepped.

Double-click an app/plugin knob to reset its real default. Right-click for
**Reset to default** and, on eligible sound/insert controls, **Add Mod curve1/2**.
A new route starts at +25% in a free matrix slot; an existing assignment keeps
its amount. Assigned controls offer **Edit** (opens the relevant ASSIGN page)
and **Remove**. A full matrix disables Add and leaves all routes untouched.
Mixer and modulation controls also support reset. Vertex reset uses its stable
ID; custom vertices reset to X50%, Y0%, Bend0 subject to neighbour constraints.
Hardware factory defaults are unknown, so their reset entry is disabled.
Plugin macro/FX slot configuration remains in the same right-click menu.

On FILT, the lower-left two columns share a filter-response graphic: left E
edits cutoff, right F edits resonance. The graph follows the selected filter
type/blend and resonance peak; type and envelope-amount controls remain to its
right. It shows the base response before modulation, envelope offsets and output
drive. The centre type positions (MIDI63/64) select pure BP. Preview0.12 corrects
unwanted top-end amplification in the previous filter core, so existing patches
can sound different. See [measurements and details](FILTER_RESPONSE_NOTES.md).

The response now places 0 dB halfway down the plot, with a -36 to +36 dB display
range. **FILT2 / SLOPE (CC68)** selects 12/24/36/48 dB/oct for LP/HP, or
6/12/18/24 dB/oct on each side of BP. Additional TPT sections use non-resonant
settings; resonance remains on the first section. BP centre gain is retained.
The full-width FILT2 graph follows slope; the main FILT1 plot does too. The
default is 12 dB/oct, preserving the previous single-section sound. Higher
slopes alter the response and level around cutoff. Slope and Synth glide can
also be modulation destinations; Mode remains a manual voice setting.

## Modulation curve editors

In free mode, **GRID** selects **8 × 4**, **16 × 8**, **32 × 16**, or
**Snap off**. In BPM mode, the horizontal grid follows the full curve length
after the rate multiplier. Choose beats, eighths, sixteenths, eighth triplets,
or sixteenth triplets and set the vertical divisions separately. A short final
interval stays short if the cycle ends between grid lines. Grid settings save
independently for MOD 1 and MOD 2.

Drag a vertex, double-click to add one, or use **POINT X** and **POINT Y** to
snap to the grid. Hold **Alt** (**Option** on Mac) for temporary free movement.

Hold **Ctrl** or **Cmd** while dragging a knob to snap it to useful values.
Curve and LFO rates step through common beat lengths in BPM mode and
common frequencies in free mode. Other controls use their native steps where
available. **Shift** still gives fine adjustment.

Each editor has four section buttons: **CURVE / ASSIGN / LFO / MIDI**.
CURVE and ASSIGN each contain two pages; LFO contains four. Click the selected
section again to cycle its pages. Large counters appear in the bottom buttons
and the top-right header. Returning to another
section recalls its last subpage for that curve while the editor remains open.
MIDI has one page. The two curve tracks maintain independent navigation.

- CURVE1: drag square vertices. Double-click empty graph space to add one (up to
  eight including endpoints); right-click an interior point to delete it. The
  three knobs below the graph are **BEND / POINT X / POINT Y** for the selected
  vertex. Endpoints retain X=0/1 and interior vertices cannot cross.
  The bright yellow line is your editable curve. A continuous softer-yellow line,
  brighter than the grid,
  behind it shows the LFO-adjusted result only when it differs; click **LFO PREVIEW** to hide/show
  that overlay independently for each editor. This display setting does not
  bypass an LFO or change the sound, CC output or saved curve.
- CURVE2: **RATE / MULT / DEPTH / LOOP / BIPOLAR / DIRECTION**. Rate and setup are together
  here; the separate SETUP and RATE tabs are removed. LOOP off holds the final
  point. DIRECTION reverses playback from its current position; reverse one-shots
  hold the left endpoint and restart begins at the selected edge. R restarts; the CURVE1 footer toggles MOD ON/OFF (CC29), and CC30 restarts.
- **ASSIGN** has eight routes per curve. A route connects the current curve
  to one parameter on a sound track. Click **+ CHOOSE** or an existing
  destination to pick a track and parameter. Drag Amount below it to set
  the strength and direction. A negative amount reverses the response.
  Click ASSIGN again to switch between routes 1–4 and 5–8. Select
  **Clear destination** to disconnect one route without losing its amount.
  Several routes can address the same target. MIDI64 and double-click restore
  exact zero; amounts span -100% to +100%.
- LFO 1–4 share one section button. The upper **VERTEX** selector targets
  a point on the curve. Use **ENGINE** at bottom left to pick a track and
  a native parameter, a mapped FX knob or an automatable parameter of a
  hosted instrument. The MIDI note trigger channel is shown underneath.
  Drag **AMT** below ENGINE to set its signed depth. **VERT AMT** sets vertex depth. Clear either independently.
  The direct signal uses the LFO output before curve Depth and consumes
  none of the eight ASSIGN routes. It follows the curve bypass switch.
  Hosted source destinations use the plugin parameter index. Check them
  after replacing an instrument or updating one that reorders parameters.
- MIDI contains the existing CC output enable, address/channel and min/max.

Both curves keep running independently of the visible page. Depth, curve output
and signed route amount multiply; offsets sum before clamping. Native DSP and
standalone insert modulation preserve base knob/automation values and saved
plugin states. Timing remains once per audio buffer, not audio-rate modulation.
Vertices have stable **V1–V8 IDs** and their own X/Y/bend CCs. The graph labels
these IDs; the selected point's addresses appear above the graph and beneath
its knobs. Inserting/deleting another point does not redirect an existing ID.
New points use a free ID; deleting a point disconnects its LFO targets. See the
CC reference for all 24 vertex addresses on each curve's channel. Previous
selected-point CC17/18/19 aliases are retired; direct vertex CCs ignore selection.

**LFO 1–4** are independent sources on each curve. Click VERTEX to choose a
vertex's X, Y or outgoing Bend/Z. Adjust signed Amount, Rate, waveform, Phase,
Multiplier and Trigger. Rates retain the odd beat lengths and independent speed
multipliers. New sources are unassigned at neutral zero.

TRIGGER has **Free / Transport / MIDI Note** modes. Free phase continues through
transport starts. Transport resets on Start/restart or play rising; in BPM mode
it follows running transport beats. MIDI Note waits for a positive-velocity note
on this curve's receive channel (shown at E, default13/14), then runs and resets
on each later note. Note-off/velocity-zero does not trigger. BPM Free/MIDI modes
use the current tempo even while stopped. R/CC30 explicitly restarts all phases;
MIDI Note then waits for the next note. Global MOD bypass still disables output.
Legacy LFO1/2 smoothing remains in saved state and CC108/116, with bypass on
CC109/117. New Trigger knobs use distinct addresses.

The bright curve and numbered squares are editable base points. The softer-yellow
curve shows the current LFO result. Base values stay unchanged. X remains ordered,
endpoints stay fixed, and Y/bend clamp to valid ranges. LFOs sum on shared targets.
All four sources, trigger modes, direction and page choices save in the project.
Modulation remains once per audio buffer; the end-of-block note-trigger phase
uses the last note's sample offset. This does not add sample-accurate modulation.

## Rate multipliers and MIDI curve output

The curve MULT lives on CURVE2; each LFO MULT lives on its own LFO page.
Each MULT knob contains two ranges of fifteen factors: **FREE** followed by
**BPM**. Its value reads, for example, FREE X2 or BPM X2. Select FREE for the
existing Hz behavior, or BPM for beat-synchronized playback. No separate Sync
knob or right-click mode switch is required. BPM still follows the selected
clock/DAW tempo. The curve and Transport-trigger BPM LFOs require running
transport; Free/MIDI-trigger BPM LFOs can run at that tempo while stopped. Rate, factor and mode retain the existing underlying values, so
opening an old project or switching sections does not change the sound.

Base synced durations are 0.25–32 beats in quarter-beat steps, so 3, 5 and 6
beats are exact choices. The speed multipliers are **/16, /8, /6, /4, /3, /2,
x1, x2, x3, x4, x5, x6, x8, x12, x16**. A 6-beat base with x2 completes a cycle
in 3 beats; /2 takes 12 beats. In free mode the multiplier scales Hz instead.
Base rate and multiplier remain separate, saved controls. Older synchronized
projects migrate their previous durations with x1 and retain their timing.
The redundant vertex selector and CC28 remain retired. MULT shows two incoming
CCs underneath: its existing factor CC and its existing clock-mode CC. These
remain separate MIDI functions so prior parameter locks retain their meaning.
LFO Active CC109/117 and saved bypass states remain compatible without an Active
knob. A bypassed legacy LFO reads OFF at AMOUNT; editing that amount reactivates it.

On each curve's **MIDI** page, choose **CC OUT / CC NUMBER / OUT CH / MIN VALUE /
MAX VALUE**. Live output defaults OFF. Enable it to send the resulting curve as
7-bit CC through the standalone's selected MIDI output, or through the DAW
plugin's MIDI output. Defaults are CC20 and CC21 on output channel 12; choose
addresses appropriate to the receiving device. This output channel is separate
from the curve's input channel. Updates are limited to 50 Hz and unchanged live
values are coalesced. Bipolar output maps -1/0/+1 to 0/64/127 before the selected
min/max range; depth is included. Reversing min/max inverts the output.

## Track 8 mixer and recorder

Drag any strip vertically. Hold Shift for fine changes. Double-click a Companion
strip to restore its default. The fader shows gain and the thin meter beside
it shows signal. The return meter reads the selected input even when monitoring
is off. The mixer receive channel appears above the strips and the CC for each
fader appears underneath.

**COMP MIX** controls Companion 1–4 levels, the device stereo return gain and
the shared master. Return monitoring remains an explicit Routing
setting. Companion levels are the same saved levels used by each track's MIX
control; the master is a separate, smoothed output gain.

**DT MIX** edits all eight Digitakt track levels using CC95 on the hardware track
channels configured under DT FX. Unset values display --;
Companion does not query the hardware. Configure the MIDI output and enable
Digitakt RECEIVE CC/NRPN first. These are hardware faders, not local per-input
monitor gains; the Digitakt's pre/post-fader USB setting determines what changes
in its individual capture streams.

**REC** has RECORD/STOP, FOLDER and INPUTS. The recorder detects the selected
interface's input/output channel names, then lets you allocate up to64 named
mono/stereo device lanes. Use Add lane, All mono or All pairs; assign left/right
channels, arm lanes and click Enable assigned inputs. External inputs, main
returns, internal tracks and driver loopback inputs can all be selected when
exposed by the device. No Digitakt-specific input layout is assumed.

The eight left meters follow the first eight lanes, or raw inputs when no lanes
are assigned. The four right meters follow Companion stems. A pale line holds
the recent peak. Hover for the source, availability and peak in dBFS. An
unavailable input shows `--`. The meters are read-only.

Companion1–4 stereo stems and two modulation CC lanes always record. An optional
Companion mix captures the final app output. Device outputs are listed as
playback destinations; actual hardware output/loopback capture requires a driver
input. Each available lane gets its own24-bit WAV, alongside Modulation.mid and
Recording.json. All files share a start and sample count. Device lanes are taken
before monitoring; Companion stems include effects/track levels/alignment and
precede master, while the optional mix is post master.

Select any supported audio interface in Audio, then allocate its exposed
inputs. The Digitakt I Overbridge ASIO table includes main L/R, eight internal
tracks and external L/R; other devices/modes can expose different layouts.
The same recorder supports Digitakt II or other devices without special presets.
Driver channel exposure determines what can be recorded. DT MIX / DT FX controls
remain Digitakt I-specific MIDI controls.

Assignments save device/channel names and physical indices, so disabling an
earlier input does not redirect a lane. Missing, disabled or wrong-device lanes
are listed as unavailable and omitted. Device changes safely finalize a take;
background disk writes and a shared FIFO retain the existing recorder behavior.
Monitor left/right are now independent device input selectors. See
[RECORDING.md](RECORDING.md) for complete setup, migration and timing boundaries.

## Simple synth voice and glide

The simple Synth engine has voice controls on **OSC2** (click OSC again): choose **Mono Legato** with MODE,
set GLIDE time (0–2 seconds), and overlap held notes. Pitch slides to the latest
note while oscillator phase, envelopes and filter state continue. Releasing the
latest note returns to an older held note. Separate notes start at their own
pitch; Poly remains the default. CC70 controls Mode and CC71 Glide on the sound
track's channel, independently of the visible page. The standard sustain pedal
(CC64) holds/release-latches keys as well. Metallic/FM retain polyphonic behavior.

All native engines now use a 4 ms switch-and-ramp correction on active voice
retrigger/steal, removing the measured reset-boundary step without adding note
latency. A high-cutoff/low-resonance filter stability bound was also corrected.
Research, before/after measurements and limitations are in
[DSP_RETRIGGER_NOTES.md](DSP_RETRIGGER_NOTES.md). Listening on the actual setup is
still useful; other sources of clicks are not ruled out by the numerical test.

## MIDI ports and USB clock

In the standalone app, open **Utility > MIDI I/O**. Tick any combination
of connected Windows MIDI inputs. Notes, CCs and program changes from those
ports share the track channel map. Set T1–T4 under **Engine Channels**
or right-click a track to set its channel.

Set **Auto Channel** to a free channel (for example CH 1 with the default
standalone layout) and set your keyboard to send on that channel. Select T1–T4
to choose the destination. The readout shows the last selected sound slot,
which remains playable in REC, the mixer, curve editors and DT FX. You can
switch slots while holding a chord. Key releases go back to the original slot.

Auto is Off until you choose a channel. It takes priority over fixed engine,
curve, mixer and hardware control assignments on that channel. Other channels
keep working as before. Part program changes and clock routing are unchanged.
Companion saves Auto with the standalone MIDI ports across projects.

Only **Sync Input** supplies external timing. Removing an enabled port
releases held notes. A disconnected port stays selected for reconnection.

- To drive a USB MIDI interface, select **Companion / internal tempo** as
  Source. Choose its output port under **Clock Out**. Enable clock and
  transport receive on the destination. Select **Tempo** to set BPM and
  start, continue or stop. Clock runs at 24 pulses per quarter note while
  audio is active, including while transport is stopped.
  At 148 BPM, successive pulses are about 16.89 ms apart.
  **CLOCK OUT / INTERNAL** in MIDI I/O or Tempo means Companion has
  recently queued pulses. Check the receiving device to verify sync.
- To follow external equipment, select **External MIDI input**, enable
  the device and choose it as **Sync Input**. By default the incoming clock
  stays local. To relay clock, Start, Continue and Stop to another device,
  select **Clock Out** and enable forwarding. Avoid a feedback loop back
  to Sync Input. Local transport buttons still send transport on Clock Out.
- **MIDI Out** carries Digitakt FX, hardware levels and live curve CCs.
  Incoming notes are never echoed. The control and clock ports can be
  different, shared or individually off.

Port choices and forwarding are saved with the standalone session. The
previous single output becomes both outputs when migrating. Projects keep
tempo and source. Loading a project does not send Start or Continue.
DAW plugins follow the host. The audio device must be running for timing.

Click the home BPM, press **T** or open **Utility > Tempo** for setup.
The top-right triangle starts playback and the square stops it.

## Stereo return and relative latency

Utility > **Audio** lists the available input channels. Select the audio
input carrying the Digitakt's stereo mix and the output you listen to, enable the
input channels, then open **Routing** and enable return monitoring.
Monitoring defaults off; return level and routing settings save with sessions.

This adds the selected stereo input to Companion's four sound tracks. Driver
buffer size, reported input/output latency and return peak are displayed. A
**−250…+250 ms** relative adjustment delays the Companion synths for positive
values, or the hardware return for negative values. Insert-chain alignment is
also applied to the return. Use a sharp click from both sources to measure the
relative offset and adjust; this cannot erase the device's round-trip latency.

For a USB-return experiment, the Digitakt I settings are **USB AUDIO/MIDI**,
**INT TO MAIN OFF**, and **USB TO MAIN 0 dB**; listen to the Digitakt output after
routing its capture stream through Companion. Verify that the selected capture
stream excludes USB playback before enabling monitoring to avoid feedback.
The settings are described in the [Digitakt I manual, sections 15.7 and 15.9.1](https://www.elektron.se/wp-content/uploads/2025/07/Digitakt-User-Manual_ENG_OS1.52A_250708.pdf).
This setup is an option to test on the hardware, not a measured synchronization
fix. Separate hardware streams are captured through assigned Overbridge ASIO inputs on track 8; the app does not implement the Overbridge protocol itself. A low driver buffer and manual timing measurement are still relevant.

## VST3 / CLAP instruments and inserts

In standalone, choose a VST3/CLAP instrument on any sound track. CHAIN contains
the source and four serial inserts. Click a slot name to load, replace or
remove a plugin, set its wet percentage or bypass it. Select the entire
`.vst3` bundle directory when browsing. Right-click a PARAM macro to
assign a source or insert parameter. MIX retains the original FX1 and FX2
controls. Use the CHAIN rows for FX3 and FX4 wet levels and bypass.

On built-in engines, click **FX** again to switch between FX1/2 and FX3/4.
Right-click an FX knob and choose **Assign FX knob**, or click the row
heading and select **Assign FX knobs**. Choose an automatable parameter.
Picking a parameter already on that row swaps the two positions. New instances reuse the most recently assigned layout for that plugin across projects. Each
insert instance saves its own mapping by parameter ID with the project.
The fixed MIDI CC and modulation assigned to a knob follow its new parameter.
Older projects default to the first four parameters.

Click the pop-out arrow on a loaded CHAIN or FX row to open the plugin.
HOST also shows an arrow beside each loaded slot on PARAM and MIX.
Repeated clicks bring the same window forward. Opening a
different slot replaces that window. Plugins without an editor use JUCE's
generic parameter controls.

The slot menu has direct browse shortcuts to **Common Files/VST3** and **Common
Files/CLAP**, their per-user `LOCALAPPDATA/Programs/Common/` equivalents, and the
bundled plugins. Missing directories are disabled. Browse remembers the last
folder for the current editor. No scan or system-wide install is performed.

Editors use fitted owned floating windows; oversized fixed editors scroll within
the display. Notes are filtered by each track's channel and normalized to channel
1 inside hosted sources. Mono/stereo main buses, serial wet/dry and latency
alignment (up to 192,000 samples) are supported. Plugins run in process. Nested
hosting, hardware devices and return monitoring are standalone-only.

## Digitakt I FX and sends

Track 7 pages are DELAY / REVERB / DLY SEND / REV SEND. They control hardware
parameters and hardware track sends. Choose MIDI Out in Utility > MIDI I/O, enable
Receive CC/NRPN on the DT, and match its FX and track channels (output defaults
16 and 1–8). Input mapping is separate: Companion listens on channel15 by default.
Only edits send CCs; loading or reconnecting does not replay stored values.

Delay TIME has a configurable **+1 display-to-wire correction** for the reported
one-step discrepancy; other controls default to zero. The calibration panel in
Utility can change any control's correction from −2 to +2 without sending it.
The MIDI payload stays within0–127, so correction can limit the display range.
This is based on the reported device behavior and needs confirmation on the DT;
it is not assumed to be a universal conversion for every parameter/firmware.
`--` means no value was set here; displayed settings are not read back from hardware.

## Projects, builds and boundaries

Current projects (layout11) also store the sixteen-part bank and its PC/timing settings.
They save all four tracks (including glide), two eight-route curves
with stable vertex IDs and four LFOs/trigger modes/direction each, channels, pages,
insert states, hardware calibration, transport source/BPM and return settings.
Old RATE page selections open CURVE2; old MIDI selections open the MIDI section.
0.6 and earlier curves with up to eight points retain their geometry and receive
stable IDs. Larger curves are simplified to eight while keeping their endpoints;
the complete pre-limit point array is retained in the saved curve's
`originalPoints` field for recovery. The original project file is not rewritten
by loading. New LFOs are unassigned, and older voices restore as Poly/glide off.
0.4 moves its FX selection to track7; 0.4/0.5 four-route curves retain their track
assignments and positive amounts, with four additional unassigned neutral routes.
0.1–0.3 shared patches migrate to independent sound tracks. Track1 retains the
previous DAW automation IDs; other tracks use their own prefixes. Missing plugin
states are retained for later restore. Session state is saved on normal exit at
`%APPDATA%/DigitaktCompanion/windows-session.json`.

Use `build.ps1` to build/test/package the standalone, complete VST3 bundle and
CLAP file in `dist/`. Each successful full build also installs or replaces
`DTX Companion.clap` in `%LOCALAPPDATA%\Programs\Common\CLAP`. Rescan plugins
or reopen your DAW to pick up the new build. To package beside a running version, use
`build.ps1 -PackageDirectory dist/0.17.0`. DSP-only builds use `build.ps1 -DSPOnly`. Pinned dependencies
and license notices are in THIRD_PARTY.md; exact checks are in VALIDATION.md.
Physical MIDI/audio loopback timing, firmware-specific display conversion,
listening quality, ASIO and broad DAW/plugin compatibility need real-hardware
checks. Implementation status and broader animated design ideas remain in
`FUTURE_IDEAS.md` (source copy at `../FUTURE_IDEAS.md`). Track8 is the mixer/recorder.
