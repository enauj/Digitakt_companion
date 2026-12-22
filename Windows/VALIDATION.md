# Windows preview 0.35.1 - validation

Windows x64 Release. All five suites passed in 47.52 seconds. Checks cover independent signed LFO depths, legacy depth migration, VST3 and CLAP source modulation, and recall of custom FX knobs in a fresh rack.

## Earlier preview 0.35.0 validation

Windows x64 Release on 18 December 2026. **5/5 suites passed in 58.30 seconds**.

| Suite | Seconds |
| --- | ---: |
| DSP audio and MIDI | 2.21 |
| Patch state | 0.12 |
| Plugin formats, hosting and editor | 24.06 |
| Recorder and MIDI | 2.42 |
| Copperwild | 28.45 |

Tests clicked both curve markers, saved and restored simultaneous vertex
and engine targets, and checked a direct cutoff offset. The bundled
instrument ran as a hosted CLAP and VST3 with an LFO driving its level.
Both restored the base value after processing. An insert fixture checked
knob remapping, MIDI CC, modulation destination and project recall.
External third-party instruments and physical MIDI gear were not tested.

## Earlier preview 0.34.1 validation

Windows x64 Release on 17 December 2026. **5/5 suites passed in 80.42 seconds**.
The standalone app and both VST3 and CLAP instruments built successfully.

| Suite | Seconds |
| --- | ---: |
| DSP audio and MIDI | 5.30 |
| Patch state | 0.38 |
| Plugin formats, hosting and editor | 50.32 |
| Recorder and MIDI | 3.07 |
| Copperwild | 20.34 |

The editor checks cover M1 and M2 source markers, combined positive and
negative modulation, bypassed curves, cancelling routes and track isolation.
A rendered pixel check verifies the outer arc endpoint for a known combined
offset. Saved parameter and routing state stayed unchanged across repaints.
Previews cover oscillator controls, filter and envelope overlays at default
and minimum window sizes, and the signed bars on ASSIGN.

Copperwild preview run `e65fd9d48b404859a8a5c31b3498862e`.

## Earlier preview 0.34.0 validation

Windows x64 Release on 17 December 2026. **5/5 suites passed in 84.09 seconds**.
The standalone app and both VST3 and CLAP instruments built successfully.

| Suite | Seconds |
| --- | ---: |
| DSP audio and MIDI | 4.98 |
| Patch state | 0.11 |
| Plugin formats, hosting and editor | 46.21 |
| Recorder and MIDI | 3.15 |
| Copperwild | 29.37 |

Auto Channel checks cover Off by default, session migration and persistence,
all 16 selector choices, targeting the last selected sound slot in REC,
simultaneous fixed-channel input, overlapping channel assignments, engine CCs,
held key releases, repeating a note across slots, sustain across slot changes,
disabling Auto while playing and sample-accurate All Sound Off.
Both hosted CLAP and VST3 instruments produced audio from Auto input.
The tests use simulated MIDI messages. No physical MIDI device was driven.

Copperwild preview run `cc6aebfa1ddb4173ad9b9f0495525703`.

## Earlier preview 0.33.1 validation

Windows x64 Release on 17 December 2026. **5/5 suites passed in 57.47 seconds**.
The standalone app and both VST3 and CLAP instruments built successfully.

| Suite | Seconds |
| --- | ---: |
| DSP audio and MIDI | 2.43 |
| Patch state | 0.10 |
| Plugin formats, hosting and editor | 28.89 |
| Recorder and MIDI | 2.11 |
| Copperwild | 23.14 |

At 148 BPM, 44.1 kHz and 441 frames per buffer, the JUCE output thread sent
60 clock pulses and 20 CC messages to an in-memory receiver over one second
of audio. Start and Stop each arrived once. Pulses continued after Stop
halfway through the test. The first pulse arrived after 1 ms. The mean
interval was 16.881 ms and the longest gap was 18 ms. The two Windows timers
differed by 12364.6 ms. Companion now schedules events with the same timer
used to dispatch them.

The tests cover reconnect during playback, Stop priority, channel selection
and preferences rendering. The Copperwild preview run was
`2fd5b11502124f34a0ff27a336734674`. Physical USB MIDI delivery, Octatrack
sync and external DAW behaviour remain unverified.

## Earlier preview 0.33.0 validation

Windows x64 Release on 17 December 2026. **5/5 suites passed in 59.55 seconds**
with the standalone, CLAP and VST3 builds at 0.33.0.

| Suite | Seconds |
| --- | ---: |
| DSP audio and MIDI | 1.82 |
| Patch state | 0.08 |
| Plugin formats, hosting and editor | 28.41 |
| Recorder and MIDI | 2.43 |
| Copperwild | 25.81 |

Two simulated inputs delivered notes and CCs while only the selected source
delivered clock and Start. Simulated outputs checked split CC and clock
destinations, external forwarding with sample offsets, no default echo,
a shared port with CC, Stop and a continuing pulse, and disabled clock output.
Legacy single-port migration and multi-input preferences round-tripped.
The MIDI panel enumerated Windows devices without sending hardware messages.

Pixel dial edges and smooth envelope edges were checked at three widths.
Reviewed snapshots cover Synth, ASSIGN, MIDI I/O, the plugin chain and the
floating title bar. The CLAP editor uses a native child window outside
the JUCE snapshot. Tests checked its parent handle, size and reopen behavior.
Copperwild preview run ID is a9cf791dbac24ab1a7b0b9e009bee805.

Physical USB timing, audio hardware, external DAWs and third-party plugin
collections were not tested.

## Earlier preview 0.32.0 validation

Windows x64 Release on 17 December 2026. **5/5 suites passed in 50.55 seconds**
with the standalone, CLAP and VST3 builds at 0.32.0.

| Suite | Seconds |
| --- | ---: |
| DSP audio and MIDI | 1.97 |
| Patch state | 0.11 |
| Plugin formats, hosting and editor | 24.07 |
| Recorder and MIDI | 2.03 |
| Copperwild | 21.97 |

Checks covered four serial CLAP test effects, FX3 bypass, FX4 wet blend,
both modulation curves on each slot and track, second-bank CC input while
off-page, restored macros and wet/bypass state, and loading a simulated
layout 11 project over a full chain. The editor tests clicked the pop-out
icons and switched FX pages in the standalone editor. Fader drag and reset
checks use the wider engine strips. The VST3 and CLAP instruments passed
loading and rendering checks in the Companion host.

Reviewed snapshots include the minimum-width mixer, HOST mix, second FX
page and filter, as well as CHAIN, home, curve, REC, character and journal.
Copperwild preview run ID is 299e253a5e3946408270e4f180a74d70.

