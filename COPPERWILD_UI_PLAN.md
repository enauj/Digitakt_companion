# Copperwild — where the narrative fits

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

## Current revision - preview 0.29

CLASS above the equipped class separates it from ENGINE PRACTICE above the four
skill readers. The practice and musical shortcuts remain in place. The item log
occupies the journal footer at x172..284; FINDINGS uses x58..168, leaving both
entry arrows and OPEN TAKE FOLDER available. Item log pages show two acquisitions,
including their original dates, grouped quantities, grade ranges and sources.
It shares the existing read-only paginated card. New chapter notes invite a
journal visit from World; reading acknowledges a notice without rewarding it.
The rune stays exclusive to REC. No preparation XP or global game popups.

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

## Current revision � 31 October 2026 / preview 0.27

The shared entrance below is superseded: the rune is visible and usable only on
REC. The application icon retains the Ferrite landmark. Musical editor REC
buttons return with the RPG closed. Slot and curve shortcuts remain slim.
The CHARACTER calling button now opens an explicit Weaver / Channeler / Listener
selector. One tool, one wrap and one relic are frozen on departure. The first
three item-dependent routes and helpful blocked notes are implemented; deeper
route browsing below remains proposed. See the game guide for current details.


Design proposal, 30 October 2026. Reviewed against preview **0.25** source and
its rendered WORLD, CHARACTER, JOURNAL and SETTINGS pages. Preview **0.26 implements** the musical shortcuts, shared rune/icon, reading
cards, inventory view and first discovery. Remaining route browsing and later
chapters below are still proposals. Content and progression are in
[the narrative draft](COPPERWILD_NARRATIVE.md); implemented behaviour remains in
[the game guide](COPPERWILD.md).

## 1. What the existing pages tell us

The recorder occupies the upper part of the screen. The RPG occupies only
**464 by 123 logical pixels** below it, including an 18-pixel navigation row.
The editor scales from 756 by 450 to 2016 by 1200; increasing the window does
not create more logical room for prose. Keep the current pixel font and palette.

The rune already toggles the adventure window in `PixelEditor`'s click handler.
Its control stays outside the RPG panel and remains reachable. Preview 0.26
removes the redundant BACK tab. The design discussion below records the layout
decisions; the opening status and game guide distinguish shipped features from later proposals.

| Existing page | What is there now | What would change |
| --- | --- | --- |
| WORLD | Static landscape left; region, recording time, XP, delve, explored-path bar and next find right; name and TRAVEL in footer | Keep the landscape and progress. When a discovery waits, replace the name's footer space with a JOURNAL action. TRAVEL can later open regions and known places. |
| CHARACTER | Portrait left; three equipment buttons centre; three discipline labels right; calling, engine and slot information below | Make disciplines and three engine skills clickable. Each equipment button opens its description beside an unlocked-item list; EQUIP remains explicit. |
| JOURNAL | Six compact result lines; previous/next and recording-folder buttons in footer | Keep the summary. Put FINDINGS in the unused middle of its footer. A finding opens a reading view and then a separate choice view. |
| SETTINGS | Background progress, save/load/export/import, active character | Keep these functions. Add a small READ INTRO action in the footer; no narrative editing or quest configuration. |

Current screenshots, for comparison:
[World](Previews/Legacy-0.25/World.png),
[Character](Previews/Legacy-0.25/Character.png),
[Journal](Previews/Legacy-0.25/Journal.png),
[Settings](Previews/Legacy-0.25/Settings.png).

## 2. Give each kind of information a predictable home

### Recording-window shortcuts — latest layout revision

Add four compact buttons across the **top of REC**, one per sound slot, and two
small bars across its **bottom**, opening Curve 1 and Curve 2. These belong to
the recording window outside the RPG panel, so they work with Copperwild open
or closed. Keep the four RPG tabs separate from these musical shortcuts.

Both shortcut rows should be visibly thinner than WORLD / CHARACTER / JOURNAL /
SETTINGS. The latest study reduces vertical padding to zero while retaining
12-pixel labels: about 14 pixels of visible height versus roughly 35-pixel RPG
tabs. Retain a clear focus outline and larger touch targets on coarse pointers.
In the native layout,
keep their existing 7-pixel glyphs inside roughly 13–14-pixel bars versus the
18-pixel RPG tabs. Use the whole bar as its hit target.

