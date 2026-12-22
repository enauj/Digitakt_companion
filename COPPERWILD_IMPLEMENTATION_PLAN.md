# Copperwild: hidden recording RPG implementation plan

## Preview 0.30 - discovered scenery (1 November 2026)

First Winding, Underbus Gardens and Memory Orchard now have their approved still
landscapes within Ferrite Ruins. Ceramic Rain has its approved landscape within
Oscillator Fields. Existing chapter discoveries reveal them automatically; no
new recording or profile migration is needed for a previously completed site.
A blocked encounter hint does not reveal its completed-route landscape.

WORLD shows a location name, one atmospheric sentence and previous/next arrows
with a place counter. Browse known places within the selected region; TRAVEL
still chooses the expedition region. Browsing is local presentation, never a
reward, story action or destination change. A new discovery is shown on the
next idle WORLD visit, without interrupting another page or recording. Explicit
browsing is remembered per region for the lifetime of that editor; a reopened
editor starts with that region's most recently discovered place.

The hidden rune is back on the right beside recording status, below the three
recording controls. It remains exclusive to REC. Prepared 196-by-76 CPU images
are reused, with no image loading in paint or audio callbacks. The traveller
remains on CHARACTER only. Region unlocks, item gates, XP and save schema stay
unchanged. Repeat-approach choices and a navigable narrative path map remain
future work; the scenery arrows are not that path map.

Current preview 0.29 implements the dated acquisition log, clear CLASS / ENGINE
PRACTICE labels and the connected chapter through Open Turn, Unlit Return and
optional Ceramic Rain. Alternate repeat approaches, known-path browsing and
later strata remain future work. Preparation XP remains deliberately absent.

Next narrative phase — **design only**, 30 October 2026: see
[Copperwild narrative paths and implementation slices](COPPERWILD_NARRATIVE.md).
This supplements the historical implementation plan below with first-entry and
discipline cards, persistent post-expedition choices, distinct item uses and an
interconnected Coilkeeper chapter. No runtime changes accompany this draft.

Preview 0.26 implements the reviewed navigation/reading layer and first
persistent narrative discovery. Recorder shortcuts use 10-pixel ink with
14-pixel hit areas; the shared Ferrite landmark is the app/window icon.
The later interconnected chapter graph remains future content.

Status: steps 1-3 implemented in preview 0.18; art, encounters, regions, part
discoveries and plugin support in 0.19; revised scavenger direction, slow endless
progression, thirty items and local/portable character saves in 0.20 (30 October
2026). Preview 0.21 adds a smaller moss-clad traveller, open landscapes and faster
opening progression. Preview 0.22 keeps the hood and adds open circuit-board
terrain, freestanding temples/coils and ancient stationary waveform structures.
Preview 0.23 translates the approved copper-pack traveller and sparse first-level
art studies to native pixels, with cached scenery and darker distance colours.
Preview 0.24 replaces that redraw with the actual approved artwork, richer
terrain and one logical scene-compositing grid. Preview 0.25 keeps the world
background-only, moves encounter flavour to completed journals and reserves the
approved portrait for the character sheet.
`Windows/COPPERWILD.md` describes current behavior. `COPPERWILD_LORE.md`
supersedes the original class names, reward pace and item count below; historical
planning details remain for context.
Target: the current Windows/JUCE Companion, standalone first, with the shared
processor architecture kept compatible with VST3/CLAP.

## 1. Product contract

Copperwild is a small pixel RPG set in ancient, overgrown Digitakt circuitry.
Each recording is an expedition. Musical activity develops the adventurer;
successfully saving the take awards XP, expedition progress and possible loot.

- Enter only through a small moss-covered circuit tile on track 8 > REC.
- Start every application session with the RPG closed. Never open it automatically.
- Closed means no RPG banners, sounds, badges, notifications or save dialogs.
- Progress accrues even if the player never opens the RPG or closes the editor.
- Opening it reveals the current expedition, character, equipment and journal.
- Rewards are applied automatically. Opening a chest only reveals existing loot.
- No extra clicks are added to recording or saving. No musical controls are locked.
- All game stats affect the game only. Equipment never changes sound or MIDI.
- No failure penalties, recording quotas, daily streaks or required class choice.
- Quiet passages, repetition, slow modulation and short takes remain worthwhile.
- Include a fully disabled mode, alongside the default quiet background mode.

## 2. First playable release and later scope

