# Copperwild — narrative paths, expedition choices and player messages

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

## Preview 0.29 - connected chapter and acquisition history (1 November 2026)

Implemented core milestones now continue from the existing Broken Crossing,
Charged Contact and Answering Hollow through First Winding, Dry-Side Cabinet,
Underbus Gardens, Charged Ruins, Memory Orchard and the Keeper With One Open Turn.
Earlier Marks supports a patient Unlit Return; that return annotates the original
winding entry without replacing its first account. Ceramic Rain remains optional
and belongs to an expedition in Oscillator Fields, with a carried Waxed Wrap.
A sheltered cache offers missing waxed cloth after ten further recorded minutes.

The three equipped classes remain Weaver, Channeler and Listener. Host stays an
engine practice, outside the story gates. Preparation XP is not introduced.
A saved expedition chooses its approach from the class, carried kit and earned
skills/time. Optional repeat-approach choices and known-path browsing in the
draft below remain future work. No story click grants XP or duplicates salvage.

New notes invite a journal visit from World. JOURNAL / ITEM LOG retains when an
item was found, why, how many copies and their grades. It includes chapter gifts
and opening camp leads, not just random salvage. Historical journal dates remain
historical; starting gear is explicitly undated.

**Message quiet_return - THE EARLIER MARKS**

> You return along the keeper's outward path and notice your earlier marks from
> the far side. The silence has a shape you recognise. You leave another small
> mark without closing the gap. These are ways back, rather than a road that ends.

The old introductory IDs are retained for character compatibility: charged_contact
supplies the warmth insight; answering_hollow supplies the response insight.
The Warm Contact / Copper Probe alternatives below are still authored proposals,
not an additional shipped introductory node. Core chapter messages use the
approved prose below, with the exact runtime transcription in AdventureStory.cpp.
A little warmth beyond the first winding is a lead to later chapters, not a
claim that an infinite supply of authored scenes already exists.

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

## Preview 0.27 implementation note

The RPG entrance is now exclusive to REC. Calling selection explicitly offers
Weaver, Channeler and Listener. Departure freezes one tool, one wrap and one
relic. The first playable return encounters are The Broken Crossing (Loom Needle),
The Charged Contact (Insulator Wrap) and The Answering Hollow (Echo Stone).
They open after A Path Under Roots, using two accumulated recording minutes per
calling and attempt. Blocked notes name the missing equipped item; the opening
lead supplies it at camp if needed. A new expedition must carry it. These three
opening routes are nonexclusive; later chapter nodes below remain drafts.
Item names retain existing stable IDs: Echo Stone and Loom Needle, rather than
introducing duplicate Echo Orb or Copper Needle items. Preparation without a
recorded take still earns no XP.


Design draft, updated 31 October 2026. **Partially implemented in preview 0.26.** This document
extends [the lore ledger](COPPERWILD_LORE.md). It proposes content and a later
implementation sequence. Preview 0.26 implements the introduction, skill/engine
descriptions, item-reading layout and A Path Under Roots. The remaining eleven
sites, repeat approaches and story item grants remain design proposals. Current
XP rates and salvage rules are retained.

[UI placement and interaction plan](COPPERWILD_UI_PLAN.md): reviewed against the
actual preview 0.25 pages. This defines where descriptions, equipment details,
discoveries and choices would fit before changing the game.

## 1. The experience we are building

A recording opens a path through an old, overgrown machine. Returning brings
impressions, salvage and sometimes a situation worth considering. The traveller
gathers, mends and listens. Understanding a familiar place is an achievement.

The Coilkeeper holds paths together. In the first chapter, the player discovers
that one winding is protecting a single reed. Helping that reed establishes a
relationship which later paths can revisit from different perspectives.

Weaving, Channeling and Listening are practices anyone can develop. Their paths
interconnect; choosing a calling does not lock the other stories. Skills change
what the traveller notices and can do. Tools, wraps, relics and patient exploration
provide additional approaches. Some physical passages have explicit equipment
requirements: entering a charged ruin requires the **Insulator Wrap**.

The world remains a static landscape with expedition progress. The traveller
portrait lives on CHARACTER. Creatures and keepers appear in writing, without
a live fight display. Recording controls always remain available.

## 2. Entry, descriptions and returning from a take

### The rune and the first-entry card

The rune toggles the RPG open and closed. Remove the separate BACK button in a
future UI pass; Escape and navigating away still close it. Opening the RPG must
never start or stop recording.

Show this card once per character, on deliberate first entry. Never open the RPG
or a card over the ordinary recorder automatically. If a take is running, defer
the first-entry card until idle. The introduction remains readable in the journal.

**Message `intro.copperwild` — THE COPPERWILD**

> Copper roads disappear beneath the moss. Beyond the broken contacts, old
> windings still hold their shape.
>
> You have a patched coat, a small tool, and room in your pack.
>
> Somewhere below, the Coilkeeper is tending a path.