No physical Digitakt, long-session stress run, external DAW or third-party
plugin collection was tested. Processing cost depends on the loaded plugins.

## Earlier preview 0.31.0 validation

Windows x64 Release on 17 December 2026. **5/5 suites passed in 39.69 seconds**
with the standalone, CLAP and VST3 builds at 0.31.0.

| Suite | Seconds |
| --- | ---: |
| DSP audio and MIDI | 1.53 |
| Patch state | 0.20 |
| Plugin formats, hosting and editor | 16.50 |
| Recorder and MIDI | 1.62 |
| Copperwild | 18.92 |

Pointer tests exercise the direct source buttons with the bundled VST3 and CLAP
instruments on CHAIN, PARAM and MIX. They verify reuse after hiding the floating
window, switching effects and removing a slot. Native insert checks use the CLAP
test effect. Empty slots have no live editor button.

The UI tests cover all six Companion faders, Shift adjustment, track and return
defaults, eight outgoing CC95 channels and silent DT MIX entry. They check
the twelve vertical bars, stereo peak selection, unavailable channels and a
click in the gap beside STOP / SAVE during recording. Native snapshot checks
cover dial and envelope edges at widths 756, 1008 and 2016, filter response,
ADSR geometry and curve preview visibility. The recorder suite also exercises
42 simulated physical channels and 26 aligned stems.

Audio and MIDI identity, character saves, migration and the plugin lifecycle
passed. The production audio callback and the reward rules are unchanged.
No physical Digitakt, long-session stress run or external DAW was used.

Music screenshots are in Windows/previews. The Copperwild run used
Windows/build/adventure-checks/4b3538e34a664893b243877166a4e1e1.

## Earlier preview 0.30.1 validation

Validated on 1 November 2026, Windows x64 Release. **5/5 suites passed in 31.06 seconds**. Standalone, CLAP and VST3 build at 0.30.1.

Regression checks send mouse-down and mouse-up through the JUCE component event
handlers over each nested equipment information target. Between press and release,
three UI refreshes must preserve the press and must not change the parent button's
visibility. Releasing opens the currently equipped tool, wrap or relic, with no
inventory or profile mutation. The same checks cover minimum/default sizes and
information access while recording. A newly committed selection is read correctly
before the next UI tick. The lowercase i uses its own small dotted pixel glyph;
all other text retains the existing uppercase behavior.

Header checks cover separate clear spaces around the play/stop icon, counter and
pulse on home and musical pages at 756-by-450 and 1008-by-600. Existing activity
checks verify the pulse still lights at its new position. The REC return label is
lowered within the unchanged button and hit area. Native snapshots were reviewed
for both headers, character info controls and all three item readers.

Suite durations: DSP 1.22 seconds; patch state 0.04; plugin integration 13.02;
recorder 1.23; Copperwild 15.30. Existing landscape discovery, profile recovery,
portable characters and plugin lifecycle checks also pass. Audio samples and
outgoing MIDI remain identical to the disabled reference during navigation.
Bounded telemetry measured 10.1 ns/block; informational callback timings were
97.2 us baseline and 94.4 us background RPG. These are not timing guarantees.
No physical-device stress run was performed. All production changes are UI-only.

Native previews: Windows/build/adventure-checks/02a6240887ca4fc2b8d6715a731d2723.

## Earlier preview 0.30 validation

Validated on 1 November 2026, Windows x64 Release. **5/5 suites passed in 50.93 seconds**. Standalone, CLAP and VST3 build at 0.30.0.

Discovery checks cover the approved four location images, existing and portable
chapter saves, delayed reveal while recording or on another page, next/previous
wrapping, per-region browsing, retained session selection and fresh-character
reset. Blocked story hints do not expose completed-route scenery. Native image
pixels match the prepared approved artwork, with no traveller or creature overlay.
Browsing changes no destination, gear, rewards, story state or profile metadata.
The existing region and item gates are retained; profile schema and reward rules
are unchanged. No migration or replay is needed for earlier completed discoveries.

Reviewed actual recorder and location snapshots at the minimum 756-by-450
window: rune beside status on the right, clear of recording controls and meters;
four slim slot shortcuts and two curve bars; World arrows, location captions,
place count, Findings and Travel without overlapping hit areas. Also rendered
all five Ferrite/location views at default 1008-by-600. All four approved images
remain byte-identical runtime sources; native caches use existing matte cleanup
and nearest-neighbour sampling at 196 by 76 pixels. Small CPU images are prepared
before native paint and reused. No image work is added to the audio callback.

Suite durations: DSP 1.42 seconds; patch state 0.21; plugin integration 18.37;
recorder 1.64; Copperwild 27.79. Audio samples and outgoing MIDI match the disabled
reference exactly during navigation. Bounded telemetry measured 12.3 ns/block;
informational callback timings were 120.7 us baseline and 120.5 us background RPG.
These timings are not performance guarantees. Physical-device stress testing
remains setup-specific and was not performed in this pass.

Test screenshots: Windows/build/adventure-checks/efde02599d6e4fc68f8b8d8925904729.

## Earlier preview 0.29 validation

Validated on 1 November 2026, Windows x64 Release. **5/5 suites passed in 35.08 seconds**. Standalone, CLAP and VST3 build at 0.29.0.

The new acquisition view reconstructs existing journal salvage, grades and camp
leads, and records new chapter gifts in the same atomic expedition transaction.
Checks reconcile logged quantities with inventory, mixed-grade duplicate groups,
legacy grant-field deduplication, preserved timestamps and portable history.

Connected-chapter checks cover introductory insight, fifteen-minute First Winding,
all three class approaches, the cabinet, carried-item/skill/patient branch access,
two-insight Open Turn, patient Unlit Return, preserved winding prose plus an
annotation, and region/wrap/time-gated Ceramic Rain with its one-time cache.
Departure kit remains authoritative. Replayed completion cannot duplicate gifts,
chapter time or rewards. Opening a chapter note only acknowledges its notice.

CLASS and ENGINE PRACTICE now distinguish the equipped role from skill readers.
The existing shortcuts, direct item cycling and info targets remain. No new work
enters audio collection, MIDI processing or the recorder callback. Full existing
DSP, hosting/editor, recorder, persistence, migration and audio/MIDI identity
suites remain required. Physical-device stress tests remain setup-specific.

Native screenshots were reviewed for the minimum-size character sheet and
journal footer, acquisition-log pagination, and the Ceramic Rain card. CLASS and
ENGINE PRACTICE are visibly separate; dates, sources and grouped item details
fit the reader. Numerical progression remains open-ended; optional repeat
approaches, path browsing and later strata remain future work.