The first release should already feel like a small world, rather than just an XP
counter. Include one region, the Ferrite Ruins; a camp; one adventurer; walking,
idle and encounter animations; two curve companions; and a simple automatic
encounter with persistent progress against the Coilkeeper.

Include character level, Weaving (curve 1), Channeling (curve 2), MIDI shaping,
engine mastery (Synth, Metallic, FM, and a shared Hosted Instruments category),
minor affinity for slots 1-4, and a journal linked to take folders. Start with
weapon, armour and charm slots, about twelve authored items, and a small set of
creatures. Initial equipment supplies the character's appearance and game stats.

Current callings are freely switchable Weaving, Channeling and Listening, with
slim scavenger tool silhouettes and training affinities. Tool, wrap and relic
slots hold thirty authored objects with rising salvage grades. Three regions
unlock slowly; encounter depths scale continuously without a final victory screen.
Named local snapshots, new scavengers and portable JSON export/import are
implemented. Additional strata and story content remain in the lore ledger.

## 3. Recorder-tab interaction

Use the existing logical 480 x 300 pixel canvas and nearest-neighbour scaling.
Prototype a 24 x 24 logical-pixel circuit doorway with a larger clickable area in
unused REC-page space. Verify its exact placement against all twelve recorder
meters before committing coordinates. Keep RECORD, STOP / SAVE, FOLDER, INPUTS,
elapsed time and error information fully accessible.

Clicking the tile opens an in-tab RPG view, with the same recorder controls and
status anchored above it. Its lower area provides World, Character and Journal
views. Back or Escape returns to the ordinary REC view; navigating away also
closes the RPG view. Switching tabs never stops an expedition or recording.

World shows a camp when idle and automatic exploration while recording. Stop /
Save updates the journal without taking over the screen. A result card is shown
only inside the RPG, when requested. Character allows equipment changes; Journal
shows XP breakdowns, finds, recording duration and Open Take Folder. Missing or
moved recordings show an unavailable link without deleting the adventure.

The closed tile is static by default. Enable optional subtle animation and
reduced motion inside RPG settings. Give the tile an accessible name and keyboard
activation; RPG shortcuts operate only when its view has focus. Game sounds are
outside the initial scope, keeping recorder output and monitoring unaffected.

## 4. XP and activity rules

Use recording sample time, independent of UI frames, wall-clock changes, tempo
and audio buffer size. Count accepted captured frames only. Put tuning values
and a rules version in one configuration, not in UI code.

Initial balancing proposal, to tune with real sessions:

| Source | Qualification | Initial reward |
| --- | --- | --- |
| Saved recording | Accepted duration, including quiet passages | 10 character XP/minute |
| Curve 1 | Enabled curve contributes to a valid local route, or enabled external CC output | Up to 5 Weaving XP/minute |
| Curve 2 | Same, assessed independently | Up to 5 Channeling XP/minute |
| Incoming MIDI CC | Recognized, applied parameter changes; duplicate values ignored | Up to 5 MIDI shaping XP/minute |
| Engine | Recorded track activity, credited to its current engine | Up to 5 mastery XP/minute, shared across active engines |
| Sound slot | Same activity, attributed to the slot | Up to 2 affinity XP/minute, shared across active slots |

General character XP is the base reward plus a bounded activity bonus of at most
50% of base XP. Skill XP is tracked separately; adding sources cannot multiply
general XP without limit. Carry fractional XP across takes instead of rounding
each take upwards. No fixed reward for pressing Record or Stop.

Curve qualification uses effective, normalized destination contribution after
enable/depth/amount checks, valid engine destinations and clipping. Identical
routes are not additional rewards. A meaningful held contribution counts;
movement adds a small capped bonus. Fast oscillation, larger depth and more
routes must reach the same ceiling. Begin with a normalized deadband near 1/127
and tune it against slow and shallow curves. Local curve use is associated with
an active recorded track. External output qualifies from enabled transmission;
the app cannot confirm that a connected synth received or used it.

Incoming CC credit covers native sound controls, curve controls and explicitly
mapped rack controls. Ignore unmapped messages, duplicate values, clock and
transport traffic. Collapse repeated changes into bounded time-window activity;
do not score MIDI message volume. Curve output is not counted again as incoming
CC activity. Host automation and mouse edits are not additional CC sources.

Engine/slot activity uses a low-level signal threshold and short release grace,
plus routed note state where available. Reward active time, never loudness or
note density. A drone qualifies; unused silent slots do not. Accumulate by engine
at the time of use, so changing parts or engines mid-take does not reassign XP.
External-input-only recordings still earn full base XP, without guessed engine
attribution. Hosted instruments share one mastery category initially.

