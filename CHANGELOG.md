# Digitakt Companion — Windows changelog

## Preview 0.35.1

- Adjust vertex and engine LFO amounts independently. Existing projects migrate their shared amount to both.
- Remember the last assigned FX knob layout per plugin for new instances across projects.

## Preview 0.35.0

- Click M1 or M2 beside a parameter to open the corresponding curve designer.
- Use VERTEX and ENGINE together or separately on each LFO. ENGINE can
  directly modulate native parameters, hosted instruments and mapped FX.
- Assign four controls per insert and save them in the project. MIDI CC
  and modulation follow the knob positions.

## Preview 0.34.1

- Identify each assigned modulation curve beside its target's MIDI address.
  Filled M1 and M2 markers show contributions, including when both are active.
- Show the combined value on an outer knob arc and live filter and envelope
  graphs. Keep base values and editing gestures unchanged.
- Add a signed output bar under each assigned destination in ASSIGN.

## Preview 0.34.0

- Add Auto Channel to standalone MIDI I/O. Select Off or CH 1–16 and see
  the target slot. The setting is saved with the standalone MIDI ports.
- Route notes and CCs to the last selected sound slot across all pages.
  Key and sustain releases follow the slots where they started.
- Keep fixed channels available for independent sequencing. Auto has
  priority for notes and CCs on its own channel.

## Preview 0.33.1

- Schedule Windows MIDI messages with the same timer as the output thread.
  A difference between timers could delay clock, transport and CC messages.
- Show recent clock activity in MIDI I/O and Tempo. Send Continue when a
  running internal transport regains its clock output.
- Move the four engine channel selectors from Audio to MIDI I/O.
- Soften the main yellow and use the same dim gold styling across Preferences.

## Preview 0.33.0

- Standalone Utility > MIDI I/O supports multiple simultaneous inputs and
  separate Clock Out and MIDI Out ports. Choose one external sync input
  and optionally forward its timing. Existing MIDI output choices migrate.
- ASSIGN shows four route columns per page, with the track and parameter
  above each signed amount. Both curves retain all eight routes.
- Pixel knobs, revised glyphs, a pixel pop-out arrow and a matching frame
  around hosted plugin editors. Continuous plots remain smooth.

## Preview 0.32.0

- Standalone tracks have four serial VST3/CLAP inserts. Click FX again to
  change pairs, or use all four rows on HOST's CHAIN page.
- Each loaded plugin has a pop-out icon. Clicking the name opens slot options.
- COMP MIX prioritizes the four numbered engines. DT MIX remains optional.
- Added space around labels on the home screen, editor pages, recorder and
  Copperwild. The slim recorder shortcuts keep their original height.
- FX3 and FX4 take CC102–105 and CC106–109 on the sound channel while loaded.
  Existing locks and DAW parameter order are preserved. Project layout 12
  reads older two-insert saves. Keep an older copy for previous builds.

## Preview 0.31.0

- Replace the two mixer knob grids with six Companion and eight Digitakt faders. Keep the existing level, reset and CC mappings.
- Group REC into eight device meters and four stem meters with a common dBFS scale, held peaks and lane details on hover.
- Highlight STOP / SAVE during capture and keep the gaps between recorder buttons inactive. Show start errors alongside recording status, clear of the curve shortcuts.
- Draw dial arcs, envelopes, filter responses and modulation paths at window resolution. Keep the yellow pixel font and the original graph and knob gestures.
- Add direct plugin editor buttons on HOST and native FX. A second click brings the current window forward. The slot menus still handle loading, removal, wet level and bypass.

## Preview 0.30.1

- Give the header counter and beat pulse separate positions on home and musical pages. Keep play/stop hit areas unchanged.
- Lower the REC return button lettering slightly within its existing box.
- Use a lowercase i for equipment information and read the latest committed selection when opening a description.
- Keep visible RPG controls stable during timer refreshes. Hiding and re-showing buttons could cancel a mouse press before release; clicks now survive refreshes, including information access while recording.

## Preview 0.30

- Embed the four approved location images without redrawing them: First Winding, Underbus Gardens, Memory Orchard and Ceramic Rain. Retain the existing region artwork and portrait-only traveller.
- Reveal location scenery from saved completed discoveries, including previous characters and portable saves. New discoveries appear on the next idle World visit; they do not interrupt recording or another RPG page.
- Add previous/next known-place arrows, location names, short descriptions and a place counter. Browsing stays within the selected region and never changes the destination, kit, XP or story state; Travel remains separate.
- Move the REC-only hidden rune from the header to the right of recording status. Keep the slim sound and curve shortcuts.
- Prepare all small CPU landscape images before native painting. Audio collection, reward rules and profile schema are unchanged.