Bounded telemetry measured 11.9 ns/block. Informational whole-callback timings
were 122.0 us baseline and 121.7 us with background RPG; these are not performance
guarantees. Audio samples and outgoing MIDI still match exactly during navigation.

## Earlier preview 0.28 validation

Validated on 31 October 2026, Windows x64 Release. **5/5 suites passed in 100.94 seconds**. Standalone, CLAP and VST3 build at 0.28.0.

The Host reader exposes the existing fourth engine counter. New fixtures load a
real exported instrument as a hosted source, verify audible recording trains
Host, verify a silent selected source does not, and check persistence/export.
Reading Host must not change the three callings or narrative state.

Equipment checks cover direct cycling without a menu, forward/reverse wrapping,
rapid clicks using worker state, independent read-only information targets, and
recording-time cycle prevention while descriptions remain available. Single-item
slots do not require redundant profile writes. Existing kit-at-departure and
story-route tests remain in place.

Pixel checks verify clear rows around shortcut letters, a 12-pixel visible strip
inside its existing 14-pixel target, and bounded ordinary-button text. Paired
musical-page counters are smaller and spaced farther from their labels. The
full audio/MIDI identity, recorder, migration, concurrency and native plugin
hosting/editor suites remain required. No new audio-thread work is introduced.

Native screenshots were visually reviewed for the minimum-size Character/REC
screen, embedded I targets, full-width read-only item description, Host lore card,
and actual curve editor with its smaller page counter. All four practice buttons
fit on the Character footer. The rune remains exclusive to REC.

Synthetic timings were 44.8 ns/block for bounded telemetry and 686.8 us versus
695.2 us for baseline/background-RPG whole callbacks. They are informational and
not a performance guarantee; audio samples and outgoing MIDI match exactly.
Manual sustained recording and device/DAW stress testing remain setup-specific.

## Earlier preview 0.27 validation

Validated on 31 October 2026, Windows x64 Release. **5/5 suites passed in 48.92 seconds**. Standalone, CLAP and VST3 build at 0.27.0.

This preview limits both the visible rune and its handler to REC. Engine, curve,
SEND and home snapshots verify the hidden entrance; returning to REC keeps the
RPG closed. The 10-pixel shortcut strips and 14-pixel hit areas are unchanged.

Prepared-expedition checks cover the explicit three-choice calling selector,
exact departure item identities, two-minute accumulated route budgets, missing
item hints and one-time camp grants. Ownership without equipping fails the gate;
changing class or kit after departure cannot change that expedition's outcome.
All three nonexclusive route resolutions persist in portable character exports.
Duplicate completion cannot repeat route progress, item grants or XP. Invalid
item-slot combinations are rejected. Earlier profile schemas and take formats
remain compatible. Narrative handling stays on the reward worker; audio-owned
telemetry and XP rates are unchanged.

The existing sample-for-sample audio and exact outgoing MIDI comparisons run
while navigating slots, curve editors, REC and SEND during recording. CLAP/VST3
hosting and editor lifecycle checks remain part of the full suite. Tests use
isolated workspace profiles, not live user characters.

Native screenshots of the explicit calling selector, blocked and resolved route
cards, hidden entrance on home/SEND, and the minimum-size Character/REC screen
were visually reviewed. Shortcuts retain their slim proportions. No artwork or
application icon changes were needed. The informational callback comparison was
308.2 us baseline and 302.2 us with background RPG; this is not a performance
guarantee. Physical-device and sustained DAW stress testing remains setup-specific.

## Earlier preview 0.26 validation

Validated on 30 October 2026, Windows x64 Release. **5/5 suites passed in
24.99 seconds**: DSP/audio/MIDI, patch state, CLAP/VST3 hosting and editor,
recorder, and Copperwild. Standalone and both plugin formats build at 0.26.0.

REC renders four slot strips and two curve strips at 10 logical pixels high
inside 14-pixel hit areas, compared with the RPG tabs' 18 pixels. Pixel checks
verify the visible strip height. Native screenshots were reviewed at the minimum
756-by-450 size and at larger sizes, including closed REC, World, Character,
item inventory, disciplines, engine practices, introduction and discovery cards.
The item body starts below its grade row without overlapping it.

Navigation opens all four assigned sound slots and both real curve editors.
The shared Ferrite landmark toggles the game from home, engines, curves and
SEND; toggling back restores the originating page. REC returns from musical
pages and retains whether the RPG was open. Audio samples and outgoing MIDI
bytes/timing match the disabled-RPG reference exactly while navigating these
pages during capture, including a modulated CLAP insert.

The first-entry acknowledgement and A Path Under Roots are durable character
state. Checks cover schema 1/2/3 migration to schema 4, identity/progression
preservation, schema-3 backup, portable character story state, recording-time
choice rejection, one-time resolution and journal attachment without XP or
salvage changes. Inventory browsing previews without equipping; explicit EQUIP
commits through the worker. Existing storage, concurrency, plugin lifecycle,
progression and art-layer checks pass with isolated workspace profiles.

The Ferrite landmark crop is reused by the header rune and exported as the
Windows application icon. The compiled executable's icon and file version were
inspected. An initial SVG icon export lost its viewport crop; the build now uses
the PNG exported through the game's own renderer. Native VST3 editor checks also
caught image preparation during painting; caches are now CPU-owned and the rune
is prepared before paint callbacks. CLAP/VST3 editor open and reopen pass.

No new work or locks enter the audio callback. Synthetic telemetry measured
11.5 ns/block; whole callback timings were 125.5 us baseline and 120.0 us with
background RPG (informational, not a performance guarantee). Sustained
small-buffer recording and manual DAW/device stress tests remain for the actual
setup. Later Coilkeeper chapters remain authored proposals.

## Earlier preview 0.25 validation

Validated on 30 October 2026, Windows x64 Release. **5/5 suites passed in 59.83
seconds**: DSP/audio/MIDI, patch state, exported CLAP/VST3 hosting and editor,
recorder, and Copperwild. Standalone and both plugin formats build at 0.25.0.

World now draws only the cached scenery. Pixel comparisons across all three
regions and callings verify the full landscape area exactly matches its
background layer, without traveller, creatures or modulation companions.
The information column shows explored-path progress instead of enemy HP.
The approved character remains a still character-sheet portrait. View refresh
no longer reads live curve values or advances an animation frame; the unused
motion control is removed. Legacy stored motion preferences remain compatible.

New completed journal entries store up to three unique species sightings on the
reward worker and display them on a final SIGHTED line. Persistence checks
verify the expected crawler/wisp sequence. Existing journal entries without
this optional metadata remain readable; no profile schema change is required.
World and journal screenshots were visually reviewed, including the smallest
supported editor size and journal-button clearance.