Allow recording time to earn XP even during a long minimal session. Initial
release has no duration cap or silence detector for base XP. This is a personal
creative toy, not a competitive economy; avoid intrusive anti-cheat machinery.

Defer the preparation/editing bonus until activity scoring is proven. Later,
compare a bounded pre-take baseline with the curve actually used in a recording;
mouse jitter, preset restores and repeated undo must not earn edit bonuses.

## 5. Encounters, loot and character progression

Translate recording duration into expedition distance. Equipment, character
level and curve/engine skills affect automatic encounters. Boss progress carries
across recordings; stopping early is returning to camp, never a defeat.

Keep combat rewards secondary to recording XP. Start with authored region
milestones and a small loot table. For example, earn a loot opportunity every
eight cumulative recorded minutes, carried across takes. Split recordings must
not produce additional opportunities. Store each opportunity's random seed and
result before presentation; reopening or restarting cannot reroll it. All XP,
encounter and loot calculations must produce equivalent results when the same
activity is split across takes, apart from journal presentation.

Define initial level thresholds in data: for example, the XP cost to advance
from level L is 50 + 25 * (L - 1). Balance early visible progress around a normal
recording session. Keep skill levels and encounter difficulty bounded so newly
found gear remains usable. Inventory stacks duplicate items; nothing disappears
because an unseen inventory filled up. No manual claim requirement.

## 6. Implementation architecture

The existing integration points are:

- `Windows/Source/Processor.cpp`: `processBlock`, incoming CC handling, effective
  modulation routing, engine rendering, track activity and `startRecording`.
- `Windows/Source/SessionRecorder.h/.cpp`: shared sample counter, capture,
  background disk writer, stop/finalization and `Recording.json`.
- `Windows/Source/PixelEditor.h/.cpp`: REC rendering/hit testing, logical pixel
  coordinates, scaling and the existing 30 Hz display timer.
- `Windows/Source/ModulationCurve.h/.cpp`: curve state, routes, effective output
  and MIDI output configuration.
- `Windows/Source/PartActions.cpp`: actual part transitions for future exploration.
- `Windows/CMakeLists.txt`, `Windows/Tests/RecorderTests.cpp` and the existing
  plugin/editor suites: source registration and integration verification.

Proposed new components:

| Component | Responsibility |
| --- | --- |
| `AdventureTelemetry` | Fixed-size recording statistics and bounded activity windows |
| `AdventureRules` | Pure, versioned XP, encounter, loot and level calculations |
| `AdventureService` | Take lifecycle, immutable results, background award processing |
| `AdventureProfileStore` | Profile, inventory, journal and deduplicated award ledger |
| `AdventureContent` | Stable IDs and authored regions, items, creatures and tuning |
| `AdventureView` | In-tab pixel rendering, navigation, equipment and journal |

The audio callback updates only preallocated counters and bounded records.
No RPG file access, locks that wait, allocations, JSON, random rolls, combat
simulation or UI calls belong there. Use a preallocated handoff or atomic
snapshots. Score time in sample-based windows and account for engine/part changes
at their application point. Telemetry must follow the recorder's accepted-frame
boundary, not assume every attempted capture succeeded. Saturating counters or
telemetry overflow must never stop audio capture; report incomplete RPG detail
inside the game and preserve the recording.

Run award calculations and profile writes on a separate background service.
Do not add game work to the recorder disk writer's time-critical draining loop.
The view reads immutable snapshots. Allocate/load pixel art off the audio thread;
animate only the visible game view at approximately 8-12 FPS using the existing
display timer. Use layered pixel sprites for body, weapon and armour; define
origins and attachment points before creating the item art.

## 7. Lifecycle, persistence and recovery

Assign each successfully started take a UUID. Snapshot the profile ID, telemetry
rules version and expedition seed before capture begins. Failed starts create no
expedition rewards. The lifecycle is recording -> finalizing -> saved/pending
award -> awarded, or incomplete. Displayed progress during a take is provisional.

Add an authoritative finalization result after audio/MIDI closure and a successful
manifest write. The current `Recording.json` complete field is constructed before
the manifest write itself; the new award path must check the final write result.
Publish one immutable completion record per take, independent of editor lifetime.
Cover stop/save, automatic capture failure, device change, state restore,
prepare/release and processor destruction. Part changes remain in the same take.
Keep shutdown ordering explicit so the recorder finishes before the service dies.