Button: **FOLLOW THE TRACE**. Closing the rune leaves the introduction available
for next time; acknowledging it records that this character has read it.

### Clickable disciplines on CHARACTER

Click the skill label to read its description. Keep this separate from selecting
a calling: reading LISTENING must not silently change the character's affinity.
Descriptions are always available, even before any skill XP is earned.

| Message ID / title | Player-facing description |
| --- | --- |
| `discipline.weaving` — THE BROKEN CONNECTIONS | You begin noticing interrupted traces and learning to mend them. This might lead through Silt Between the Pins into the Underbus Gardens. |
| `discipline.channeling` — THE REMAINING WARMTH | You learn which structures still carry a current and where that warmth goes. This could uncover the Warm Contact and eventually the Ceramic Rain. |
| `discipline.listening` — THE THINGS THAT ANSWER | You distinguish echoes from responses. Familiar ruins reveal old messages, leading towards the Memory Orchard and the Unlit Return. |

Below the prose, show a short practical line outside the fiction: **TRAINED BY
CURVE 1**, **TRAINED BY CURVE 2**, or **TRAINED BY APPLIED MIDI CC**. Use existing
earned skill XP, not a new requirement to click or edit a curve a certain way.

### Engine practices — draft descriptions and uses

Weaving, Channeling and Listening describe how the traveller works. Engine
practice describes what they become familiar with: living growth, old metal,
and currents that change one another. These are independent, developing skills;
they do not replace the three disciplines or create exclusive classes.

Use **Synth**, **Metallic**, and **Frequency Modulation** as the player-facing
names. Frequency Modulation replaces FM / FM4 OP in RPG copy only; no synth
engine, parameter name, engine ordinal or saved experience is changed here.

| Message ID / engine practice | Player-facing description | Possible narrative use — draft |
| --- | --- | --- |
| `engine.synth` — THE LIVING CIRCUIT | You learn to guide the synthesized overgrowth, coaxing roots along broken traces and tending shoots around old contacts. Living paths begin to open where the circuitry has fallen apart. | Guide a root towards a crossing; tend growth in the Underbus Gardens; recognise where living repairs have replaced old traces. |
| `engine.metallic` — THE MEMORY OF METAL | You learn how old metal holds a vibration. Sleeping plates, hollow towers and weathered coils begin to reveal which parts of the machine still belong together. | Read a hollow passage through a plate; loosen a sleeping mechanism; recognise the resonance of a keeper's winding. |
| `engine.frequency_modulation` — THE INTERTWINED CURRENTS | You learn how one current changes the shape of another. Following their crossings, you find paths through structures that seem still until something answers beside them. | Interpret coupled currents; understand an interrupted signal crossing; recognise how a distant winding answers the keeper. |

Practical lines: **TRAINED BY RECORDED SYNTH USE**, **TRAINED BY RECORDED METALLIC
USE**, and **TRAINED BY RECORDED FREQUENCY MODULATION USE**. The existing shared
engine-mastery XP budget remains: using several engines divides that budget;
it does not multiply total XP. Use the current `engines[0..2]` counters and rank
formula, with full raw XP in the detail view. Keep hosted-instrument experience
(`engines[3]`) visible separately as Hosted; do not discard it or rename its data.

For a later content pass, engine practice can supply additional approaches to
existing sites. These uses are not new prerequisites in the current twelve-site
draft yet. Preserve item identity: Synth guides growth while a Twig Blade makes
a careful opening; Metallic can locate charge, but entering charged ruins still
requires the Insulator Wrap. Frequency Modulation does not replace Channeling:
the former concerns relationships between currents, the latter their passage
and remaining warmth. No engine practice requires a particular loudness, tempo,
genre, or a live visualization. All effects belong to the RPG, never the audio.

### Item-reading interaction — revised design

Click TOOL, WRAP or RELIC to open one view with the selected object's description
on the left and the already-unlocked items for that slot on the right. There is
no intermediate CHOOSE TOOL / WRAP / RELIC button. Selecting a list row previews
its lore, current grade/power and story use. EQUIP is an explicit action; reading
another object does not silently change the loadout. Apply the same layout to all
three slots. Lists are paged within the small native panel when needed.

### A successful expedition

1. Finalize the recording and award its existing XP, salvage and journal entry.
2. On the game worker, evaluate narrative discoveries from completed progress.
3. Attach an eligible discovery to the journal entry. Keep recording usable.
4. When the player reviews the entry, show its card and available choices.
5. Save the choice and its result; make that result readable again.

Every successful take has a journal result. A new discovery or an unresolved
site can offer meaningful item choices. A quiet return can simply say:

**Message `return.quiet` — A QUIET RETURN**

> The route is familiar today. You find your old footprints beside the contacts.
> Something small has begun to grow in one of them.

