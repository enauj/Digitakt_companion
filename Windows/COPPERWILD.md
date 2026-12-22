# Copperwild recording RPG - preview 0.29

## Preview 0.30.1 - equipment information

The lowercase i at the right of each item slot opens that selected tool, wrap
or relic's description. It remains readable during recording. Timer refreshes
preserve held mouse presses instead of hiding and re-showing the same controls.
The reader uses the latest committed selection, even between display updates.
Header transport elements are spaced apart, and the REC return label sits
slightly lower within its original button. Audio and progression are unchanged.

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

The Ferrite Ruins rune appears **only on track 8 > REC**. It toggles
Copperwild there; Escape leaves a reading card first, then closes Copperwild.
Home, engines, curves and SEND have no RPG entrance. The RPG starts closed.
The Windows app icon still uses the Ferrite landmark.

REC has four thin slot shortcuts above Record / Folder / Inputs and two curve
shortcuts along the bottom. These open the actual assigned engine and curve
design pages. The editor header's REC button returns to the ordinary recorder
with Copperwild closed; click its rune to enter again. Navigation never starts
or stops a recording. Shortcut ink is 12 logical pixels inside a 14-pixel
hit area, compared with the RPG tabs' 18 pixels.

Successfully saved takes award progression quietly, including when the RPG is
closed. No claims, popups, sounds or additional recording steps are required.
Equipment and callings affect only the game, never sound, MIDI or synth access.

## Prepare, discover, return

On CHARACTER the **CLASS** caption identifies the equipped **Weaver**, **Channeler** or **Listener**. Choose there, then equip exactly
one tool, one wrap and one relic. Recording captures that class and the actual
three item identities. Camp changes cannot change a departed expedition.
Equipment and class controls are disabled in the UI during recording.

After resolving A Path Under Roots, each calling has its own first route:

| Calling | Encounter | Item to bring | Leads towards |
| --- | --- | --- | --- |
| Weaver | The Broken Crossing | Loom Needle as tool | Underbus Gardens |
| Channeler | The Charged Contact | Insulator Wrap as wrap | Ceramic Rain |
| Listener | The Answering Hollow | Echo Stone as relic | Memory Orchard |

Two accumulated recorded minutes in a calling produce an encounter. Short takes
carry towards that interval. A blocked encounter stays in the journal and names
the item that could help. The first hint supplies that opening item at camp if
it is not already owned, without equipping it. Equip it and make another
expedition: inventory ownership alone never passes a gate. Another two recorded
minutes in that calling allow the return. FINDINGS opens the note and records
which kit was actually brought. Successfully resolved paths remain saved;
changing calling never erases another path. The later destinations are leads,
not playable chapters yet. These story grants do not alter salvage cadence or
add XP. Replaying a completed take never duplicates the grant or outcome.

Preparation alone currently earns **no XP**: preset saves, mouse knob edits and
curve drawing outside recording are not tracked. Successfully saved recordings
award 2 base XP/minute, with up to 1 additional activity XP/minute. Effective
Curve 1 use trains Weaving, Curve 2 trains Channeling, and mapped changing incoming
CC values train Listening. Audible engines and sound slots earn their own
practice XP, sharing the active-track time budget. Preparation matters through
what is actually used in the recorded take. No new preparation-XP system is
introduced in this preview.

## Item history

JOURNAL always includes **ITEM LOG**. It shows the newest saved acquisitions
first, with the recording timestamp, source, quantity and grade. Multiple copies
of the same item from one expedition are grouped; mixed grades retain their
range. Salvage, opening camp leads and chapter gifts all appear. Starting gear
is explicitly undated. Older journal loot/grades and legacy camp-grant fields
are readable without rewriting their history. Missing old timestamps are not
replaced with the date a character was imported. Available journal history is
the source; an old save without its original journal cannot recover lost dates.

The log is read-only and works during recording. Reading it grants no XP,
re-rolls no salvage and changes no equipment. It stays with the character's
journal through save/export/import. Item descriptions still open with I; click
or scroll the item body to cycle gear directly.

## Connected chapter