```text
8:MIX / REC
[ 1 / SYNTH ][ 2 / METALLIC ][ 3 / FREQ MOD ][ 4 / SYNTH ]
[ RECORD ]           [ FOLDER ]              [ INPUTS ]
             recording status / elapsed       [ rune ]

WORLD          CHARACTER          JOURNAL          SETTINGS
                 current RPG page

[ CURVE 1 / EDITOR > ]             [ CURVE 2 / EDITOR > ]
COMP MIX                      DT MIX                      REC
```

Slot labels show the actual assigned engine or hosted instrument. The example
row is illustrative, not a fixed one-engine-per-slot mapping. Clicking a slot
opens its primary engine controls; it does not change the assigned engine,
trigger a note, stop recording, or resolve a narrative choice. A hosted slot
opens its existing instrument/rack controls without loading another plugin.

Curve 1 and Curve 2 open their respective curve-design pages, not whichever
LFO or MIDI subpage was last selected. In the current architecture these are
tracks 5 and 6 (zero-based indices 4 and 5), page 0; sound slots are indices 0–3.
Use ordinary navigation on the UI thread and retain existing recording context.
The layout study provides RETURN TO REC to demonstrate a round trip. The native
placement of that return affordance should be settled with the editor pages;
do not cover their existing controls with the recording-window shortcut rows.

There is room above the recording buttons, but no unused bottom row in 0.25.
Reserve it explicitly rather than overlaying RPG buttons or meter information:

| Recorder coordinates | Proposed change |
| --- | --- |
| Slot row | x 8–472, y 40–54; four 114-pixel buttons, three 2-pixel gaps, final button 116 pixels |
| Record / Folder / Inputs | Preserve existing y 59–91 controls |
| Status group | Move large status text from y 113 to 98 and elapsed line from 132 to 117 |
| Rune | Replace the recorder-only doorway with the shared header rune described below; do not leave a second copy in the recorder status area |
| RPG panel | Move from y 145–268 to 133–256; retain its full 464-by-123 logical size |
| Closed-RPG recorder meters | Move the meter block and its footer caption up 14 pixels; the last caption then ends at y 253 |
| Curve bars | x 8–238 and 242–472, y 257–270; retain the existing 7-pixel font rather than scaling glyphs smaller |
| Mixer page tabs | Preserve y 271–294 |

These are proposed bounds, to render-check at the minimum size before shipping.
Verify recording errors and unavailable-input labels fit as well as READY.
Use full bar hit areas; check physical target size at minimum editor scaling.
Shortcuts must not hide pending story choices: returning to REC should retain
the RPG page, reader position and unresolved finding. No audio-thread work or
new story timer is needed.

### A shared rune and the application icon — implemented in 0.26

Use the same mark on REC, every sound-slot engine page, the curve editors,
DT FX / SEND pages and HOME. It opens Copperwild, not an engine selector or an
unrelated page. The revised shared mark is the **large broken yellow gateway
from the Ferrite Ruins landscape**, with its moss and cool dark structural face.

[CopperwildRune.svg](Design/CopperwildRune.svg) is the revised **app icon draft**.
It frames the actual landmark from the game's existing Ferrite Ruins artwork in
a 48-by-48 native-pixel square. The source PNG is embedded unchanged and clipped
by the viewport, preserving the approved ruin rather than redrawing it as a
different doorway. It replaces the earlier copper-door icon proposal. The design
preview uses this same source for shared entry buttons and home branding.
No executable icon or installed application has changed. Native export to
Windows icon sizes belongs to a later app build.

Clicking the rune on an engine, curve, SEND or HOME page remembers that origin
and opens the REC/Copperwild view. Clicking it again returns to the origin,
including the selected slot, curve and subpage. From REC itself it simply toggles
Copperwild open/closed. Preserve the story reader, equipped items, unresolved
choices and recording state separately from this temporary musical-page origin.

Keep the rune in the common header, outside the musical control body and RPG
panel. A possible native slot is x 448–472, y 8–32. The current header uses that
area for its page counter, so reflow the page counter and home beat display
before placing it there. Verify long titles, running bar counts, tempo and
transport icons rather than painting over existing text. Provide an accessible
name and tooltip: OPEN COPPERWILD / RETURN TO PREVIOUS PAGE as appropriate.