Actions: **REVISIT A KNOWN PLACE** if one is available, or **CLOSE JOURNAL**.
Quiet takes retain their full ordinary rewards. Do not generate a new story
reward merely because another take ended.

For discovery cards, always allow **LEAVE FOR LATER**. This preserves the card
and all options; it is not a choice outcome. No expiry, energy cost, failed
recording penalty, or requirement to answer before recording again.

## 3. What the three equipment slots mean

The existing item names and stable save IDs remain. The following uses are new
narrative proposals, not effects already present in the compiled game.

| Slot | Role | First concrete uses |
| --- | --- | --- |
| **Tool** | How you change or investigate a place | Twig Blade clears a careful opening in roots. Loom Needle mends a crossing. Copper Probe locates a warm connection. |
| **Wrap** | Where you can stay and how you approach it | Moss Cape lets you settle among living growth. Waxed Wrap shelters you beneath Ceramic Rain. Insulator Wrap permits entry into charged ruins. |
| **Relic** | What the world reveals, recognises or remembers | Echo Stone holds a response for comparison. Root Token lets you follow living routes. Keeper Seal lets a winding recognise an earlier kindness. |

Starter objects remain useful at later depths. Higher numeric power does not
replace an object's particular story use. No item durability or consumable
charges are proposed for this first narrative layer.

One-time story grants add an existing item at grade 1 only if it is not already
owned. Preserve an owned item's count and higher grade. Record the grant as
resolved either way, and never auto-equip the item. Reopening a result cannot
grant it again. This applies to the Loom Needle, Insulator Wrap and Waxed Wrap.

### Ownership, equipment and the pack

For the first implementation, all owned objects are available from the pack
when reviewing a discovery. Three equipped objects retain their current passive
power role. A story action can take a different owned tool from the pack or put
on an owned wrap at a sheltered threshold; it need not have been equipped when
Record was pressed. Items earned on that expedition are available too.

This avoids a situation where a player must re-record because the right item
was in inventory rather than the active slot. Item choices do not retroactively
change that take's XP or equipment-power calculation. They are persistent
actions at a discovered place, written into the return log.

### Initial item affordances

| Existing item / save ID | Action | Persistent consequence | Limit |
| --- | --- | --- | --- |
| Twig Blade / `twigblade` | Clear a narrow root opening | Exposes a copper trace; later reveals living side routes | Roots remain alive; no general ability to cut charged barriers |
| Moss Cape / `mosscoat` | Settle among the growth | Reveals root movement, small inhabitants and quieter approaches | Does not insulate against charge or replace protective rain cloth |
| Root Token / `seedcharm` | Follow the route of a root | Reveals a living approach to the First Winding or orchard | Reveals a route, rather than opening every sealed door |
| Loom Needle / `needle` | Stitch a crossing or bind loose insulation | Opens a maintained route and adds a repair note | Cannot make a live conductor safe to touch |
| Copper Probe / `copperblade` | Trace warmth beneath a contact | Reveals the Warm Contact and a current's destination | Locates charge; does not protect the traveller from it |
| Insulator Wrap / `insulator` | Enter a charged passage | Opens the interior of the charged ruins | Ownership is mandatory for this passage; skill alone cannot substitute |
| Waxed Wrap / `barkmail` | Remain beneath falling ceramic dust | Opens the sheltered exploration of Ceramic Rain | First hints can be seen from a dry shelter without the wrap |
| Echo Stone / `echostone` | Preserve a response | Reveals an echo comparison and an orchard approach | No Listening XP is granted simply for clicking it |
| Root Glass / `rootglass` | Look beneath established growth | Reveals a buried branch of a known route | Adds a different view; does not replace the Root Token's relationship |
| Keeper Seal / `keeperseal` | Present an earlier permission | Opens a recognised approach to the Open Turn | Another approach remains possible without the seal |

## 4. Progression and access rules

These are provisional content thresholds to tune after the first chapter is
playable. They are not changes to current XP rates or the 2-hour / 8-hour region
unlocks. Narrative sites begin as sublocations using existing region artwork.
Finding a sublocation does not unlock a later background region early.

| Tier | Proposed milestone | Purpose |
| --- | --- | --- |
| First trace | 2 cumulative recorded minutes | A starter-item choice soon after the first salvage opportunity |
| First approaches | 5 skill XP, a relevant item, or a patient route at 10–12 recorded minutes | Introduce each discipline without a permanent class choice |
| First Winding | 15 recorded minutes and any one approach understood | A satisfying early chapter; optional parallel approaches remain open |
| Branches | 15 skill XP, relevant items, or a longer alternative approach | Deepen the chosen practice; keep shared story reachable |
| Crossroads | Two branch insights, or one insight plus a relevant relic | Let paths meet in different combinations |
| Later returns | Further practice and discoveries | New annotations, keeper encounters and sites over accumulated hours |