## Preview 0.29

- Separate CLASS and ENGINE PRACTICE captions so the equipped role is clear. Retain the four practice readers, thin recording shortcuts and direct item cycling with I descriptions.
- Add a persistent acquisition view under Journal / Item Log, including recording dates, grouped duplicates, grade ranges, camp leads and chapter gifts. Reuse historical journal metadata and keep portable character history; never invent missing dates.
- Continue the connected chapter through First Winding, the cabinet, Gardens, Charged Ruins, Memory Orchard, Open Turn and Unlit Return, with optional Ceramic Rain. Use departure kit, earned skills, patient routes and one-time fallback gifts; preserve earlier prose alongside return annotations.
- Invite new chapter reading from World and acknowledge notices without adding rewards. Keep preparation XP absent, Host outside story gates, XP/salvage rates and all audio processing unchanged. New rule-6 take metadata gates chapter continuation; existing take formats remain supported.

## Preview 0.28

- Expose Host as a fourth clickable engine practice, with The Borrowed Presence possession lore and existing hosted-instrument XP. Retain exactly three callings and all existing narrative gates; no new danger/reward mechanics or preparation XP.
- Restore direct click/scroll cycling through owned tools, wraps and relics. Place a separate I target inside each item box; descriptions are read-only and no longer contain an inventory or EQUIP menu. Worker-side cycling preserves rapid-click ordering and wraps in either direction.
- Give shortcut letters clear vertical space inside 12-pixel strips, still slimmer than 18-pixel RPG tabs. Bound ordinary button labels by their available width and make paired musical-page counters smaller, with a larger gap from the page name.

## Preview 0.27

- Hide the RPG entrance everywhere except REC. Returning from a musical editor opens the ordinary recorder; the slim shortcuts and Ferrite application icon stay.
- Add explicit Weaver, Channeler and Listener choices, plus frozen departure item identities for one tool, one wrap and one relic.
- Add three opening return encounters after A Path Under Roots. Blocked notes name the needed Loom Needle, Insulator Wrap or Echo Stone; first hints supply missing opening kit at camp. A new expedition must actually carry it to progress.
- Persist route attempts, results, brought kit and one-time camp grants together with the expedition ledger. Keep preparation XP, audio processing and existing reward rates unchanged; retain older take formats.

## Preview 0.26

- Add real REC navigation for four sound slots and both curve-design editors. Paint 10-pixel strips inside 14-pixel hit areas, clearly below the 18-pixel RPG tabs; preserve recording and RPG context through navigation.
- Use the approved Ferrite Ruins landmark as the executable/window icon and shared header rune across home, sound engines, curves and SEND pages. Restore the originating page when toggling back. Remove the redundant RPG BACK tab.
- Add original discipline descriptions, Synth/Metallic/Frequency Modulation practice cards, and a combined item description/unlocked-item list with explicit EQUIP and independent pagination.
- Add a per-character first-entry note and the first persistent expedition choice, A Path Under Roots, after two recorded minutes. Choices defer while recording, record once, and add no XP or salvage. The remaining authored path graph is still draft content.
- Migrate profile schema 1–3 to schema 4 with backups; retain narrative acknowledgement/results in portable character files. Keep story transactions and art/UI work outside the audio callback.

## Preview 0.25

- Show only the cached background in World, with recording time, XP, depth and explored-path progress. Remove the traveller, creatures, curve companions and enemy HP display from the landscape.
- Keep the approved traveller as a still character-sheet portrait. Remove the unused motion toggle and live curve values from the view refresh path.
- Append species sightings to completed expedition journal entries and receipts. Keep existing encounter/progression calculations, saved characters and older journal entries compatible; no live combat interaction is required.
- Verify the rendered world matches its background layer across all regions/callings, alongside portrait, journal persistence and existing audio/MIDI regression checks.

## Preview 0.24