Audio samples and outgoing MIDI bytes/timing still match the disabled-RPG
reference exactly, including an open game view and a modulated CLAP insert.
Existing progression, salvage, character save/export/import, migration, concurrent
writer and plugin lifecycle checks pass. Tests use isolated workspace profiles.
The artwork is unchanged; World reuses its static cache without an intermediate
sprite-compositing image. No new work or locks enter the audio callback.

Synthetic timings are informational. Sustained small-buffer recording and manual
DAW/device stress tests remain for the actual setup.

## Earlier preview 0.24 validation

Validated on 30 October 2026, Windows x64 Release. Final complete run: **5/5
suites passed in 48.66 seconds**, including DSP/audio/MIDI, patch state, exported
CLAP/VST3 hosting and editor, recorder, and Copperwild. Standalone and both plugin
formats build at 0.24.0.

The runtime embeds the unchanged approved copper-pack PNG source (SHA-256
`1E80C2C975A9C45DDAADAADD08D4FE7B069315C9958DB8A1048DA75E49114D4D`).
The UI prepares a 24-by-34 RGBA traveller cache from its large left-hand figure.
Checks verify transparent outer matte, an opaque black hood interior, the
right-facing yellow eye glint, and visible copper backpack pixels. Native and
enlarged sprite previews plus World/Character views were visually reviewed,
including the smallest supported editor size. This replaces preview 0.23's
inaccurate manual reduction.

Ferrite Ruins and Oscillator Fields use richer static background layers with
broken board footing, moss and low fragments. Tests verify visible foreground
coverage and subdued distance, stationary waveform architecture, and reduced
motion. All world layers are composited on one 196-by-76 pixel canvas before
nearest-neighbour scaling. The Folded Cathedral retains its procedural scenery.
Source provenance and landscape edit prompts are in `COPPERWILD_ARTWORK.md` in
the package, and `Assets/Copperwild/ARTWORK.md` in the project.

Embedded PNGs decode lazily on the UI side. Full-size preparation images are
released; small sprite/region caches are reused. No image decoding, art drawing,
new locks or new telemetry work enters the audio callback. Audio samples and
outgoing MIDI bytes/timing match the disabled-RPG reference exactly, including
a modulated CLAP insert and an open game view. Reward rules and save formats
are unchanged; existing storage, migration, concurrency and plugin lifecycle
checks pass. Tests use isolated workspace profiles rather than live AppData.

An initial run caught an attribution fixture beginning a new take while the
previous fixture's background award transaction was still saving. That fixture
now waits for the previous award to settle before checking the next independent
attribution case. Runtime recording/storage behavior is unchanged.

Synthetic callback timings remain informational. Sustained small-buffer
recording and manual DAW/device stress tests remain for the actual setup.

## Earlier preview 0.23 validation

Validated on 30 October 2026, Windows x64 Release. Final complete run: **5/5
suites passed in 48.47 seconds**, including exported CLAP/VST3 hosting and editor,
DSP/audio/MIDI, patch state, recorder and Copperwild. App and both plugin formats
build at 0.23.0.

The approved copper-pack design is now fixed native source-pixel data, 16 by 18
including staff and backpack. Portrait checks verify the single yellow eye cell
at source column 10 / row 4 (the approved right shift), including all callings.
At 3x scale it occupies exactly nine yellow display pixels; the rest of the
character uses dark cloth, moss and copper. Native and enlarged sprite previews
are included alongside World/Character views at three editor sizes.

First-level scenery checks verify more than three quarters of the 196-by-76
static image is black, with faint distance-colour silhouettes. Static waveform
architecture remains pixel-identical across animation frames and reduced motion
still freezes the traveller, creatures and companions. Representative World,
Character and Oscillator Fields screenshots were visually reviewed for native
pixel readability and recorder-control clearance. The first level follows the
approved partial gateway/winding study; other regions use the same sparse style.

AdventureView lazily builds one small RGB background per region on its UI side,
then reuses it with nearest-neighbour scaling. Sprite drawing uses fixed source
pixels merged into runs. Large generated concept pictures are not runtime
textures. Artwork caching and drawing introduce no audio-thread work or locks;
recording telemetry, progression rules and profile/save formats are unchanged.

Captured audio samples and outgoing MIDI bytes/timing match the disabled-RPG
reference exactly, including a modulated CLAP insert and an open RPG view.
Existing save/export/import, migration, pending receipts, concurrent writers,
active-character guards, plugin lifecycle and progression checks all pass. The
suite uses isolated workspace profiles rather than live AppData. Synthetic
callback timings remain informational, not device-latency guarantees. Sustained
small-buffer recording and manual DAW/device stress tests remain for the actual
setup.

## Earlier preview 0.22 validation

Validated on 30 October 2026, Windows x64 Release. **5/5 suites passed in 28.30
seconds**: DSP/audio/MIDI, patch state, exported CLAP/VST3 hosting and editor,
recorder, Copperwild. Standalone, VST3 and CLAP build at version 0.22.0.

The new art check renders Oscillator Fields at two animation frames and compares
all landscape pixels. The waveform causeway, triangle ridge, square-wave
terraces, vegetation and ground remain identical; they do not follow live curves
or LFO values. Existing reduced-motion checks still freeze traveller, creatures
and companions. All calling portraits retain yellow skin and moss accents.

World/Character previews are generated at three editor sizes and for every
calling/region combination. Representative views were visually reviewed across
all three regions and the character page. The circuit-board plane recedes between
freestanding temples/coils; the earlier enclosing side-column composition and
rectangular sky fill are removed. The hood remains, following the user's
correction, with an asymmetric cloth fold instead of the straight headband.

All seven supplied references were visually inspected in the browser. Their links
and notes, plus ancient-waveform lore, are recorded in COPPERWILD_LORE.md. Runtime
art remains original code-drawn geometry; reference images are not included in
the application. The ledger still matches all thirty runtime item IDs/names/powers.

The opening-progression, character save/export/import, migration, concurrent
writer and recording-lifecycle checks continue to pass. Audio samples and outgoing
MIDI bytes/timing match the disabled-RPG reference exactly, including a modulated
CLAP insert and an open RPG view. Reward rules and the preallocated audio activity
collector are unchanged. All new painting stays on the UI side at the existing
visible-only refresh cadence. Automated checks use isolated workspace profiles;
physical-device sustained low-buffer and DAW stress checks remain separate.

## Earlier preview 0.21 validation

Validated on 30 October 2026, Windows x64 Release. Final full run: **5/5 suites
passed in 24.42 seconds** (DSP/audio/MIDI, patch state, exported CLAP/VST3 hosting
and editor, recorder, Copperwild). App and both plugin formats build at 0.21.0.