Skill XP means the existing discipline counters, not character XP or selected
calling. The existing rank thresholds make 5 XP rank 2 and 15 XP rank 3.

Use accumulated accepted recording time and durable discoveries. Splitting a
take must not accelerate eligibility. Proposed spacing: introduction at will,
first discovery from 2 minutes, first approaches from 5 minutes, then no more
than one newly offered authored discovery per additional 5 recorded minutes.
Store excess eligible discoveries in a deterministic queue; a long take may
earn several. Reviewing them never requires another recording. Tuning this
spacing remains part of the narrative prototype.

Thresholds determine eligibility, not a guaranteed offer on that exact minute;
the discovery spacing can defer a newly eligible card. Prerequisites must be
resolved before dependent cards are offered, even when time credit is abundant.

The Insulator Wrap is a **hard physical gate**, with a reliable acquisition
route. All other alternatives below are explicitly listed; do not silently let
generic skill bypass that gate. No core chapter may depend solely on random loot.

## 5. Interconnected site map

Solid arrows in the diagram are routes or prerequisites, not an obligation to
complete every branch. Exact conditions are in the table below.

```mermaid
flowchart TD
    A[First Trace] --> W[Broken Crossing · Weaving]
    A --> C[Warm Contact · Channeling]
    A --> L[Things That Answer · Listening]
    W --> K[First Winding · any one approach]
    C --> K
    L --> K
    W --> G[Underbus Gardens]
    L --> O[Memory Orchard]
    K --> S[Dry-Side Cabinet · guaranteed insulation]
    C --> R[Charged Ruins · Insulator Wrap required]
    S --> R
    G --> T[Keeper With One Open Turn]
    R --> T
    O --> T
    R --> P[Ceramic Rain · later region]
    T --> U[Unlit Return]
    O --> U
    U -. new understanding .-> K
    U -. new understanding .-> G
```

| Site ID | Place | Eligibility / approaches | What remains afterwards |
| --- | --- | --- | --- |
| `first_trace` | A Path Under Roots | 2 recorded minutes; any starter-item approach | `trace_noticed`; opens all three introductory paths |
| `broken_crossing` | The Broken Crossing | `trace_noticed`; Weaving 5 **or** Loom Needle **or** 12 recorded minutes for the dry-bank approach | `crossing_known`; opens garden approach; one guaranteed Loom Needle |
| `warm_contact` | The Warm Contact | `trace_noticed`; Channeling 5 **or** Copper Probe **or** 10 recorded minutes for patient observation | `warmth_followed`; opens charged-ruin approach |
| `things_answer` | The Things That Answer | `trace_noticed`; Listening 5 **or** Echo Stone **or** 10 recorded minutes for a quiet return | `reply_heard`; opens orchard approach |
| `first_winding` | The First Winding | 15 recorded minutes; any of `crossing_known`, `warmth_followed`, `reply_heard` | `reed_sheltered`; opens deeper returns and the cabinet route |
| `dry_cabinet` | The Dry-Side Cabinet | `reed_sheltered`; 20 recorded minutes; always reachable from the uncharged side | One guaranteed Insulator Wrap; removes reliance on random drops |
| `underbus_gardens` | The Underbus Gardens | `crossing_known` and Weaving 15 **or**, after `reed_sheltered`, Moss Cape / Root Token / 45 recorded minutes | `root_route_known`; one Open Turn insight |
| `charged_ruins` | The Charged Ruins | `warmth_followed` **or** `reed_sheltered`; **must own Insulator Wrap** | `current_route_known`; one Open Turn insight |
| `memory_orchard` | The Memory Orchard | `reply_heard` and Listening 15 **or**, after `reed_sheltered`, Echo Stone / Root Glass / 60 recorded minutes | `memory_route_known`; one Open Turn insight |
| `open_turn` | The Keeper With One Open Turn | `reed_sheltered` **and** (any two branch insights **or** one branch insight plus Keeper Seal) | `open_turn_understood`; a shared chapter reached through different combinations |
| `ceramic_rain` | The Ceramic Rain | `current_route_known`; Oscillator Fields already unlocked; Waxed Wrap to leave the dry shelter | `rain_route_known`; later branch, not required for Open Turn |
| `unlit_return` | The Unlit Return | `open_turn_understood`; Listening 35 **or** Echo Stone **or** 120 recorded minutes plus any one optional return visit | `return_recognised`; earlier journal annotations and future winding leads |

Parentheses matter: the item/time alternatives for Gardens and Orchard require
`reed_sheltered`; their early skill routes require their introductory insight.
Open Turn always requires `reed_sheltered`, including its Keeper Seal approach.
For the less obvious conditions, the intended grouping is:

```text
underbus_gardens = (crossing_known AND Weaving >= 15)
                  OR (reed_sheltered AND (Moss Cape OR Root Token OR minutes >= 45))
memory_orchard   = (reply_heard AND Listening >= 15)
                  OR (reed_sheltered AND (Echo Stone OR Root Glass OR minutes >= 60))
charged_ruins    = (warmth_followed OR reed_sheltered) AND Insulator Wrap
open_turn       = reed_sheltered AND (branchInsightCount >= 2
                  OR (branchInsightCount >= 1 AND Keeper Seal))
unlit_return    = open_turn_understood AND (Listening >= 35 OR Echo Stone
                  OR (minutes >= 120 AND optionalReturnVisit))
```

Item names in this notation mean ownership. Minutes mean total accepted recorded
minutes. Branch insight count includes only `root_route_known`,
`current_route_known` and `memory_route_known`. Ceramic Rain also retains the
existing region-unlock requirement, regardless of skill or equipment.

An optional return visit means applying a different approach at a known site or
reading its newly eligible annotation, after earning another 5 recorded minutes.
It is offered and recorded once, never earned by repeatedly reopening a card.

## 6. First chapter — complete card and choice drafts

The text below is the player-facing first pass. Conditions and effects are
authoring notes outside the fiction. A site remembers every learned approach.
An initial choice determines the current paragraph; later visits can reveal
the others. No starter choice permanently destroys another route.

### `first_trace` — A PATH UNDER ROOTS

> Roots have filled a gap between two broken contacts. Beneath them, a thin
> copper line catches the light. Something has passed this way without leaving
> the ground disturbed.

| Choice label | Requires | Result text |
| --- | --- | --- |
| CLEAR ROOTS · TWIG BLADE | Twig Blade | You lift a few roots and trim a narrow opening. The copper line continues beneath them. You leave the living ends in the damp soil. |
| SETTLE · MOSS CAPE | Moss Cape | You settle beside the contacts. In time, the moss resumes its small movements. A root bends towards a gap you had mistaken for a shadow. |
| FOLLOW A ROOT · ROOT TOKEN | Root Token | The root through your token leans towards the buried line. You follow the living curve until the ground opens beneath a fallen contact. |

All three set `trace_noticed`. Distinct optional memories:
`trace_trimmed`, `trace_waited`, `trace_followed`. No extra XP, salvage roll or
item consumption. All three starter items are already owned in a fresh game.

### `broken_crossing` — THE BROKEN CROSSING

> A narrow crossing hangs between two boards. Its last thread is holding, but
> the far end has come loose. In the mud below, a little spool has stopped turning.

| Choice label | Requires | Result text |
| --- | --- | --- |
| STITCH · LOOM NEEDLE | Loom Needle | You pass the needle through the old loops. Each stitch leaves the break visible. The crossing holds when you step back. |
| JOIN THE THREAD | Weaving 5 | You follow the surviving thread and bind its loose end. Under the last knot, you find a small needle worn smooth by another hand. |
| FOLLOW THE DRY BANK | 12 recorded minutes | Beyond the broken span, the bank narrows into a passable ledge. A needle lies beside an old repair. You carry it back to the crossing. |

All approaches set `crossing_known`. Stitching/joining also sets
`crossing_mended`; the dry-bank approach leaves the repair available for a later
visit. Grant one Loom Needle on first resolution if not already owned. Finding
it through the patient route never requires first owning it.

### `warm_contact` — THE WARM CONTACT

> One contact is warm beneath the silt. A small green shoot has bent towards it.
> The warmth arrives in slow intervals, from somewhere beyond the broken wall.

| Choice label | Requires | Result text |
| --- | --- | --- |
| TRACE WARMTH · COPPER PROBE | Copper Probe | The probe finds a line beneath the floor. It leads towards a dark opening where the dust never settles. |
| FOLLOW THE CURRENT | Channeling 5 | You recognise the interval between each arrival of warmth. Following that interval, you find an old passage beside the wall. |
| KEEP WATCH | 10 recorded minutes | You mark the warm places and return when they have cooled. One remains warm. Beyond it, a passage turns out of sight. |

All set `warmth_followed`. This reveals the charged ruins' threshold, not
permission to enter. No bare-handed contact with a live conductor is offered.

### `things_answer` — THE THINGS THAT ANSWER

> A small sound returns from beneath the board. The first return follows your
> footsteps. The second comes after you have stopped moving.

| Choice label | Requires | Result text |
| --- | --- | --- |
| LISTEN FOR A REPLY | Listening 5 | You wait through the first return. The next arrives from a different direction. Something below has been waiting for you to finish. |
| COMPARE · ECHO STONE | Echo Stone | The stone keeps the first sound. When the next arrives, its ending is different. You mark the place where the difference begins. |
| RETURN QUIETLY | 10 recorded minutes | This time you stop before the board. From beneath it comes the same small sound. It had never been following your footsteps. |

All set `reply_heard`. Optional memories retain which method was used. The
Listening path concerns attention, not a requirement to make the recording loud
or to leave the RPG window open.