- Replace the manually simplified traveller with the actual approved copper-pack artwork, embedded unchanged in the build. Prepare a cached 24-by-34 RGBA sprite from the full figure, preserving the hood, scarf, coat, distinct backpack and staff. Flood removal affects only edge-connected matte; the black hood opening stays opaque.
- Keep the same approved appearance across callings. Walking changes only small boot regions; gameplay affinities and equipment statistics continue as before.
- Enrich Ferrite Ruins and Oscillator Fields with broken board surfaces, mossy contacts and low ruin fragments, retaining the dark distance and existing landmark shapes.
- Composite the scene at 196-by-76 logical pixels before final nearest-neighbour scaling, so terrain, traveller, companions and creatures share one drawing grid. Portraits use the same cached artwork.
- Decode embedded images and build small caches on the UI side only, releasing full-size preparation images. No reward, save-format or audio-thread work is added. Record source provenance and landscape prompts under `Windows/Assets/Copperwild/ARTWORK.md`.

## Preview 0.23

- Implement the approved compact copper-backpack character on a fixed 16-by-18 source-pixel grid. Use a dark hood/face, one DT-yellow eye cell shifted right, moss scarf, full long coat with a straighter hem, distinct pack flap/closure, small boots and walking staff. Calling and gear changes retain small carried-tool details.
- Replace dense landscape grids and multiple foreground structures with sparse dark compositions. Ferrite Ruins follows the approved broken-gateway study with a barely visible winding, a few contacts and overgrowth. Use fixed subdued distance colours and yellow near accents.
- Simplify the other two regions to the same sparse style, retaining ancient stationary waveform architecture and a broken sanctuary. Remove the camp flame from the static background.
- Cache each region's 196-by-76 landscape on the UI side and draw the tiny character/creatures separately with nearest-neighbour scaling. Character source pixels and static drawing data introduce no new audio-thread work, reward rules or save-format changes.
- Generate real native-size/enlarged sprite previews and verify the single eye cell, sparse first-level composition, reduced motion and existing recording/persistence regressions.

## Preview 0.22

- Retain the hood following the user's correction; replace the straight helmet-like band with a soft asymmetric fold around the yellow face. Preserve the thin silhouette, tunic, Moss Cape and Twig Blade.
- Rework the world as open circuit-board ground with receding routes/pads, isolated temples, freestanding winding towers and overgrowth. Remove the enclosing side-column composition and rectangular sky fill.
- Add fixed sine-rib causeways, triangle scarps and square-wave aqueduct fragments to Oscillator Fields. They are ancient structures and do not move with animation, curves or LFOs.
- Add the user's seven visual references and ancient-waveform lore to `COPPERWILD_LORE.md`. Artwork is original code-drawn geometry; reference images are not bundled.
- Keep recording rewards, character saves and the audio activity collector unchanged. Verify stationary landscape geometry alongside existing recording/persistence checks.

## Preview 0.21

- Make the scavenger shorter and slightly cute while retaining narrow proportions, a pack and tools. Add more DT yellow, moss-green clothing patches, a living Moss Cape and a budding Twig Blade. Preserve item IDs and Coilkeeper lore.
- Widen the landscape vignette and draw the traveller at a much smaller world scale. Add sparse horizons, distant blue-grey circuitry, ivy, moss caps and shoots around broken structures; retain the yellow information column and original recorder controls.
- Award the first four finds at 2, 5, 10 and 20 cumulative recorded minutes, followed by thirty-minute intervals. Carry partial time across takes and restarts; splitting creates no bonus. Show remaining recorded time to the next find.
- Lower the first level threshold to 10 XP (about five quiet minutes) with increasing subsequent costs. First discipline rank requires 5 skill XP. Preserve earned XP/inventory; existing displayed ranks may rise under the gentler thresholds.
- Version new take rules at 4, keeping earlier pending takes' original salvage cadence. Retain schema-3 character saves/import/export and the existing bounded audio activity collector.
- Keep character-action feedback visible across idle refreshes; previously the reason a load/new/import was blocked could disappear before the next view update.

## Preview 0.20