Opening-progression checks cover find boundaries at 2/5/10/20 cumulative minutes,
thirty-minute later intervals, fractional carry, whole-versus-2,000-split-take
salvage equivalence, no repeated-completion bonus and original rules for pending
pre-0.21 takes. A service fixture saves two separate one-minute takes for the
first find, then a three-minute take for the second, reaches level 2 at 10 XP,
and reloads the profile to verify both finds and carry survive restart. Longer
fixtures verify the later cadence and increasing attunement grades. Existing
migration, save/export/import, concurrent writers and active-take guards pass.

An initial full run caught character-action status disappearing during an idle
refresh. The guard itself preserved the active identity. Command feedback now
survives idle refreshes, with a new assertion checking that the blocked-switch
reason remains visible. The complete suite passed after the fix.

Generated World/Character previews at three sizes and all calling/region variants
were reviewed. The character is shorter, with yellow tunic/hood details and moss
patches; the world scale is smaller still. Wider landscapes show open sky,
distant structures and ivy. Twig Blade and Moss Cape keep their original stable
item IDs. The lore ledger was checked against all 30 runtime IDs/names/powers.
Reduced motion still freezes the traveller, creatures and companions.

Exact captured audio samples and outgoing MIDI bytes/timing match the disabled
RPG reference, including an active modulated CLAP insert and an open RPG view.
The preallocated audio activity collector is unchanged. New progression, drawing
and command-feedback work stays outside the audio callback. Hardware/DAW stress
checks and sustained small-buffer recording remain for the actual device setup;
automated profiles and outputs remain isolated inside the workspace.

## Earlier preview 0.20 validation

Validated on 30 October 2026, Windows x64 Release. All **5/5 suites passed in
23.98 seconds**: DSP/audio/MIDI, patch state, exported CLAP/VST3 hosting/editor,
recorder, and Copperwild. The app and both plugin formats build at version 0.20.0.

New RPG coverage includes named saves and library selection, new characters,
local restore, portable export/import, recovery snapshots, validation of future
portable formats, protected export targets and cross-instance character switching
during an active real recorder take. Portable files retain earned XP/identity and
omit recording-folder/library paths. Saving/exporting during a recording leaves
its award assigned to the original character. Schema-1 migration preserves XP,
identity, duplicate finds, journal IDs and original backup. Additional direct
schema-2 migration coverage checks old region access and encounter phase. The
focused suite passed again after adding that fixture (14.64 seconds).

Rule checks cover slow rewards (4 / 15 / 12.5 / 40 XP for sparse two-minute,
modulated five-minute, CC-heavy five-minute and quiet twenty-minute fixtures),
two/eight-hour region unlocks, 30-minute salvage carry, later attunement grades,
continued skill ranks and the 10,000th encounter depth. Whole/split-take combat
checks still pass. Rendered World, Character and Settings screens were reviewed;
all callings use yellow skin without green clothing, and reduced motion freezes
sprites. Three playable regions remain; later lore strata are explicitly drafts.

Audio samples and outgoing MIDI bytes/timing match the disabled-game reference
exactly, including a modulated CLAP insert and an open RPG view. Informational
final full-run measurements: telemetry 11.4 ns/block; recorder callbacks 192.0 us
without tracking versus 190.4 us with tracking. Run-to-run variance precludes any
speedup claim. All new save/library/JSON work runs outside the audio callback.
Physical device, sustained low-buffer recording and manual DAW stress checks
remain to be validated on the user's setup. Profiles and outputs are isolated
inside the workspace; the live AppData profile is not used by tests.

## Earlier preview 0.19 validation

Validated on 30 October 2026, Windows x64 Release. Final full run: **5/5 suites
passed in 33.20 seconds**, including actual exported CLAP/VST3 loading, audio,
state and editor open/close/reopen checks (plugin suite: 19.48 seconds).

The expanded Copperwild suite covers:

- Schema-1 migration retaining identity, XP, equipment, journal UUIDs, duplicate
  counts, boss history and the original backup; version-1 pending recordings.
- Class and unlocked-region persistence, rejection of locked travel, take-start
  class/region/gear snapshots and discoveries from actual recorded part changes.
- Whole/split encounter equivalence with changing activity and growth caps,
  stronger equipment/XP, encounter boundaries, region unlocks and balance fixtures.
- Yellow skin in every class, no green in character clothing/equipment, all nine
  creatures and every class/region combination, and fully frozen reduced motion.
- Shared plugin workers/profiles, no game service on editor-free ordinary playback,
  no offline awards, and editor-free destruction/state restore awarding each
  explicit recording once. All prior recorder/DSP/state/UI checks still pass.

Synthetic balance fixtures: two-minute sparse drone = 20 XP / one encounter;
five-minute modulated performance = 75 XP / two encounters; five-minute CC-heavy
take = 62.5 XP / two encounters; twenty-minute quiet jam = 200 XP / five encounters.
These are deterministic rule checks, not subjective judgments of musical quality.

Audio samples and outgoing MIDI remain identical to a disabled reference, with a
modulated CLAP insert and the game open for part of the take. Final informational
timing: 20.6 ns per telemetry accumulation; mean recorder callbacks 121.0 us
without tracking versus 116.6 us with tracking. Other runs varied slightly in both
directions; no speedup is implied and these are not hardware latency guarantees.

An initial full run timed out in UI verification; an isolated rerun passed in
20.02 seconds. Bulk filter/envelope screenshot comparisons now map each bitmap
once rather than repeatedly requesting individual native-image readbacks. Their
pixel assertions are unchanged. The subsequent complete run passed as above.

Physical-device sustained recording, very small buffers and manual DAW recording
sessions remain to be validated on the actual setup. Tests use isolated workspace
profiles via DTX_COPPERWILD_PROFILE and do not modify the user's live profile.
Class/region previews, the sprite atlas and balance report accompany the package.

## Earlier preview 0.18 validation

Validated on 30 October 2026, Windows x64 Release. **5/5 suites passed** in the
final run (25.65 seconds), including all existing DSP, patch, plugin/editor and
recorder regressions plus `CopperwildRulesPersistenceRecordingAndUI`.

The new suite covers rate/buffer-independent XP budgets, quiet takes, fractional
and split-take rewards, deterministic cumulative loot, level thresholds, atomic
profile/UUID commits, receipt retry after restart, duplicate completions, concurrent
writers, settings/equipment persistence, corrupt-profile backup recovery and
future-schema preservation. Recording checks cover both curve lanes, slowly
changing and duplicate/unmapped CC, empty inserts, inactive engines, zero-depth,
disabled/clipped routes, held native/insert modulation, bypassed effects, mid-take
engine changes, offline exclusion, fully disabled progression, editor-free release
and automatic error finalization.