### `first_winding` — THE FIRST WINDING

> A shallow coil surrounds a single reed. Its outer turns are cold. Near the
> centre, the air is warm enough to keep a little water from freezing.
>
> A loose turn has begun to pull away from the rest.

| Choice label | Requires | Result text |
| --- | --- | --- |
| MEND THE LOOSE TURN | `crossing_known` | You bind the loose turn to its neighbour, leaving room for it to move. The warmth reaches the centre again. The reed uncurls a little. |
| GUIDE THE WARMTH | `warmth_followed` | You clear a buried contact beside the coil. Warmth travels through the old route, slowly enough to remain. A bead of water slips down the reed. |
| ANSWER THE PAUSE | `reply_heard` | You leave a small space in the pattern you have learned. The keeper answers through it. The loose turn settles, and the reed moves in the still air. |

All set `reed_sheltered`, without defeating or destroying the keeper. Record the
chosen approach separately; the other approaches remain available for later
understanding. First chapter result:

**Message `first_winding.return` — A LITTLE WARMTH**

> You had thought the winding was guarding a passage.
>
> On the way home, you keep thinking about the reed.

This completes a chapter, not the game. No compulsory next quest or countdown.

### `dry_cabinet` — THE DRY-SIDE CABINET

> Beside the winding, a cabinet opens towards the uncharged floor. Inside is a
> folded wrap, cut from cloth once placed between things that must not touch.

Choice: **TAKE THE INSULATOR WRAP**. Grants `insulator` once if not owned; sets
`insulation_found`. **LEAVE FOR LATER** retains the cabinet. An already-owned
wrap changes the action to **NOTE THE SHELTERED ROUTE**, with no duplicate reward.
This is a guaranteed story grant, separate from random salvage opportunities.
Its contribution to current equipment strength needs balance review before ship.

## 7. Branch cards and the shared mystery

### `underbus_gardens` — THE UNDERBUS GARDENS

> Beneath the crossing, roots run beside copper roads. Here and there a root
> takes the place of a missing trace. Neither seems to mind.

Choices: **SETTLE · MOSS CAPE**, **FOLLOW · ROOT TOKEN**, **READ THE CONNECTIONS**
(Weaving 15), or **FOLLOW THE WORN PATH** (patient approach from the access table).
All reveal `root_route_known`; the particular observation is retained.

Moss Cape result:

> You settle until the small inhabitants return. They cross a root, then a
> contact, then another root. You begin to see the road they have been using.

Weaving result:

> Several old breaks have already been joined. The repairs are growing.

Thread left for the shared mystery: **a connection can remain alive while its
material changes**.

### `charged_ruins` — THE CHARGED RUINS

> Beyond the threshold, pale dust hangs above the floor. A broken rail holds
> its last charge. There is no safe bare step between here and the far wall.

Without the wrap, show **NEEDS INSULATOR WRAP** and allow **MARK THE THRESHOLD**
or **LEAVE FOR LATER**. Explain where the known cabinet is, if discovered. These
actions do not resolve the interior discovery or consume its reward.

With the wrap, offer **ENTER · INSULATOR WRAP**. Result:

> You draw the wrap around your hands and shoulders. Past the broken rail, an
> old route divides. One branch feeds the winding. The other leads away, still warm.

Sets `current_route_known`. Channeling 15 adds an optional observation, never a
substitute for the wrap:

> The outward branch is not losing warmth. Something farther away is receiving it.

Thread: **the keeper is connected to something beyond its visible body**.

### `memory_orchard` — THE MEMORY ORCHARD

> The trees stand where rows of contacts once rose. Old paths remain between
> them. A sound passes from one hollow trunk to the next, changing very little.

Choices: **LISTEN BETWEEN RETURNS** (Listening 15), **KEEP A RESPONSE · ECHO
STONE**, **LOOK BENEATH · ROOT GLASS**, or **FOLLOW THE OLD FOOTPATH** (patient
approach). All reveal `memory_route_known`.

Listening result:

> Most of the sound is returning. One small part is being added each time.
> You cannot yet tell whether it is a message or a name.

Echo Stone result:

> You carry one return beside the next. Their beginnings match. At the end,
> the orchard has added a sound your stone does not remember.

Thread: **memory here can answer and change**.

### `open_turn` — THE KEEPER WITH ONE OPEN TURN

> A winding is missing from the keeper's side. Its two ends face one another
> across a small, deliberate space. Nothing around the gap appears broken.

Offer actions from the insights the character actually holds:

| Choice | Requires | Result |
| --- | --- | --- |
| FOLLOW THE LIVING CONNECTION | `root_route_known` | A root passes through the empty turn. It has left enough room for something else. |
| FOLLOW THE OUTWARD WARMTH | `current_route_known` | Warmth leaves through one end of the gap. From far away, a smaller warmth returns through the other. |
| WAIT FOR WHAT IS ADDED | `memory_route_known` | The keeper repeats an old pattern. This time, a small answer arrives from beyond the gap. |
| PRESENT · KEEPER SEAL | Keeper Seal and any branch insight | The winding recognises the mark. It leaves the opening as it is and lets you sit beside it. |