The following core encounters now continue beyond the three opening routes.
An eligible five-minute accumulated recording interval can reveal at most one
chapter event per successfully saved take. Class affects branch preference and
the First Winding approach; other paths remain available. Skill/time access is
evaluated when the take settles, while physical item requirements use the
actual departure kit. No event grants extra character XP or consumes gear.

| Encounter | Access and approach |
| --- | --- |
| First Winding | 15 recorded minutes and any completed introductory route. Weaver mends the loose turn, Channeler guides warmth, Listener answers a pause. |
| Dry-Side Cabinet | First Winding understood; 20 minutes. Grants a missing Insulator Wrap once from the uncharged side. |
| Underbus Gardens | Crossing plus 15 Weaving XP, or after First Winding: carried Moss Cape / Root Token, or the patient 45-minute path. |
| Charged Ruins | Charged Contact or First Winding understood; Insulator Wrap must be carried as the wrap. 15 Channeling XP adds an observation, never replaces insulation. |
| Memory Orchard | Answering Hollow plus 15 Listening XP, or after First Winding: carried Echo Stone / Root Glass, or the patient 60-minute path. |
| Keeper With One Open Turn | First Winding plus two branch insights, or one branch insight with a carried Keeper Seal. The gap is left open for an answer. |
| Earlier Marks | A real return at least five recorded minutes after Open Turn. Preserves the patient route back. |
| Unlit Return | Open Turn plus 35 Listening XP, carried Echo Stone, or two recorded hours and Earlier Marks. Adds an annotation to the earlier First Winding entry. |
| Ceramic Rain | Charged Ruins understood; two hours; expedition in Oscillator Fields. Waxed Wrap must be carried. A sheltered visit supplies a missing wrap after ten further recorded minutes. Optional; does not block Open Turn. |

Ready discoveries take priority over repeated obstacles. New chapter hints are
shown once until the requirement can be met; old hints remain readable. New
notes invite a journal visit from World. Opening a chapter card acknowledges
that notice; blocked routes remain accessible, and the unlit return can make an
earlier winding worth reading again. The original result text is preserved
beside its new annotation.

These are prepared-expedition outcomes. The introductory Root choice remains
interactive; selecting multiple alternate approaches on later repeat visits and
a navigable known-path map remain future work. The chapter is finite authored
content, followed by a lead to another warmth. Numeric progression, exploration
and salvage continue without a completion screen. Host remains outside these
story gates. Preparation XP remains absent.

## Host - The Borrowed Presence

HOST exposes the existing fourth engine-practice counter. Audible external
instrument sources earn Host practice during saved recordings; merely selecting
a plugin, silent sources and ordinary insert effects do not earn Host practice.
No XP rates, telemetry, profile format or salvage rules change. Existing Host XP
is retained, including in character exports. The compact FREQ MOD button still
opens the full Frequency Modulation practice description.

Player-facing note:

> Beyond the familiar engines, another presence answers. You lend it a place in
> your circuitry and learn to keep hold of the returning thread. Its borrowed
> voice can reach where yours cannot. Each invitation carries a risk: something
> may begin listening from the other side.

This is possession-themed lore for now. There is no fourth calling, new story
gate, random penalty or special reward multiplier. Weaver, Channeler and Listener
remain the expedition choices. Preparation XP remains absent.

## World and character

- WORLD: open circuit-board terrain on the left, with region, recording time,
  XP, depth and explored-path progress alongside. The landscape stands alone,
  without traveller, creatures, companions or enemy HP. Ferrite Ruins are
  available immediately; Oscillator Fields unlock at
  two cumulative recorded hours and Folded Cathedral at eight. TRAVEL cycles
  available regions. Paths grow longer at later depths without a final
  completion screen. Progress settles when a recording is successfully saved.
- CHARACTER: separate CLASS and ENGINE PRACTICE captions distinguish the
  equipped class from the skill readers. Character level, Weaving (curve 1), Channeling (curve 2), Listening
  (mapped incoming CC), engine mastery and slot affinity. The calling button
  opens an explicit choice of Weaver, Channeler or Listener before departure. Each has a training affinity;
  all share the approved traveller appearance, character XP and loot rates.
  Click a discipline or Synth / Metallic / Freq Mod / Host to read its lore,
  practice and earned XP. Click TOOL, WRAP or RELIC to cycle directly through
  owned items in that slot; scrolling cycles in either direction. The small I
  target inside the right edge reads the equipped item description, without
  changing the item or opening an inventory menu. Cycling is disabled during
  recording, but information remains readable.
  The +number is the object's attunement grade. Duplicate finds stack; the strongest grade remains available.