Rendered audio is compared byte-for-byte against the same processor without an
RPG service, including a modulated CLAP insert. Outgoing MIDI bytes, event counts
and sample positions also match. The game is closed for half that take and open
for the remainder. New collector code uses fixed-size state without allocations
or new locks; reward/profile work runs separately at low priority.

Final informational benchmark: 11.5 ns per telemetry accumulation call; mean
recorder callbacks 116.0 us without RPG tracking and 116.0 us with it. An earlier
run measured 128.8/131.8 us. These short synthetic timings vary with system load
and are not a hardware latency guarantee. Sustained physical-device recording
and low-buffer-size stress testing remain to be done on the actual setup.

Closed REC and World/Character/Journal/Settings previews were generated at
756 x 450, 1008 x 600 and 2016 x 1200. Visual review checked that recording
controls remain available and fixed an equipment-row/text overlap. Copperwild
is enabled only in the standalone; exported VST3/CLAP retain their existing
behavior without starting a profile service. See `COPPERWILD.md` for details.

## Earlier preview 0.17 validation

Validated on 29 October 2026 using Windows x64 Release, Visual Studio Build Tools
2026/MSVC19.50, Windows SDK10.0.26100 and CMake4.2.2. JUCE8.0.16-security and the
CLAP adapter/SDK remain pinned to the revisions in THIRD_PARTY.md.

## Preview 0.17 automated checks

Release result: **4/4 suites passed**. The final package is copied from the
tested executable, CLAP file and complete VST3 bundle.

`ctest --test-dir build -C Release --output-on-failure` runs:

1. DSPAudioAndMidi: native C engines at44.1/48/96kHz, finite stereo audio, notes,
   envelopes, voices/stealing, velocity, MIDI channels, panic and validation.
2. PatchStateRoundTripAndValidation: factory/legacy patch schemas and typed
   parameter/range/CC validation.
3. PluginFormatsHostingStateAndPixelUI: actual exported VST3/CLAP load/render/
   state, four simultaneous independent tracks, per-track FX, native editor
   lifecycle/parenting/size, MIDI hardware maps, and the following regressions.

Preview0.17 tests cover:

- Timestamped requests across a just-crossed beat boundary; 3/6-beat grids,
  relative5-beat waits, newest-wins coalescing, cancel, stopped/no-clock
  selection and backward seek rescheduling. Actual incoming PC channel,
  offset, last-slot selection and disabled/out-of-range filtering; same bank
  exposed through the DAW program API.
- All four engine states and both complete curve settings change together.
  A held note remains audible through a native engine change; the first
  output sample matches the prior buffer's last sample via the transition
  correction. Outgoing edits and queued vertex CC edits are retained.
- Full bank/current-part round trip, inactive slot recall after reopen,
  malformed inactive-slot rejection before mutation and old-layout migration.
  Named native preset JSON file round trip, cross-track loading, receive-channel
  preservation and invalid preset rejection.
- All sixteen home buttons, Home/current/queued snapshots and the timing/PC
  panel. Twelve recorder meter cells show eight sparse mapped hardware inputs
  and four actual Companion signals. Device release clears meter state.
  A part change during a take preserves active capture and sample count.
- A downbeat PC/note/CC packet applies first-step locks and MIDI-triggered LFOs
  to the new part without leaking them into the outgoing part. Duplicate
  queued requests do not postpone the deadline. A contended curve edit defers
  the complete part without blocking the audio callback or partially applying it.

Preview0.16 tests cover:

- Actual note/CC processing drives the correct independent audio meter and
  briefly flashes the visible fixed-address cutoff value. Track output mute
  decays to zero; master mute preserves pre-master track activity; audio device
  release clears peak hold. Editor rendering leaves synthesized samples equal
  to a processor with no open editor and does not change saved project values.
- Deterministic meter attack, release, peak hold, reset, nonfinite input handling
  and bounded perceptual heights. Deterministic value pulse lifetime, manual
  suppression, page re-seeding and modulation cadence; clock beat/start pulses,
  same-beat suppression and stopped/unavailable clock behaviour.
- Native modulation flashes use the clamped effective value without moving the
  base parameter. Stable selected vertex Y reacts to its LFO output while the
  saved point is unchanged.
- Rendered outer-edge segments, signed curve markers, zero/bypass and transport
  beat dot in both standalone and DAW editors. Bezel clicks cannot change
  navigation, reset knobs or add curve vertices. Core knob gestures retain their
  mapping at minimum, enlarged and letterboxed sizes; manual drags do not flash.
- Existing snapshots, gesture coordinates and exported native editor size
  checks use the new frame. Native rendered snapshots include Home, filter,
  curve and vertex activity pages for both app modes.

Preview0.6 tests cover:

- Unique fixed CC banks across native parameters, inserts, macros, mix and
  modulation pages. A parameter-lock groove renders identically while all
  tracks/pages are visited versus a fixed-page reference; filter/source/amp
  controls continue targeting the correct parameters off-page.
- Independent curve input channels; CCs continue addressing each curve when its
  editor is not selected. Exact negative/neutral/positive modulation endpoints,
  including MIDI64 and dragged centre, affect real DSP audio as expected.
- All eight routes can target the same track, summing before clamping; assignment
  page2 preserves arbitrary target track, insert parameter and negative amount.
  Invalid route targets/curves are rejected before partial patch application.
- Earlier four-route curves migrate positive amounts and original per-track
  destinations, with new routes unassigned at neutral zero. Earlier FX selection
  still migrates to track7.
- Both MSEGs reach either insert on all four tracks. Deterministic CLAP gain
  fixtures prove audio change, other-track isolation, base restoration and
  saved plugin state while modulated.
- Master clock emits exactly24 PPQN, Start/Stop/Continue and sample-positioned
  pulses with correct sample-time beat advancement. Incoming master-feedback
  commands are ignored; raw notes/CCs/clock are not echoed to the output.
- Source/BPM restore without automatic Start; changing a running master to an
  external-clock project emits Stop. Full-beat tempo averaging and held display
  reject alternating pulse-arrival jitter. No physical MIDI timing is assumed.
- Optional stereo input monitoring defaults off, preserves channels and gain,
  mixes to the shared output, and saves routing state. Negative return alignment
  and positive synth alignment each produce the requested sample delay.
- Hardware input CCs retain their sample positions at output. Exact delay
  correction (display41 -> wire42), MIDI-byte endpoints, per-control calibration,
  and state changes without unsolicited output. Hardware conversion is tested
  against the user-reported mapping, not an attached Digitakt.