First resolution sets `open_turn_understood`; other available readings can be
added later without another reward. Shared paragraph:

> The open turn is making room for an answer.
>
> You leave it open.

This revises the player's early assumption that every gap needs repairing.
No earlier repair is treated as a mistake; the first loose turn was actually
coming apart. No permanent moral score or punishment for choosing an approach.

### `ceramic_rain` — THE CERAMIC RAIN

> Fine ceramic dust falls from the towers. Under the dry shelter, a small cup
> rings before each fall. Beyond it, something is growing around the warm drains.

The dry shelter is observable once the site is eligible. **EXPLORE · WAXED WRAP**
opens the wet/dust-laden path; **LISTEN FROM SHELTER** leaves a note and preserves
the deeper option. If Waxed Wrap has not been found, an accessible shelter cache
after 10 additional recorded minutes offers it once, following the same one-time
grant policy as the Insulator Wrap. The optional branch does not block Open Turn.

Wrapped exploration result:

> Dust slides from the waxed seams. Beneath the drains, you find little cups
> arranged to catch the fall. Each rings at a different point in the interval.

Sets `rain_route_known`. Rain Bell remains a draft future item; do not silently
grant an object that is absent from the existing inventory ledger.

### `unlit_return` — THE UNLIT RETURN

> You find a turning behind the place where you expected the road to end. There
> is no light along it. The marks underfoot are familiar, though you have never
> approached them from this side.

Choices: **LISTEN FOR THE FIRST REED** (Listening 35), **COMPARE · ECHO STONE**,
or **FOLLOW YOUR EARLIER MARKS** (patient approach). All set `return_recognised`.

Result:

> The path arrives beside the first winding. The reed is taller now.
>
> From here, you can see another small warmth beyond it.

First Winding journal annotation:

> You understand the silence differently now. The keeper had been listening
> past you, along a path you had not yet found.

Open a lead to another winding. The Clockroot Sea and later strata remain future
chapters, not a promised endless supply of already-written messages.

## 8. Choice behaviour and long-term pacing

- Ordinary rewards settle before story choices. No click grants extra recording
  XP, re-rolls salvage or repeats an item grant.
- Some successful takes reveal no new authored event. Familiar-place notes and
  accumulated progression sustain those returns without demanding interaction.
- Offer two or three relevant actions on a card, with a separate **MORE
  APPROACHES** control if needed. Always retain **LEAVE FOR LATER**.
- Show unavailable actions with a clear short requirement, such as **NEEDS
  INSULATOR WRAP** or **LISTENING 15**. Do not show internal flags or save IDs.
- Reading an old result is different from taking another approach. Label a new
  eligible visit **ANOTHER APPROACH**, so replay cannot look like a second reward.
- Returning to a site can add an annotation after further practice. Annotations
  are finite authored discoveries; numerical depth can continue independently.
- Keep the three paths open. No irreversible class selection, missed dialogue
  deadline, equipment destruction or failure roll in the first chapter.
- Items used in different ways create memories and route access. Keep any future
  numerical bonuses small and explicit; first implement these qualitative uses.
- Base progression must remain enjoyable when every narrative choice is ignored.

## 9. Implementation proposal — later work, not changes in this draft

### Fit the existing code

`AdventureRules.h` already holds skill counters, item IDs and progression rules.
`Service::process()` finalizes a take's worker-side awards and persistent journal.
`AdventureView` draws the four pages; `PixelEditor` owns the rune and view visibility.
Use these boundaries. Do not add narrative work to telemetry, `processBlock`,
MIDI handling or the recorder callback.

Keep authored content separate from runtime logic, for example an embedded,
versioned `CopperwildNarrative.json` catalogue. It should contain stable node,
choice and message IDs, requirements and effects. Validate it before use; accept
only known condition/effect kinds. Markdown remains the readable design source,
and the content catalogue becomes the tested runtime transcription.

A future `NarrativeRules` evaluator should be a pure operation on completed
profile progress, owned items, known sites and a content revision. Return eligible
discoveries and valid choices. Avoid scripts, unbounded graph traversal or RNG
inside condition evaluation. The number of authored nodes is finite and small.

### Persistent state and choice transactions

Proposed profile narrative state: `version`, `introSeen`, `knownSites`, `facts`,
`approaches`, `pendingDiscoveries`, `resolvedChoices`, `annotations`, and recorded
time credit for new offers. Store stable IDs plus the content revision, with
resolved result text retained in the journal so later edits do not rewrite history.