- Restore the compact world vignette beside region/encounter text. Make interface controls DT yellow; use red copper for salvage, cool blue-grey for structures and green for plants. Replace bulky fantasy figures with slim hooded scavengers carrying packs and recovered tools.
- Replace class labels with Weaving, Channeling and Listening. Slow recording XP fivefold; unlock additional regions at two/eight cumulative recording hours. Extend encounter depths indefinitely with scaling health and longer-term skill growth.
- Expand salvage from twelve to thirty authored objects. Award an object every thirty cumulative recording minutes, with rising attunement grades and persistent duplicate counts.
- Add named local character saves, a load/new-scavenger menu, portable JSON export/import, recovery copies and cross-instance active-recording guards. Portable files omit recording folder paths.
- Migrate schema-1/2 profiles to schema 3, preserving earned XP, identity, inventory, journal, encounter phase and previously unlocked regions. Pending older takes retain their original XP/loot rules.
- Add `COPPERWILD_LORE.md` with scavenger callings, Coilkeeper lore, implemented items and clearly marked future strata/items. Keep all new character/library/reward I/O off the audio callback.

## Preview 0.19

- Align Copperwild with the Companion's yellow and bronze; use Digitakt yellow for skin and reserve sparse green accents for vegetation. Add layered Knight/Mage/Ranger sprites, class poses, three circuit-ruin landscapes and nine creatures. Animate only the visible view; reduced motion freezes every sprite.
- Add free class switching, three travel regions unlocked by cumulative recording duration, smaller encounters and persistent bosses. Equipment, XP and class training improve combat; progression integrates across takes without rewarding repeated Record clicks. Capture class/region/gear at take start.
- Add stack counts for duplicate loot and trace-room discoveries from actual recorded project parts. Preserve existing XP, equipment, journal UUIDs and pending takes through profile-schema migration with an original backup.
- Enable optional progression in VST3/CLAP. Lazily attach a shared low-priority service when an editor or explicit real-time recording needs it; ordinary playback and offline renders create no awards. Protect cross-application writes with the existing interprocess lock.
- Expand tests for migration, whole/split combat equivalence, balance fixtures, class/region art and palette, reduced motion, part discovery and editor-free plugin shutdown/state restoration. Hardware/DAW stress testing remains separate.

## Preview 0.18

- Add Copperwild, an optional standalone recording RPG reached through a small moss-covered doorway on REC. World, Character, Journal and Settings stay inside the tab; recording controls remain available. The game starts closed and generates no popups or audio.
- Award bounded XP for saved duration, the two curves, mapped incoming CC changes, native/hosted engine activity and sound slots. Carry fractional XP and eight-minute loot milestones across takes. Add twelve prototype items, three equipment slots and persistent automatic Coilkeeper progress.
- Keep new audio-thread activity collection fixed-size and allocation-free. Perform reward calculations, profile locking and game file writes off the audio thread; update the visible game at 10 FPS and let the reward worker sleep when idle.
- Add take UUIDs, atomic completion manifests, per-user profile/award ledger, backup recovery, retryable reward receipts and editor-independent recording-error finalization. RPG persistence is separate from project/part state. Plugin progression remains disabled in this preview.
- Add exact audio/MIDI identity, scoring, persistence/recovery, concurrent writer and three-size UI checks. See Windows/COPPERWILD.md for current scope and limitations.

## Preview 0.17

- Add sixteen Home part buttons with current/queued indicators, automatic retention of outgoing edits, first-use cloning, copy-current action and a project-wide part bank in layout11. Older projects retain their live sound in Part1.
- Capture all four native engine choices/sound/voice/slope settings and both complete modulation configurations. Switch with fixed-size copies and try-locks, retain native notes/insert instances, restart curves and smooth the output boundary over4ms. Project mixer, input channels, hardware and plugin chains remain shared.
- Configure Immediate, Next beat grid or After N beats (1–64). Timestamped latest-wins requests retain a boundary crossed before the next callback; transport loops reschedule pending waits. Stopped/unavailable clocks apply immediately. Switching uses audio-buffer boundaries.
- Repeated requests for the same queued part retain its deadline. Resolve a downbeat PC before routing that buffer's notes, CC locks and MIDI-triggered LFOs, so first-step messages address the new part. A contended curve edit defers the complete switch without blocking audio.
- Configurable Program Change channel/off and first program; default CH16, displayed1–16 (wire0–15). Export the same sixteen parts through the DAW program API.
- Add named JSON sound presets for Synth, Metallic and FM under Windows Documents/DTX Companion/Presets; save/load menu and Init per engine, independent of projects and track receive channels.
- REC now has eight physical-input/lane meters and four Companion stem meters before and during recording. Sparse active-channel compaction retains physical mappings; missing sources show unavailable. Part changes preserve an active take.

## Preview 0.16