The design study shows captured existing engine, curve and SEND control areas
as navigation destinations. Those pictured knobs are not connected to the
Companion yet. Real control wiring, shortcut actions and the native app icon
remain deferred, as requested. The game source and build are unchanged.

### Inside the RPG

- **WORLD:** where I am and how the expedition is progressing.
- **CHARACTER:** who I am, what each discipline means, and what my objects do.
- **JOURNAL:** what happened, what I discovered, and what I can choose next.
- **SETTINGS:** character files and preferences.

Keep these four main tabs. Do not introduce a fifth quest/map/inventory tab for
the first narrative chapter. Use views inside the relevant page and return to
the place that opened them. Top-level tabs and the rune remain visible.

Opening an informational detail does not change calling, equipment or story
state. Reading, equipping and resolving a discovery are distinct actions.

## 3. WORLD — preserve the quiet landscape

The existing 196-by-76 landscape and information column remain. No traveller,
creature or quest marker is pasted onto it. No permanent list of objectives
replaces the scenery.

The existing character name at the lower left can temporarily become a button:

```text
WORLD          CHARACTER          JOURNAL          SETTINGS

[ static landscape ]   FERRITE RUINS
[                  ]   ROAMING / 4:32
[                  ]   LV 2 / XP 14.5 / DELVE 1
[                  ]   PATH / 18% EXPLORED
                       NEXT FIND / 1:20 REC
[ JOURNAL / 1 NEW ]                 [ TRAVEL > ]
```

The number counts unresolved findings once, not the number of times a take was
processed or the editor opened. Clicking opens JOURNAL at the oldest unresolved
finding's source entry, then its findings list. It does not auto-resolve anything.
When nothing waits, show the name as today.

Only the open RPG shows this invitation. The closed rune stays quiet: no badges,
flashing, automatic opening or sounds after recording. Successful Stop / Save
updates the current page without switching it to a story screen.

### TRAVEL and known places — a later slice

Replace blind region cycling with an in-page region list when sublocations ship.
Keep existing region requirements visible. Selecting a region offers its known
places; unrevealed story locations are not listed by name.

A known place can show **ANOTHER APPROACH**, **EXPLORED**, or a precise requirement
such as **NEEDS INSULATOR WRAP**. Opening a place reads its discovery or annotation.
It does not enter a charged interior merely because its title is selectable.

For the first chapter, region remains the expedition destination. Do not imply
that choosing a place targets the next recording until that destination state
is actually implemented and captured at take start. Keep the action labelled
**READ PLACE** or **REVISIT NOTE** until then.

## 4. CHARACTER — make disciplines and objects understandable

Preserve the current three-column arrangement. The approved portrait stays left,
equipment stays in the centre, and the discipline buttons stay right.

```text
[ portrait ]   [ TOOL / TWIG BLADE > ]   [ WEAVING 2 >   ]
[          ]   [ WRAP / MOSS CAPE > ]    [ CHANNELING 1 >]
[          ]   [ RELIC / ROOT TOKEN > ]  [ LISTENING 1 > ]
LV 2          slots / Hosted XP          GEAR +3
[ CALLING > ] [ SYNTH 2 > ][ METALLIC 1 > ][ FREQUENCY MODULATION 2 > ]
```

Use the full discipline names on these buttons. The little `>` and visible focus
outline make their reading action discoverable; do not require hover or a
long press. Existing numerical experience remains visible in the detail.

### The agreed discipline descriptions

**WEAVING — THE BROKEN CONNECTIONS**

> You begin noticing interrupted traces and learning to mend them. This might
> lead through Silt Between the Pins into the Underbus Gardens.

**CHANNELING — THE REMAINING WARMTH**

> You learn which structures still carry a current and where that warmth goes.
> This could uncover the Warm Contact and eventually the Ceramic Rain.

**LISTENING — THE THINGS THAT ANSWER**

> You distinguish echoes from responses. Familiar ruins reveal old messages,
> leading towards the Memory Orchard and the Unlit Return.