- Existing engine choice counts/units, four-track audio sum, note routing,
  channel changes, DAW parameter IDs, missing-plugin state, wet/dry/serial FX,
  exported plugin editor sizing/ownership and no-CC-on-restore regressions.

Preview 0.7 additionally verifies:

- Eight-vertex capacity, stable IDs across insertion/removal, direct CCs independent
  of selected point/page/curve, uniqueness of all 24 vertex addresses and both LFO
  banks, and typed ID/LFO validation. Dense legacy curves retain a full original
  point backup while reducing to eight; the backup survives re-save.
- Both LFOs target X/Y/bend, can share a destination, and can be disabled separately.
  Opposing X offsets preserve order/anchors; sync follows transport and smoothing
  limits a square-wave edge. Base points and synth parameters are not overwritten.
- A vertex LFO changes the actual curve output and synth audio; disabling it
  restores the base result. Independent LFO state and six-page selection restore.
- Mono/glide page CCs, real time display, per-track settings and defaults for old
  patches. New parameters append at ordinal 196+, preserving previous IDs/order.
- 32 retrigger ages and voice steals for every engine at 44.1/48/96 kHz: first-sample
  boundary jumps fall below 1e-6 (printed as zero). See DSP_RETRIGGER_NOTES.md for
  measured pre-fix values and the scope of that metric.
- A 100 ms legato glide passes intermediate frequencies (~236.9 Hz early) and
  reaches 440 Hz; oscillator/envelope continuity, held-note return, separate-note
  pitch, zero glide, sustain pedal and panic under rapid stealing are checked at
  all three rates. The clean high-cutoff test also exercises the SVF stability fix.

## Visual review

Integration tests render the pixel editor to `previews/`: track grid, synth
pages, all seven modulation pages, stable vertex labels/effective geometry, the Synth
VOICE page, the second curve assignment page, inserts, host
chains, and hardware FX pages.
These images are reviewed for real value text, fixed CC/channel labels, curve
Speed/Curve/X/Y controls, Setup controls and two assignment tabs. Native utility
panels also generate tempo/master and routing/latency snapshots without opening
an audio device or sending MIDI.

Live desktop clicking is omitted per the user's preference to finish with
automated checks. Prior0.3/0.4 interactive evidence is historical: Surge XT CLAP
and Valhalla Supermassive VST3 editors fitted/scrolled correctly at200% scaling;
track selection, engine changes and curve dragging worked then. Current automated
editor tests still cover close/reopen, ownership, native child parenting and DPI
size conversion. Mixed-DPI monitor movement remains unchecked.

## Preview 0.8 recorder, rates and mixer checks

`RecorderRatesMixerAndMidi` verifies exact 3/5/6-beat periods, independent
curve/LFO speed multipliers, free-Hz multiplication, saved rates and migration
from the old eight sync choices without changing their duration. Fixed new CCs
control both curves while other tracks are selected. The unused SETUP vertex
selector and CC28 do nothing.

The suite verifies live MIDI output addressing, bipolar centre64, unchanged-value
coalescing and disabling output; mixer track levels, hardware CC95/channels,
off-page controls and state restoration without transmitting hardware values.
The master parameter is appended at ordinal204; previous automation IDs and
ordinals were retained (205 parameters at preview0.8;209 from preview0.13).

The original0.8 recorder checked13 stems. The current0.9 suite uses a42-input
simulated interface and reads26 stereo WAVs:21 freely assigned device pairs,
four Companion stems and optional post-master mix. It verifies51,200-sample
lengths, all42 channel values including external L/R, audible pre-master stems,
post-master silence after the gain ramp and two tempo-aware CC lanes. MIDI
endpoints still match audio through a120-to90BPM change. Missing hardware,
explicit FIFO overflow, recording before audio preparation and back-to-back
short takes remain covered.

Additional0.9 checks use sparse physical inputs0/4/7/11, non-adjacent stereo and
mono lanes. Disabling an earlier channel retains the selected physical audio.
Routes persist by device/channel identity, follow unique channel names when
reordered, and refuse another device at the same numeric indices. Invalid routes
are rejected before state application;0.8 enabled-input ordinal assignments
migrate using the active inventory. A64-lane plan round trips. Manifest and GUI
snapshots include complete input/output inventories, generic lane assignments,
mono/stereo selectors, external input choices and recording readiness. No actual
audio device is opened by these automated tests.

A first integration run overflowed the test process stack because the recorder's
8192-event queue was stored inline in each processor. It now uses preallocated
heap storage, and the complete integration suite passes. The recording audio
FIFO is also allocated before capture; file I/O stays on the disk worker.

## Preview0.10 sections, multipliers and filter rows

The plugin integration suite sends real JUCE mouse events to all four modulation
section buttons. Repeated clicks toggle CURVE1/2, ASSIGN1/2 and LFO1/2; changing
sections retains the last subpage independently for each curve. MIDI remains one
page. Navigation leaves the saved modulation values identical.

Tests cover all30 GUI MULT choices (15 FREE +15 BPM), unchanged base rate,
actual three-beat curve playback, independent LFO factors/modes, legacy bypass
reactivation via Amount, correct primary/clock CC labels and absence of Active
or Sync knobs. Existing multiplier, sync and amount CCs still address both curves
off-page. Old RATE/MIDI page selections migrate to CURVE2/MIDI, and current
section-page selections round trip with layout version8.

All three native engines render the reordered filter controls against direct
DSP-parameter references: ADSR top and cutoff/resonance/type/env bottom produce
matching audio. CC52–55 and48–51 retain their functions, and host parameter
objects/IDs are unchanged. Existing page-independent groove, hosting, recorder
and DSP regressions remain in the four-suite run. Snapshots cover every new
modulation page and the filter page for all three engines.

## Preview 0.12 envelope, preview and filter regressions

ADSR labels use native A/D/R time conversions; the schematic plot uses
independent control width ranges, peak/sustain/zero levels and an illustrative
sustain hold. Sustain changes only the vertical plateau level;
tests sweep sustain across its range and assert every horizontal stage boundary
is unchanged. Release width is independent of other stages and of its
level-dependent actual duration. Envelope DSP is unchanged.
All minimum/maximum stage combinations stay finite, ordered and in bounds.
Actual mouse gestures exercise each graph column on filter and amp pages for
all three engines, including Shift fine adjustment, double-click reset and
unchanged CC addresses. Snapshots verify the graph responds to stage edits.