- JOURNAL: saved expeditions, ITEM LOG, FINDINGS, XP breakdown, salvage and links to local take
  folders. Entries retain the calling, region and equipment power captured when
  recording began. Visiting a different project part during a take discovers its
  trace room once, without extra XP or salvage for repeated changes. A final
  SIGHTED line names the species encountered during new expeditions. Older
  entries retain their original encounter count and rewards.
- SETTINGS: background progression preference, plus SAVE, LOAD, EXPORT and
  IMPORT and READ INTRO. The landscape and portrait are static. The initial note
  appears on first deliberate idle entry and is saved per character.

Controls and text use Digitakt yellow. The traveller now uses the actual approved
copper-pack drawing rather than the simplified hand redraw: deep dark hood with
a yellow glint, moss scarf, full long coat, tiny boots, distinct backpack and
walking staff. A small 24-by-34 RGBA cache preserves that design in every calling,
on the character sheet only.
Training affinities and equipment statistics remain visible in CHARACTER.

Ferrite Ruins and Oscillator Fields have richer broken board surfaces, mossy
contacts and low ruin fragments around the existing landmarks. Broken ground
suggests paths into the ruins, while distant forms still fade toward black. The
ancient waveform structures remain stationary. Folded Cathedral retains its
broken-sanctuary composition. World draws only its cached 196-by-76 background
with nearest-neighbour scaling. The portrait is prepared separately on the UI
side; full-size preparation images are released.
The [lore and item ledger](COPPERWILD_LORE.md) contains the current art direction,
implemented objects and clearly marked future strata/items.

Standalone, VST3 and CLAP share the optional per-user RPG. Only explicit built-in
recorder takes earn progress; DAW playback, opening an editor and offline renders
do not. Ordinary editor-free plugin playback creates no RPG service.

## First narrative choice

After two cumulative recorded minutes, JOURNAL / 1 NEW opens A Path Under Roots
at its source expedition. Read the card, then choose Twig Blade, Moss Cape or
Root Token. LEAVE FOR LATER preserves it. Choices are unavailable during a take;
Record and Stop stay usable. A committed result is rereadable in that journal
entry and survives save/export/import. Clicks grant no extra XP or salvage.

This build implements the introduction, descriptions and first discovery. The
interconnected First Winding and later chapter map remains in
`COPPERWILD_NARRATIVE.md` as design work; equipment uses beyond this first event
are lore descriptions, not additional selectable actions yet.

Profiles now use schema 4, retaining a pre-migration backup. Older builds do not
understand schema 4; use the retained backup when reviewing an earlier release.

## Slow, ongoing rewards

Each recorded minute earns 2 character XP, including quiet passages. Capped
activity can add at most 50% more, for 3 XP/minute. Fractional XP carries across
takes. Each curve can earn up to 1 skill XP/minute; mapped incoming CC changes up
to 1; engines share a 1 XP/minute mastery budget; sound slots share 0.4 XP/minute.

Curve credit covers effective native parameters, filter slope, mono glide,
active insert FX parameters and enabled external curve CC output. Meaningful held
contributions count. Disabled, zero-depth, unmapped or fully clipped local routes
do not. Native destinations are checked against the active engine. Insert-FX
attribution uses values already read under the rack's existing try-lock, without
another plugin lock. External CC credit confirms configured transmission rather
than receipt by another instrument.

Incoming CC duplicates and unmapped messages earn no activity credit. The first
value establishes a baseline; subsequent meaningful mapped changes qualify.
Successful mapped insert/macro controls qualify too. Engine/slot activity uses a
low signal threshold and release grace, never volume or note density. Unused
silent slots receive no mastery. External-input-only takes still earn base XP.