- Add a narrow persistent activity bezel: four numbered segmented audio meters on the left and two signed modulation strips on the right, visible on Home and all pages in standalone and exported plugins.
- Meter post-insert/output/alignment track audio before master, with instant attack, smooth release, short peak hold and a perceptual unlabelled scale. Curve strips show actual output after Depth, a zero notch and dimmed bypass state.
- Add a small beat pulse beside transport, following only an available playing clock. Briefly brighten and underline visible values changed by MIDI/automation or effective modulation; suppress manual drags and page changes, and limit continuous modulation flashes to four per second.
- Preserve the 480 x 300 control area inside a 504 x 300 frame (1008 x 600 default). Update standalone and DAW window constraints, scaled hit testing and native plugin editor size checks. Activity reads do not change parameter values, saved state, MIDI routing or audio.

## Preview 0.15

- Enlarge bottom page counters to the section lettering size, including LFO1/4 through4/4. OSC/FILT/CURVE/ASSIGN retain their paired counters and independent subpage memory.
- Click the top-right transport area on home or performance pages to start/stop the standalone. Companion-clock mode generates clock; Digitakt-clock mode sends only requested transport and receives clock. DAW indicators remain host-controlled. Enable DT Transport Receive and select its MIDI output for hardware control.
- Four vertex LFOs per curve. LFO section cycles through four pages; Amount moves to H directly below Destination, Phase stays F, Trigger replaces Smooth at G, and E gives the curve's note-trigger channel.
- Trigger modes Free, Transport and MIDI Note. Free phase survives transport starts; Transport resets on start/restart or play rising; MIDI Note waits for a positive-velocity note on the curve input channel, then retriggers on subsequent notes. Clock/rate mode stays in MULT. Manual R/CC30 restarts all sources; old smoothing/active CCs remain compatible.
- CURVE2 F adds Direction (CC38). Reverse turns around continuously at the current playhead, wraps when looping, and holds the left endpoint in one-shot mode. Restart begins at the selected direction's edge.
- Layout10/lfoVersion1 stores four sources, triggers and reverse. Old two-source projects keep their first two settings, default to Transport triggering/forward playback and add unassigned silent sources. New controls use separate CCs.
- Integration processor fixtures now live on the heap rather than exhausting the default test-process stack as source state grows.

## Preview 0.14

- Make the continuous yellow LFO preview brighter than the grid while retaining a softer colour than the editable curve, with no white/dotted overlay.
- Show subpage counters beside bottom section names: CURVE/ASSIGN/LFO and paired native OSC/FILT sections display1/2 or2/2, including remembered inactive pages. Keep the large section lettering and use a smaller inline counter so ASSIGN fits.
- Replace whole-envelope time normalization with independently sized A/D/R segments. Attack stays left-anchored, release stays right-anchored, and the illustrative sustain hold fills the gap. Decay cannot move/reshape attack or release; sustain remains vertical-only. Actual time labels, envelope DSP, CCs and state are unchanged.
- Test geometry, pixel-identical attack/release regions during a decay sweep, rendered footer changes and independent page memory. Save short/long-decay comparison snapshots for both envelope pages.

## Preview 0.13

- Native OSC/FILT/AMP/FX sections replace the separate VOICE tab. Reclick OSC on the Synth engine for Mode/Glide; reclick FILT on every native engine for slope. Sections remember their last subpage per track while the editor is open. Existing parameter/page identities remain compatible.
- FILT2 adds 12/24/36/48 dB/oct LP/HP slopes (BP 6/12/18/24 dB/oct per side), CC68. One to four cascaded TPT sections; resonance belongs to the first section and extra sections are non-resonant with unity-centre BP gain. Existing projects default to the original one-section filter.
- Lower the neutral filter response/reference line within the display. Both filter pages show the selected slope using the actual cascade response.
- Double-click and right-click Reset share real parameter defaults for native synths, voice/slope, mapped plugin parameters, modulation controls and Companion mixer levels. Hardware defaults are not guessed.
- Right-click native/insert controls to add either curve at +25%, edit its assignment or remove matching routes. New routes use free slots, existing routes/amounts are retained, and a full matrix is never overwritten. Slope and glide become additional matrix destinations without changing legacy destination CC choices.
- Append four slope automation parameters after existing ordinal204; layout9 stores and validates each track's section count, with backward migration to one section.

## Preview 0.12