Only complete, successfully persisted takes receive rewards in release 1.
Incomplete takes may appear in the journal, labelled incomplete, without penalties
or rewards. Zero-frame takes receive nothing. A future recovery feature can award
verified partial recordings separately; do not imply that exists initially.

Keep one per-user profile outside patch/project/part state. Proposed location:
`%APPDATA%/DigitaktCompanion/Copperwild/`, with versioned profile data, journal,
award ledger and backup. Opening old patches must never reset a character or
replay rewards. Store profile changes and applied take IDs in the same atomic
transaction, protected against concurrent writers across processes. An append-only
ledger plus compacted snapshots is preferable to endlessly rewriting journal history.

Write a versioned adventure receipt beside each take as `Adventure.json`, holding
the UUID, profile ID, accepted-frame stats, rules/content version and fixed award.
Keep audio/MIDI manifest compatibility; old readers can ignore new fields/files.
A failed receipt/profile write queues a retry without invalidating recorded audio.
Persist pending take locations off the audio thread before recording starts, so
recovery can inspect known takes without scanning arbitrary user folders. On
restart, reconcile complete takes, receipts and the ledger; replay each UUID at
most once. Preserve pending entries until the ledger commit is durable. A copied
take does not award again. Never automatically import rewards from unrelated files.

Unreadable profile data is backed up and recovered from the last valid snapshot
without blocking recording. Migration is versioned. A future unsupported schema
is preserved without overwriting it. Keep all recording paths and progress local.

Ship standalone support first. Before enabling awards in VST3/CLAP, finish and
test shared-profile concurrency, editor-free finalization and host shutdown.
Only explicit built-in recorder sessions in real-time processing qualify; DAW
playback, offline renders and project loading must not generate game rewards.

## 8. Delivery sequence and acceptance gates

1. **Scoring and data model.** Implement pure rules, content IDs, profile schema,
   cumulative loot progress and deterministic results. Verify short/long takes,
   drones, shallow/held curves, duplicate CC, split takes and fractional XP.
2. **Recorder integration.** Add UUIDs, bounded telemetry, authoritative completion,
   receipts, atomic profile commits and recovery. Prove rewards work with no editor
   and are applied once through every stop path. Keep the game UI absent here.
3. **Hidden playable view.** Add the REC tile, camp/expedition scene, character,
   basic automatic encounters, equipment, journal and take-folder links. Include
   disable/reduced-motion settings. The closed recorder remains fully usable.
4. **Art and balance pass.** Create the adventurer, two companions, region tiles,
   initial items and creatures. Tune a two-minute sparse drone, a five-minute
   modulated performance, a CC-heavy take and a twenty-minute jam. Confirm the
   rewards encourage exploration without demanding more modulation or volume.
5. **Plugin support and expansion.** Validate shared-profile access in multiple
   instances, real-time/offline behavior and host lifecycle; then enable plugin
   awards. Add classes, further regions and part discoveries in separate changes.

Each implementation step should remain independently reviewable. Release the
standalone feature only after steps 1-4 pass, rather than shipping the XP counters
without a usable character/world view.

## 9. Verification and completion criteria

- Unit tests for scoring, time-window normalization, clipping/disabled routes,
  engine attribution, saturation, deterministic loot and persistence migrations.
- Integration tests for recording with the game closed and with no editor,
  repeated stop calls, back-to-back takes, device changes, errors, state restores,
  engine/part changes and shutdown. Simulate crashes around receipt/ledger commits,
  corrupt profiles, denied writes and concurrent profile access.
- Confirm identical audio and MIDI against deterministic baseline fixtures with
  the feature disabled, quietly enabled and visibly open. Run existing DSP,
  recorder, parts, modulation and plugin regression suites.
- Verify sample rates and several buffer sizes produce equivalent activity XP
  within the defined sampling tolerance; thread/allocation checks cover the new
  telemetry path. Measure CPU and recording reliability with the game open/closed
  and test a sustained hardware recording. Timing budgets follow that measurement.
- Render/snapshot REC closed, World, Character and Journal at minimum/default/
  maximum window sizes. Check meter/control collisions, click targets, text,
  keyboard focus, equipment layering, missing take links and reduced motion.
- Add the new sources/tests to CMake and packaging, document the optional feature
  and profile location, and update README/FUTURE_IDEAS only when implemented.

Done means someone can ignore Copperwild entirely while recording, then open the
small tile later and find a persistent adventurer whose history comes from their
saved music. No implementation choice may add a required game interaction to
recording or saving.