Use the established place names **Memory Orchard**, **Silt Between the Pins** and
**Underbus Gardens** consistently in the content catalogue. These are the earlier
descriptions requested again, rather than the expanded rewritten versions.

Clicking a discipline temporarily uses the full content area below the four tabs:

```text
THE THINGS THAT ANSWER

You distinguish echoes from responses. Familiar ruins reveal old
messages, leading towards the Memory Orchard and the Unlit Return.

RANK 2 / 8.0 XP
TRAINED BY APPLIED MIDI CC
[ KNOWN PATHS > ]                                  [ RETURN ]
```

RETURN restores CHARACTER and focus to LISTENING. Reading LISTENING does not
change the selected calling. The calling button remains a separate control.
KNOWN PATHS appears when route state is implemented; it opens a small list of
discovered leads relevant to that discipline, not the full unrevealed graph.

### Equipment detail and selection

Clicking TOOL now opens the selected tool's description and its unlocked-item
list together. The list stays on the right while different items are read.
Use the same arrangement for WRAP and RELIC. Remove the proposed intermediate
CHOOSE TOOL / CHOOSE WRAP / CHOOSE RELIC step.

```text
TWIG BLADE / TOOL / GRADE 1           UNLOCKED TOOLS

A little branch stiffened around    [ TWIG BLADE *  ]
a broken copper trace; a living     [ LOOM NEEDLE   ]
bud still clings to its tip.        [ COPPER PROBE  ]

USE / CLEAR A ROOT OPENING
[ EQUIPPED ] [ RETURN ]             [ < ] 1/1 [ > ]
```

The list shows only owned objects in that slot. Selecting a row previews its
description, current grade/power and one clear story use in the left pane. Mark
the equipped item with `*` and the previewed item with a focus/selection outline;
these are distinct states. **EQUIP** applies the previewed item. Show **EQUIPPED**
when it already matches. RETURN never changes equipment.

At native size the list has three rows per page with page controls beneath it.
Longer descriptions paginate within the left pane, independently of the list;
do not shrink the font or move the inventory to another page. Preserve current
numeric power until the narrative effects ship. List examples above illustrate
a character that owns those tools; the real UI must derive rows from inventory.

The item sheet explains a possible use; it does not offer a context-free USE
button. Actual actions belong to a discovered place in JOURNAL. A short line
such as **USED AT KNOWN ROOT PATHS** can link to an already discovered relevant
finding later. When not yet found, **OPPORTUNITIES ARE DISCOVERED ON EXPEDITIONS**
explains the connection without spoiling a location.

### The three engine skills

Keep the engine skills visible on CHARACTER in the existing lower strip:
**Synth**, **Metallic**, and **Frequency Modulation**. Each button shows rank and
opens a description with raw XP and what trains it. Full Frequency Modulation
fits a wider third button; do not call it FM4 OP in the RPG.

The existing Weaving / Channeling / Listening descriptions stay as agreed above.
Engine practice is a second kind of experience, not a replacement or a class
choice. Source it from the already-recorded engine counters. The slot-affinity
line remains above the engine buttons, with Hosted experience retained there.

| Engine | Lore title | Meaning |
| --- | --- | --- |
| Synth | THE LIVING CIRCUIT | Guide the organic synthesized overgrowth: coax roots, tend shoots, and recognise living repairs to broken circuitry. |
| Metallic | THE MEMORY OF METAL | Read the resonance of plates, coils and hollow structures; understand mechanisms through the vibration they retain. |
| Frequency Modulation | THE INTERTWINED CURRENTS | Understand how one current changes another; interpret coupled signals and crossings. |

Full player-facing paragraphs are in the narrative draft. Engine uses add future
approaches to existing sites; they do not change the current site requirements
in this design revision. The Insulator Wrap remains necessary for charged ruins.

## 5. JOURNAL — keep the summary, give a discovery enough room

The current journal already fills its content area. Its final SIGHTED line is
just above the bottom controls. Adding narrative prose beneath it will not fit.

There is usable space between the previous/next buttons and OPEN TAKE FOLDER:

```text
EXPEDITION 3 / 3                    date and time
FERRITE RUINS / WEAVING / +8.0 XP
WEAVE +2.0  CHANNEL +0.0  LISTEN +0.0
ENCOUNTERS 1 / MOSS DIODE
TRACE ROOMS +1 / 240 RECORDED SEC
SIGHTED / COPPER CRAWLER / COIL WISP
[ < ][ > ]   [ FINDINGS / 1 ]       [ OPEN TAKE FOLDER ]
```