- Restore the continuous muted-yellow LFO preview behind the bright editable curve, retaining its hide toggle and fresh geometry.
- Refine filter/amp envelope graphics with subtle shading and stage highlighting. Sustain moves only the plateau vertically; nominal release spacing no longer changes with sustain level. Envelope audio is unchanged.
- A shared filter-response plot replaces cutoff/resonance circles: left/right columns retain their drag/reset gestures, values and CC/channel labels. The response shows LP/BP/HP blends and resonance from the production filter coefficients.
- Replace the explicit Chamberlin core with a trapezoidal state-variable filter after measuring unwanted high-frequency BP amplification. At 48 kHz, 8 kHz cutoff and 18% resonance, 20 kHz changes from +7.89 to -16.22 dB. Existing patch sound can change; stored values and parameter/CC identities remain compatible.
- Both centre MIDI type values (63/64) select pure BP. Add measured core/synth response, display agreement, sustain geometry and actual UI gesture regressions. See Windows/FILTER_RESPONSE_NOTES.md.

## Preview 0.11

- Native filter and amp pages replace the four upper knob drawings with one continuous ADSR envelope. Each original column still edits its stage by vertical drag, with Shift fine adjustment, double-click reset, actual values and fixed CC/channel labels below.
- Envelope geometry follows the native engine's attack, decay, sustain and release slopes. The sustain hold is illustrative; held notes can sustain indefinitely.
- Curve designers draw the editable base curve as a solid yellow line and the LFO-adjusted result as a white dotted preview only when different. A per-editor LFO PREVIEW button hides the overlay without changing modulation.
- The preview now applies current LFO offsets to the latest editable vertices, preventing a stale default shape before audio callbacks or after edits. Restart clears displayed LFO offsets immediately.

## Preview 0.10

- Modulation sections CURVE / ASSIGN / LFO / MIDI; reclick the selected section to toggle its two subpages, with a1/2 or2/2 indicator and per-curve subpage memory while editing.
- CURVE1 keeps Bend/X/Y below the designer; CURVE2 combines curve rate, multiplier, depth, loop and bipolar controls. Each LFO page contains its own multiplier.
- MULT has fifteen FREE and fifteen BPM factor choices. Separate Active/Sync knobs are removed. Existing multiplier, sync and legacy LFO bypass CC functions remain compatible.
- Native Synth/Metallic/FM filter pages put ADSR on top and cutoff/resonance/type/env amount below, retaining fixed CCs and host parameter identities.
- Old RATE/MIDI page selections migrate to the new sections without changing source values or recorded grooves.

## Preview 0.9

- Device-driven recorder inventory lists all detected input/output channel names and enabled states. No Digitakt-specific input layout is required.
- Up to64 named, armed mono/stereo device lanes, arbitrary L/R choices, All mono / All pairs allocation and explicit Enable assigned inputs. Includes external-input channels when exposed by the driver.
- Four Companion stems and two modulation CC lanes retained; optional final Companion mix captures post-master app output. Generic lane files and full source/device manifests.
- Saved device/channel bindings resist active-channel compaction, follow unique channel names on reorder and prevent silent reassignment to another device. Preview0.8 routes migrate from enabled-input ordinals.
- Independent device return monitor inputs; driver inventory updates at audio-device lifecycle changes. DT MIX/FX hardware mappings remain Digitakt I-specific.

## Preview 0.8

- Common RATE page for curve/LFO1/LFO2 base rates and independent /16–x16 speed multipliers; synchronized quarter-beat steps include 3, 5 and 6 beats. Old synchronized projects retain their durations.
- Removed redundant SETUP vertex selector and CC28.
- Curve MIDI pages with live output enable, CC/channel and min/max mapping. Exported VST3/CLAP now advertise MIDI output.
- Track 8 COMP MIX / DT MIX / REC: four Companion levels, DT return and smoothed master; eight hardware levels using CC95; recorder with up to 13 WAV stems and two tempo-aware modulation CC lanes.
- Explicit multi-input assignments and up to 64 device inputs; missing hardware sources are reported and omitted. Background disk streaming, shared sample count, incomplete-take reporting and safe device-change finalization.

## Preview 0.7