LFO previews use edited base geometry before the first audio callback and
immediately after vertex movement/insertion, retaining stable target identities.
Restart clears old offsets. Actual clicks hide the continuous muted-yellow overlay
on both curve editors while preserving saved modulation and effective output.
Pixel checks verify the overlay adds no white pixels. On/off snapshots
and filter/amp graphics for every native engine are saved in previews/.

Core sine-response tests at44.1/48/96 kHz verify LP/BP/HP pass/reject bands.
Both central type CC values select pure BP; end-to-end synth notes below/above
the centre are attenuated, and both centre values render identically. Every
native engine is exercised at minimum/maximum cutoff and resonance for all
three types. The 48 kHz, 8 kHz-cutoff BP regression changes 20 kHz from +7.89 dB
to -16.22 dB. See FILTER_RESPONSE_NOTES.md for measurements and primary sources.
The corrected filter changes existing patch tone, especially at high cutoff.

The display's analytic response is checked against independently transformed
impulses from the actual shared core for all types and sample rates. Real mouse
events exercise cutoff/resonance on the shared graphic, double-click resets,
unchanged CC48/49 and fixed type CC50 centre values. Snapshots distinguish LP,
BP and HP on all three native engines. The response display represents the base
linear filter, before envelope/modulation offsets and nonlinear output drive.

The added filter UI checks initially exceeded the integration executable's
default stack while its large main test frame was live. The new checks now use
a separate function and a heap-owned processor; the integration run passes
without increasing the stack limit or changing application allocation.

## Preview 0.13 paired sections, slope and knob actions

Actual JUCE mouse events exercise repeated OSC/FILT clicks in standalone and DAW
layouts, per-track subpage memory, lower-row slope drag and double-click default.
The same menu model and bound action handlers are checked for reset, both curve
sources, add/edit/remove, preserving an existing amount, and refusing a full
matrix without mutation. Captured reset actions target their original track,
page and stable vertex even after selection changes. Mixer/modulation resets
use their actual app defaults; hardware defaults are not fabricated.

All four slope strengths are measured at44.1/48/96 kHz. Additional sections
increase stopband attenuation while retaining BP centre gain. Actual synth
audio changes with slope, all three engines remain finite at high resonance
and cutoff extremes, and slope transitions preserve their first output sample
using the existing switch-and-ramp correction. These checks are numerical,
not a claim of inaudibility for all possible modulation or patches.

Independent impulse transforms verify the graph for every slope and LP/BP/HP.
End-to-end audio compares slope/glide modulation with equivalent direct-control
references and verifies base parameter values do not drift. The UI neutral
passband/reference line is lower, and snapshots cover OSC2 and every FILT2 slope.
Fixed CC68 works off-page without touching another track. New layout9 states
round trip; invalid stage counts reject before mutation; older layouts default
to one section. Existing master ordinal204 and all earlier IDs are unchanged;
four slope parameters append at205–208 (209 parameters total).

## Preview 0.14 display regressions

The LFO result adds continuous softer-yellow pixels at higher brightness than
the grid, without adding white. The visual toggle still preserves saved curve
settings and effective geometry. Paired footer labels report active pages and
remembered inactive subpages for both curve editors and native tracks. Actual
section-click tests verify label/page memory without modifying modulation;
pixel comparison verifies the rendered active counter changes.

Both filter/amp diagrams sweep decay across its range and assert attack and
release points are identical. Attack edits preserve decay width and release;
release edits preserve attack/decay. All stage extremes stay ordered/in bounds.
Real rendered short/long decay snapshots have pixel-identical attack/release
regions while the decay region changes. Existing drag/fine/reset/CC checks
continue on all three engines. No envelope DSP or parameter mapping changed.

## Preview 0.15 four sources, triggers, reverse and transport

The integration suite exercises all four source phases and their summed effect
on a stable vertex. Transport restarts reset only Transport-trigger sources;
Free and armed MIDI sources keep their phase. MIDI sources wait for a note,
reset from the within-block event offset and ignore note-off/zero velocity or
unmatched channels. Free/BPM mode uses current tempo even while stopped, while
Transport/BPM keeps exact beat alignment. Note/transport application remains
buffer-based, not a sample-accurate modulation engine.

New CC banks are unique against old banks and all vertex addresses, act off-page
on both curves, and retain old amount/multiplier/smoothing functions. Four-source
states, trigger enums, reverse and LFO4 page selections round trip; invalid modes
reject before mutation. Two-source fixtures migrate with silent unassigned extra
sources, Transport triggering and forward direction. Integration processors now
use heap ownership throughout, avoiding default-stack exhaustion from the larger
state without increasing stack limits or changing application ownership.

Reverse tests measure continuous direction changes, restart at the right edge,
left-end one-shot hold, leaving that hold after a direction change, and synced
loop wrapping. Forward loop/one-shot locks after multiple cycles retain their
pre-direction elapsed-time behavior until Reverse is actually used. Actual
section clicks cycle all four LFO pages; controls show
Amount at H under Destination, Trigger at G, and Direction at CURVE2 F. Resets
target all four amounts. Rendered snapshots cover every LFO and direction page.

Actual home/performance corner clicks start/stop standalone in both clock modes.
Digitakt-clock mode sends requested transport without clock; incoming events are
still not echoed. DAW corner clicks leave transport host-owned. Existing master
PPQN/timing, clock display, audio/state/hosting and recorder checks remain in the
same four-suite run. Hardware Transport Receive is a user/device setting; no
physical MIDI loopback or live desktop click-through was used.

## Hardware and compatibility boundaries

No physical Digitakt loopback, display readback, ASIO device, audio listening or
clock-output jitter measurement was performed. The optional stereo return and
relative adjustment support a routing experiment; they do not automatically
remove round-trip latency or guarantee beat alignment. The capture stream must
exclude playback when monitoring to avoid a feedback loop. Capture supports individually assigned Overbridge ASIO inputs; physical
Digitakt multichannel capture was not exercised and no Overbridge protocol
implementation is included. Delay calibration is
configurable because the reported one-step conversion is not verified on every
parameter or firmware. Hardware values are last edited values, not queried state.

Modulation updates once per audio buffer. Plugin hosting remains in process,
uses initial mono/stereo main buses/parameter lists and bounded192,000-sample
alignment. Broad third-party plugin/DAW compatibility, dynamic layout/latency
changes, sustained performance and native listening quality remain future checks.
Metallic/FM engines are independent approximations. Click corrections were
validated numerically; perceptual listening and device-specific artifacts remain
unmeasured. Existing filter patches can sound different after the preview0.12
response correction, despite retaining their stored parameter values and CCs.

The complete matched 0.17 package is in dist/0.17.0. Close an older running
Companion before launching it. Verification used automated checks and rendered
component snapshots, without a live desktop click-through.