FINDINGS opens a list for the selected entry. If a long take yielded several,
show three per page with plain state labels: **NEW**, **LATER**, **RESOLVED**.
Selecting one opens its text. Keep a route to all pending findings from WORLD,
including findings attached to older entries. Do not lose them when selecting
a newer expedition.

The introduction is a personal note, not a fake expedition with XP or a recording
folder. SETTINGS > READ INTRO always opens it. The findings browser may expose
it under **PERSONAL NOTES** later, sharing the same reader and saved intro state.
An empty journal can offer READ INTRO without inventing an expedition.

### Reading a discovery

```text
A PATH UNDER ROOTS                                  1 / 1

Roots have filled a gap between two broken contacts. Beneath them,
a thin copper line catches the light. Something has passed this
way without leaving the ground disturbed.

[ LEAVE FOR LATER ]                      [ CHOOSE AN APPROACH > ]
```

This is a view inside JOURNAL. The story occupies the same space as the summary,
with a solid background; it does not cover the recorder above. Reading first,
then choosing, makes the text and the action labels legible at the existing size.
Pagination appears only when the actual text needs it.

### Choosing an approach

```text
A PATH UNDER ROOTS / CHOOSE AN APPROACH

[ CLEAR ROOTS / TWIG BLADE                         OWNED ]
[ SETTLE AMONG GROWTH / MOSS CAPE                   OWNED ]
[ FOLLOW A ROOT / ROOT TOKEN                      OWNED ]

[ < READ ]                                [ LEAVE FOR LATER ]
```

The story text stays accessible through READ. Each action names the object or
discipline being used. An unavailable action states its precise requirement.
If more than three approaches exist, page the actions with MORE APPROACHES; do
not reduce the font or force a fourth row into this panel.

After a deliberate click, the worker validates and saves the choice. While it
is saving, prevent repeated submission. On success, show the result paragraph
and **RETURN TO ENTRY**. A failed save keeps the discovery unresolved and the
same approach available. Never show success before it has been committed.

### Equipment gates and deferred decisions

At the charged threshold, show the atmosphere in the reading view and then:

```text
THE CHARGED RUINS / CHOOSE AN APPROACH

[ ENTER / INSULATOR WRAP              NEEDS INSULATOR WRAP ]
[ MARK THE THRESHOLD                                     > ]

[ < READ ]                                [ LEAVE FOR LATER ]
```

MARK THE THRESHOLD is a safe note, not entry. It preserves the interior option.
If the cabinet route is known, the result can say **A WRAP WAITS IN THE DRY-SIDE
CABINET**, with READ THAT NOTE. New owned equipment becomes usable when the
finding is reopened; no need to replay or re-record the original take.

While any take for this character is active, descriptions and saved results
remain readable. Story mutations are unavailable with **AVAILABLE AFTER THIS
TAKE**. Record/Stop stays usable. If recording begins while a card is open, keep
the reader visible and switch its choice controls to this state immediately.

## 6. SETTINGS and first entry

Keep background progression and character storage where they are. Use the footer
for **READ INTRO**, replacing the generic LOCAL SAVES / PORTABLE CHARACTER FILES
caption rather than covering it with another button. The active character line
remains above it. Save, load, export and import retain their existing purposes.

The first introduction uses the same reader, opened from deliberate idle entry
into the RPG. FOLLOW THE TRACE returns to WORLD. Later READ INTRO opens it as an
already-read note and returns to SETTINGS. The introduction's completion is
separate from completing any expedition or choosing a story path.

## 7. Actual space budget for implementation

All coordinates here are local to `AdventureView`, before editor scaling. They
are proposed bounds to prototype, not a claim that a native build was verified.