A discovery ID should be deterministic from character ID, site/visit ID and
content revision, never a fresh UUID generated every time the editor opens.
Separate a unique resolution ID from the triggering take UUID. The triggering
take explains where a discovery came from; it is not its only deduplication key.

A choice command contains character ID, discovery ID and choice ID. The worker
must acquire the existing profile transaction lock, reload the latest state,
check that the discovery belongs to this character and remains unresolved,
re-evaluate requirements against current owned items/facts, then atomically
store the result, effects and any one-time grant. Duplicate commands return the
saved result. Two plugin windows cannot resolve the same discovery twice.

Defer mutations during an active take for the first slice: cards may be read,
but resolving a narrative choice waits until idle, with **AVAILABLE AFTER THIS
TAKE**. Use the existing cross-instance active-take guard; do not block Record
or Stop. This keeps next-take context and item grants unambiguous.

Narrative choices may be resolved after the original recording folder has moved.
The profile journal is the durable source. If an updated local receipt is desired,
write it as a retryable consequence of the committed profile transaction; a
receipt failure must not apply a choice twice or invalidate recorded audio.

### Migration, portability and older characters

Because choices introduce persistent grants and route state, plan a new profile
schema with a backup and explicit migration; do not assume old preview binaries
will preserve unknown narrative fields. Preserve all existing XP, inventory,
grades, region progress, journal IDs and incomplete salvage time.

New characters start with empty narrative state. Existing characters retain
their earned skills/items; evaluate eligible first-chapter leads once on upgrade.
Backfill time eligibility without manufacturing rewards for each historic take.
Offer the first chapter before dependent nodes; queue later eligibility without
dumping a stack of cards on first entry. Historical entries remain unchanged.

Save/export/import must carry pending and resolved discoveries, one-time grant
IDs and intro state. Continue stripping local recording-folder links from portable
files. Validate bounded counts, IDs and prerequisite values. Unknown future
versions should remain intact and report unavailable, rather than reset a character.

### UI and message layout

Use an in-panel card, not an operating-system modal window. A short title,
roughly 35–60 words per page, two or three action rows, and a visible close/leave
control are the target. The existing RPG panel is only 464 by 123 logical pixels;
the existing tiny journal row cannot hold all these messages unchanged.

Prototype text wrapping, pagination and scrolling inside the available game area
at the 756-by-450 minimum editor size. Keep recorder controls above the card
reachable. Do not shrink the font to fit the longest passage. Description cards
use the same layout, with keyboard focus restored to the activating label/rune.
Closing or hiding the RPG never resolves a choice.

### Small implementation slices

| Slice | Deliverable | Acceptance |
| --- | --- | --- |
| 1. Reading and navigation | Rune toggle, remove BACK, first-entry card, three clickable discipline descriptions, journal rereading | Once-per-character intro; no popups outside RPG; recorder controls and minimum-size readability verified |
| 2. One complete choice | `first_trace`, starter-item actions, pending/resolved state, saved result | Can defer/reopen; one result across two editors; no XP or salvage duplication |
| 3. A shared first chapter | Broken Crossing, Warm Contact, Things That Answer, First Winding | Any introductory path reaches the keeper; other approaches stay open; patient routes avoid skill/item dead ends |
| 4. Equipment access | Dry-Side Cabinet, guaranteed one-time Insulator Wrap, charged threshold/interior | Wrap is necessary and reliably obtainable; no skill bypass; no repeated grants |
| 5. Interconnected branches | Gardens, Orchard, Open Turn, later Ceramic Rain and Unlit Return | Each listed prerequisite combination is reachable; annotations never repeat rewards |

Retain the current XP rates and numeric progression formulas. Review the power
impact of guaranteed existing-item grants before shipping them: the Loom Needle
in slice 3, then the Insulator Wrap and Waxed Wrap in slices 4–5.
Do not start with every later stratum or replace all thirty item effects at once.

### Focused verification before shipping implementation

Verify reachability from starter items through each path, strict wrap gating,
long-take versus split-take eligibility, deferred choices, duplicate completion,
two-window resolution races, recording-time guards, one-time grants, moved take
folders, migration and portable save round trips. Test old journal entries without
narrative fields and unknown future content/save versions.

Render intro, longest description, unavailable action, three-action card and
resolved result at supported editor sizes. Repeat the existing enabled/disabled
RPG audio-sample and outgoing-MIDI identity checks with cards open and narrative
commands queued. Profile UI preparation separately; no narrative decoding,
allocation, locks, RNG or disk access may enter the audio callback.

## 10. Decisions to review as the chapter develops

The graph above is a concrete first proposal. Thresholds, discovery spacing and
guaranteed item timing need playtesting. Test whether the distinction between
equipped power and pack-based story actions feels clear. Expand branch-specific
result variants once the first six cards read well in the actual small panel.

The keeper's far connection remains an open mystery. The reed is real; helping
it is real. Later chapters can reveal more without undoing that first kindness.