The first four deterministic salvage finds arrive at 2, 5, 10 and 20 cumulative
recorded minutes. Later finds arrive every thirty minutes (50, 80, 110, ...).
The World view shows completed recorded time remaining until the next find.
Short recordings count together; there is no need for a single long audio file.
Level 2 costs 10 XP, or about five quiet minutes; subsequent advances cost 35,
60, 85 XP and so on. The first discipline rank takes 5 skill XP, with later ranks
progressively further apart. Existing XP is retained and displayed levels/ranks
may immediately rise. There are thirty authored objects; later finds gain
increasing attunement grades
and modest logarithmic equipment growth. Skill ranks keep rising and paths
grow longer over long play. Recording repeatedly gives no extra completion bonus or
salvage opportunities. Whole and split takes retain equivalent reward budgets.
Failed or zero-length takes receive no rewards. Activity is approximate at audio
block boundaries. No claim is made that the game has infinite authored content:
ongoing progression reuses encounters and objects at deeper levels.

## Character saves and portable files

The active character is saved automatically after each awarded take and settings
change. In SETTINGS:

- SAVE names the active scavenger and writes a named local snapshot.
- LOAD lists those snapshots and offers NEW SCAVENGER. Loading restores that
  snapshot's progress. Before activation, outgoing progress is saved locally and
  copied to a unique recovery file.
- EXPORT writes a portable `.copperwild.json` file containing identity, name,
  progression, skills, inventory, equipment and expedition ledger. Local recording
  folder paths and library paths are omitted.
- IMPORT validates a portable file, preserves outgoing progress, then activates
  its character. Imported journal entries have no local recording-folder links.

Saving/exporting completed progress is allowed during recording. Loading,
creating and importing characters wait until all active recordings and pending
completed rewards have settled, including recordings in other Companion
instances. Changing a calling or equipment during a take applies to the next
recording. Importing/loading an older snapshot intentionally restores its older
progress; recoveries retain the outgoing state. Do not edit saved JSON by hand.

## Persistence and performance

Data lives separately from projects and parts in
`%APPDATA%/DigitaktCompanion/Copperwild/`:

- `Profile.json`: current character and application preferences.
- `Characters/<character-UUID>.json`: named local snapshots.
- `Recoveries/<unique-UUID>.json`: outgoing snapshots before character activation.
- `Profile.backup.json`: previous valid active profile.
- `pending/`: take registrations used for award recovery.

Schema-1/2/3 profiles migrate to schema 4 with an original `Profile-v1.json`,
`Profile-v2.json` or `Profile-v3.json` backup. Identity, XP, equipment, journal UUIDs, completed depths,
encounter phase and previously unlocked regions remain. Partial salvage progress
is preserved proportionally. Pending older recordings retain their original XP and salvage rules. New takes
use the faster opening salvage intervals and slow later cadence. Existing salvage
carry is retained and can release opening finds on the next completed take for
characters with fewer than four finds. Unreadable files are preserved
before recovery. Unsupported future profile schemas are left untouched.

A take UUID and small activity summary live in `Recording.json`. `Adventure.json`
is a separate reward receipt, written by a low-priority worker after finalization.
Awarded UUIDs and XP commit in one atomic profile transaction, preventing duplicate
awards. A failed receipt/profile write never invalidates audio files; Copperwild
reports it and retries. A take interrupted before a complete manifest exists
cannot earn rewards. Interprocess locking protects profiles and character changes.
Take registration and character selection form one control-thread transaction.

New audio-thread work remains bounded, preallocated activity collection only
while an eligible take records. XP, encounters, salvage, JSON, file selection,
character libraries and profile locks run outside the audio callback. No new
collector heap allocations or locks are introduced. The view updates at 10 FPS
only while visible; the worker sleeps when idle. Open views request a background
refresh once per second for other instances' progress. The first take may wait
up to 250 ms for profile initialization on its control/UI thread. Registration
may briefly wait for the profile lock there; recording itself remains available
if game storage is unavailable.

`DTX_COPPERWILD_PROFILE` selects an absolute alternate profile folder. Tests use
isolated workspace folders, never the live profile. Automated checks cover exact
audio and MIDI identity, migration, persistence/recovery, concurrent instances,
portable saves, slow progression, encounter depth and UI rendering. Synthetic
timings are informational; sustained device/DAW recording and small buffers still
need validation on the actual setup. See [validation](VALIDATION.md).