| Area | Proposed bounds | Capacity / reason |
| --- | --- | --- |
| Four top tabs | y 0–18; three widths 114, last width 116; 2-pixel gaps | Exactly fills 464 pixels after removing BACK |
| Detail title | x 8, y 25; width 448 | About 74 characters at existing 6-pixel advance; use shorter titles if page indicator is present |
| Reader body | x 8, y 40; width 448; four baselines at 40, 51, 62, 73 | Four lines of the existing 5-by-7 font; wrap by characters/words, not a larger-window assumption |
| Optional context | y 84 | A short practice, requirement or result-status line; paginate if content needs more |
| Detail footer | x 8–456, y 99–117 | Two actions, or three compact actions when paginating |
| Choice rows | x 8–456; y 36, 57, 78; height 18 | Three clear actions; footer starts at 99 |
| Character skill hit areas | x 338–464; y 26, 43, 60; height 15 | Existing right column; portrait and centre equipment remain |
| Character engine buttons | y 104–121; Synth x 108–186, Metallic x 190–280, Frequency Modulation x 284–464 | Reuses raw-engine footer strip; calling remains on the left; slot/Hosted line ends above it |
| Item description | x 8–280; title y 25; body at 40, 51, 62, 73; use line y 84 | About 45 characters per prose line; paginate long copy within this pane |
| Unlocked-slot list | x 292–456; title y 25; rows y 40, 57, 74, height 15 | Three selectable owned items, list paging at y 99–117 |
| Item actions | x 8–280, y 99–117 | EQUIP / EQUIPPED and RETURN; no CHOOSE button |
| World pending action | x 0–196; y 100–118 | Reuses name footer space; TRAVEL remains x 280–464 |
| Journal FINDINGS | x 58–284; y 99–117 | Uses the actual gap before recording-folder control |

Status messages must not use the existing black overlay at y 105 if that would
hide a card footer. Reserve the optional context line for local save/availability
status, or replace the body with a readable error state that retains navigation.

At the minimum editor size, the reader must fit without smaller glyphs. Measure
real wrapping and action-label lengths in the native renderer. A browser layout
study can explain navigation but cannot certify native font fit. A fourth body
line ends at y 79, leaving the optional context and footer clear.

Keyboard: Tab reaches reading/action controls; Enter/Space activates the focused
button. Escape closes a detail to its owner page first, then closes the RPG from
the main page. The rune closes the RPG from any subview. Restore focus when
returning. A top-level tab dismisses the subview without resolving a choice.

## 8. Implement as page-local state, not extra windows

Keep the four existing pages. Add a bounded content-view state for summary,
discipline detail, engine detail, combined item detail/inventory, findings list, reader,
choice list and saved result. Store the owning page, selected entry/discovery,
text/action page and invoking control for return focus.

The rune close and ordinary page navigation must leave pending discoveries intact.
Do not model hiding a panel as acknowledging the intro or completing a choice.
The underlying `Service` owns durable narrative state and publishes snapshots;
view state only controls what is being read. No new timers are needed for story
logic. Keep background art caches and the portrait unchanged.

Implementation order (steps 0-3 shipped in preview 0.26):

0. **Recording navigation:** add the four slot shortcuts and two curve bars in
   `PixelEditor`, apply the recorder layout reservation above, and check an
   active recording survives every navigation round trip with unchanged audio
   and MIDI. Share the rune across musical pages and home with origin restoration;
   wire the shared icon into the application build. These controls are separate
   from narrative implementation and are now wired to the actual app pages.
1. **Descriptions and navigation:** remove BACK, retain the already-working rune
   toggle, add a reusable wrapped reader and skill hit targets. Restore the agreed
   copy and add engine-skill descriptions from existing counters.
2. **Equipment understanding:** add the combined description/unlocked-item view
   with explicit EQUIP; show proposed uses only once those uses are implemented, or
   clearly label them as preview text in a development build.
3. **One discovery end to end:** implement worker-side pending/resolved state,
   migration and idempotent choices for A Path Under Roots. Add journal FINDINGS,
   reader, three actions, result and WORLD invitation. Verify deferral and active
   recording behaviour before adding more story nodes.
4. **First chapter and route readability:** add the three introductory approaches,
   First Winding and known-path lists, then cabinet and strict wrap gate.
5. **Branching returns:** add interconnected later sites and annotations after
   the small panel and persistence flow have been exercised with real use.

When implementing, transcribe the UI plan and narrative catalogue together;
do not announce item actions that the worker cannot yet resolve. The current
game version and source are unchanged by this design review.