- Eight vertices per curve with stable IDs and individual X/Y/bend CCs independent of selection. Inserting/deleting other points preserves existing addresses; deleted-point LFO targets disconnect.
- Two independent vertex LFOs per curve, with sine/triangle/saw/square, free or tempo-synced rate, signed amount, phase, smoothing and bypass; added LFO1/2 pages and CCs.
- Base/effective curve display and saved vertex/LFO state. Older curves above eight points simplify with the full original point array retained for recovery.
- Simple Synth VOICE page with Poly/Mono Legato and 0–2 s glide; last-note priority, held-note return and standard sustain-pedal handling. New automation parameters append after previous ordinals.
- Investigated native retrigger clicks; added 4 ms switch-and-ramp correction to active voice reset/steal. Boundary-jump regressions pass at 44.1/48/96 kHz.
- Corrected the explicit SVF's stability bound at high cutoff/low resonance, found during glide tests. Added DSP_RETRIGGER_NOTES.md with sources, metrics and limits.
- Updated MIDI reference; selected-point CC17/18/19 aliases retire in favor of stable vertex addresses.

## Preview 0.6

- Replaced page-following MIDI controls with fixed addresses; sound parameter locks remain consistent on every UI page. Old CC assignments must be updated to the new reference.
- Dedicated input channels for each curve and hardware FX controls; all knob pages display their CC/channel addresses.
- Each curve now has eight freely targeted routes over ASSIGN 1/2. Amounts range from -100% through exact centre zero to +100%; old positive amounts migrate unchanged.
- Curve page uses Speed/Curve/X/Y; Depth moves to Setup with Loop/Sync/Bipolar/Vertex. Run knob removed; modulation bypass uses a footer button or dedicated CC.
- Adjustable per-control hardware display correction, with delay TIME defaulting to +1 based on the reported one-step discrepancy. No correction is assumed for other FX controls.
- Standalone stereo return monitoring/gain, driver latency display and signed manual relative timing alignment.
- Companion master BPM/start/stop/continue, sample-clock 24 PPQN with scheduled MIDI output, no raw input echo, and full-beat incoming BPM averaging/display deadband.
- Audio-active hardware MIDI locks retain their sample offsets; GUI edits are sent at the next audio block.
- Common Files and per-user VST3/CLAP browse shortcuts plus last-folder memory.
- Saved curve/routing/transport/calibration state and migration from prior Windows previews. Hardware synchronization and display mapping still require physical checks.

## Preview 0.5

- Track selection uses two rows of four tiles.
- Track 6 is a second independent curve editor; Digitakt FX moves to track 7 and track 8 stays empty.
- Both curves can modulate the eight insert parameters exposed on each sound track's FX page; offsets combine while base values and saved plugin states are retained.
- Function-aware knob values and steps: eight FM algorithms, four metallic models, pitches, ratios, switches, real times/frequencies and plugin-provided text.
- Live incoming CC and MIDI-channel labels below internal-synth knobs; added MIDI_CC_REFERENCE.md.
- Earlier eight-track projects migrate the FX selection/page; both curves save independently.
- Recorder, vertex LFO and animated interface ideas captured in FUTURE_IDEAS.md without implementation.

## Preview 0.4

- Eight tracks: four independent sound tracks, modulation on track 5, Digitakt effects on track 6 and two reserved tracks.
- Assign Synth, Metallic or FM to any sound track, with separate voices, patches, channels and inserts; optional standalone plugin sources remain available.
- Editable curved modulation envelope with up to 16 points, loop/one-shot, free playback, tempo sync, four destinations and depths.
- Modulation changes effective DSP values without overwriting base parameters or DAW automation.
- Per-track project state and migration from earlier Windows previews; track 1 retains previous automation IDs.
- Windows-only project cleanup: removed Swift application sources and Xcode project configuration; retained native C DSP required by Windows.

## Preview 0.3

- Owned floating VST3/CLAP editors with fitted client sizes, native CLAP child parenting and display-scale conversion.
- Independent two-slot insert chains for built-in sources, saved wet mix and bypass.
- Digitakt I delay/reverb and eight-track delay/reverb send pages, configurable MIDI output and channels.
- Hardware settings restore without transmitting; only control edits send CC messages.

## Preview 0.2

- Pixel interface with one eight-control page visible at a time.
- Standalone VST3/CLAP instrument hosting, serial effects and parameter macros.
- Companion VST3 and CLAP instrument exports, plugin/project state and integration tests.

## Preview 0.1

- Native Windows standalone, C synthesis engines, audio/MIDI setup, test note and patch state.
