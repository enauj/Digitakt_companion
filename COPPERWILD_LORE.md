# Copperwild — living lore, strata and item ledger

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

### World captions - implemented in 0.30

| Location | Caption |
| --- | --- |
| Ferrite Ruins | Old traces vanish beneath the growth. |
| Oscillator Fields | The waves stand where they last settled. |
| Folded Cathedral | An old fold holds its silence. |
| The First Winding | One small reed shelters within the coil. |
| The Underbus Gardens | Roots join what the copper no longer can. |
| The Memory Orchard | Each hollow trunk adds to the answer. |
| The Ceramic Rain | Small cups wait beneath the falling dust. |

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

**Message engine.host - THE BORROWED PRESENCE**

> Beyond the familiar engines, another presence answers. You lend it a place in
> your circuitry and learn to keep hold of the returning thread. Its borrowed
> voice can reach where yours cannot. Each invitation carries a risk: something
> may begin listening from the other side.

## Preview 0.27 — prepare and return (31 October 2026)

A calling is chosen at camp: **Weaver**, **Channeler**, or **Listener**. The three
practices remain Weaving, Channeling and Listening and can all grow on one
character. Bring one tool, one wrap and one relic; the world remembers what left
camp, not everything the traveller owns.

A Weaver finds loose loops at the Broken Crossing: the **Loom Needle** can mend
them. A Channeler reaches a Charged Contact: the **Insulator Wrap** shelters the
approach. A Listener hears the Answering Hollow: the **Echo Stone** holds one
reply long enough to compare it with another. These encounters name what could
help and invite a prepared return. Their first clues include a recoverable camp
item when necessary. The repaired crossing leads towards the Underbus Gardens,
the warm shelter towards Ceramic Rain, and the answering shoot towards the
Memory Orchard. Those deeper destinations remain future chapters.


Revision: preview 0.29, 1 November 2026. This is the design reference for the RPG.
**Implemented** means present in the compiled game; **draft** means an idea for a
later change. Editing this document does not automatically change compiled rules.

Narrative design supplement, 30 October 2026: [paths, expedition choices and
player-facing messages](COPPERWILD_NARRATIVE.md). The supplement now includes an implementation-status note; its later
chapters and route gates remain **draft**.

The [UI placement plan](COPPERWILD_UI_PLAN.md) maps those drafts onto the actual
World, Character, Journal and Settings pages, including the original discipline
descriptions, a shared reader and separate post-expedition choice view.

Further draft revision: item descriptions sit beside a right-hand unlocked-item
list. Engine practice gains lore descriptions: Synth guides the synthesized
overgrowth (**The Living Circuit**), Metallic reads resonance (**The Memory of
Metal**), and Frequency Modulation follows coupled currents (**The Intertwined
Currents**). These build on existing engine XP; they do not replace Weaving,
Channeling or Listening. Full messages and proposed uses are in the supplement.

Implementation status, preview 0.26: the original discipline descriptions,
engine practices, intro card and A Path Under Roots are now present. Its three
starter-item choices persist in the journal. Other path nodes, charged-ruin gates
and special item effects remain drafts. The approved Ferrite landmark now serves
as the app icon and shared rune; musical-page shortcuts are deliberately slimmer
than the RPG tabs.

## Narrative direction — draft for the next chapters

The first chapter is **The First Winding**: a Coilkeeper protects a single reed.
Weaving follows broken connections, Channeling follows remaining warmth, and
Listening distinguishes echoes from responses. Each practice supplies a route
into the chapter; later routes meet and revisit earlier discoveries.

Tool / Wrap / Relic are to gain distinct story uses. Tools change or investigate
a place; wraps enable particular approaches and environments; relics reveal
memory and recognition. Starter objects remain useful. The Twig Blade can clear
roots, the Loom Needle can repair a crossing, and the Moss Cape lets the traveller
settle among growth. Charged interiors require an Insulator Wrap, with a guaranteed
story route to obtain it so random salvage cannot permanently block access.

Successful expeditions may leave persistent choices in the journal. Players can
use owned items, return by another approach, or leave a discovery for later.
Choices do not block recording or award extra XP for clicks. The planned first
entry card and discipline descriptions use the same small, rereadable card
format. The rune should toggle the RPG, replacing the separate BACK button.

See the supplement for the explicit site graph, prerequisites, first-chapter
dialogue, item effects, deferral rules, pacing proposals and implementation slices.
Existing XP, item power, region gates and navigation remain unchanged for now.

## The machine beneath the moss

There was never a kingdom here. There was a machine, and then enough time for its
purpose to become a story. Copper roads run underneath the silt. Blue-grey towers
hold a charge nobody remembers placing there. Plants find warmth around broken
contacts. Every so often a pulse travels beneath the ground, and old doors listen.

The inhabitants call these buried circuits the Copperwild. They do not know the
name Digitakt. They know the sound of a coil cooling, the weight of salvaged wire,
and which ruins become easier to cross when another light comes on.

The player is a small scavenger: a soft hood, moss scarf, full long coat, tiny
boots, copper backpack, walking staff and a tool made from something that used
to be something else.
They gather, mend and listen. They are not a soldier, chosen hero or ruler.

Your recordings are distant weather in this world. A take opens a path. Saving it
brings the scavenger home with impressions, fragments and occasionally an object.
There is no punishment for returning early. Silence is part of the weather too.

## Visual language — implemented

- **Interface:** exact Companion yellow, `#FFDF18`, on black. Borders and labels
  belong to the instrument.
- **Traveller:** the actual approved copper-pack artwork is sampled into a small
  24-by-34 RGBA sprite. The soft deep hood, moss scarf, fuller long coat, little
  boots, pack and staff retain the approved silhouette. The face is mostly black
  with a yellow glint towards its right edge. All callings share this appearance.
  It appears only on the character sheet; expeditions show the landscape alone.
- **Pack and tools:** red copper `#BA6950`, with a darker copper seam/closure.
  The backpack is visibly carried behind the shoulder. A staff stays in hand;
  its training and equipment statistics remain independent of the drawing.
- **Growth:** moss green `#71A768` scarf, hem patches, caps, ivy and roots. Plants
  gather on broken circuitry rather than covering every empty space.
- **Scenery:** brighter yellow contacts and nearby architectural faces, cool
  ferrite shadows and muted red-copper traces. Fixed darker, less saturated
  distance colours fade almost into black; no fog particles or animated lighting.
- **Composition:** the existing 196-by-76 world vignette and yellow information
  column remain. Ferrite/Oscillator backgrounds now include more broken board
  surfaces, low ruins and moss around the selected landmarks. Visible footing
  suggests a traversable world while the far ground fades into black.
- **Motion:** the landscape and character-sheet portrait are static. No traveller,
  enemies or companions are drawn over the world.
- **Rendering:** draw the cached 196-by-76 background with nearest-neighbour
  scaling. The portrait uses the cached approved traveller separately.
- **Expeditions:** World shows time, XP, depth and explored-path progress. Named
  encounters such as the Copper Crawler appear in the completed journal's final
  SIGHTED line. No HP display or live fight is presented. Older entries keep their
  original summary; existing progression and equipment calculations remain.

Preview 0.23's overly simplified hand-drawn character is superseded in 0.24 by
an unchanged embedded copy of the approved artwork sheet. The UI prepares its
small sprite and scene caches once, removing only outer matte and preserving
the enclosed black hood opening. Full-size preparation images are released;
no image decoding or drawing runs in audio processing. The landscape source
notes and generation prompts live in `Windows/Assets/Copperwild/ARTWORK.md`.

### Reference notebook

The user's references for preview 0.22 were opened and visually inspected.
These guide proportions, silhouettes, scale and organic machinery. All runtime
artwork comes from our approved original studies and procedural scenery; none
of the linked Pinterest images is bundled or copied into the game.

| Reference | Notes taken from viewing |
| --- | --- |
| [Sprout traveller GIF](https://i.pinimg.com/originals/f4/94/c6/f494c60d5b553d778e6407f788f6c5ad.gif) | Small unusual traveller, carried crooked staff and plant growth; personality from a few readable shapes |
| [Soul pixel art pin](https://de.pinterest.com/pin/428264245828065387/) | Asymmetric dark silhouette, long carried rod and hanging lights |
| [Lantern-bearing tree figure](https://de.pinterest.com/pin/911345674569037694/) | Living growth incorporated into the traveller rather than merely placed behind it |
| [Sci-fi Character Pack 11 / Penusbmic](https://de.pinterest.com/pin/493707177915638394/) | Compact readable bodies, distinctive tools and clear idle poses |
| [Temple landscape](https://de.pinterest.com/pin/441071357267709814/) | Tiny foreground traveller, much larger freestanding architecture and a broad open approach |
| [Isolated tower landscape](https://de.pinterest.com/pin/911345674569033432/) | A monument surrounded by open space; readable pipes, layered construction and vegetation |
| [Overgrown machine figure](https://de.pinterest.com/pin/549791066998139484/) | Plants and old machinery sharing one physical body; warm copper against living greens |

The hood remains intentional, following the user's correction. Use soft cloth
folds rather than a helmet-like yellow headband. Preserve the thin legs, small
pack, yellow tunic, moss cape and recovered tools.

Earlier proportion/composition studies: [CraftPix survivalists](https://in.pinterest.com/pin/survivalist-sprite-sheet-pixel-art-pack-craftpixnet-in-2025--648518415129891665/)
and [Jungle Ruins / Phil Giarrusso](https://br.pinterest.com/pin/263742121915979060/).
The current open-board direction supersedes the older side-on landscape framing.

## Disciplines, not combat classes — implemented

Every scavenger can develop every discipline. The selected calling changes a
affinity used in automatic expedition progression. It
does not restrict equipment, XP, loot, synthesis or modulation.

| Calling | Practice | What it means in the world |
| --- | --- | --- |
| Weaving | Curve 1 and Synth affinity | Finding a continuous thread through broken traces; repairing a path without erasing its bends |
| Channeling | Curve 2, Metallic and FM affinity | Letting a current pass through a place without demanding that it stay still |
| Listening | Applied CC changes, Synth and slot affinity | Hearing which old mechanism is answering and learning how gently it must be touched |

Weaving and Channeling XP remain independent. Listening is the game-facing name
for the existing incoming-MIDI skill. Engine and slot experience remain visible.
Saved numeric calling values are preserved from earlier previews, while the
Knight/Mage/Ranger names and silhouettes are retired.

### Proficiency vocabulary — draft narrative titles

The runtime rank keeps increasing. These titles are a writing vocabulary, not
the end of a skill tree or a promise that every title already appears in the UI.

| Stage | Weaving | Channeling | Listening |
| --- | --- | --- | --- |
| First practice | Loose Thread | Ember Carrier | Quiet Ear |
| Familiarity | Trace Mender | Coil Listener | Pulse Seeker |
| Patient work | Knot Reader | Reed Tender | Echo Gatherer |
| Deep practice | Loop Binder | Current Keeper | Interval Walker |
| Long practice | Lattice Weaver | Far Conductor | Keeper of Small Returns |
| Beyond the named stages | Weaving rank N | Channeling rank N | Listening rank N |

## Slow progression without a last level — implemented

- Base character XP is **2 per recorded minute**, including sparse and quiet takes.
  Bounded activity adds at most 50%. There is no reward for the Record click itself.
- Each curve and Listening can gain up to 1 skill XP per minute. Engine mastery
  shares 1 XP/minute; slot affinity shares 0.4 XP/minute.
- The first character level costs 10 XP: about 5 quiet recorded minutes (or
  around 3 minutes 20 seconds with maximum activity). Later
  level costs increase by 25 XP per advance: 10, 35, 60, 85 and so on. Existing
  XP is retained; the gentler thresholds may immediately raise an older character's
  displayed level.
- The first discipline rank arrives at 5 skill XP; later ranks take progressively
  more practice; there is no final named rank. Small recordings still add fractional progress.
- Opening salvage arrives at **2, 5, 10 and 20 cumulative recorded minutes**.
  After those four finds, another arrives every 30 minutes (50, 80, 110, ...).
  Time carries across short takes; no single long file is required. Splitting
  sessions gives no extra opportunities. The World view shows remaining recorded
  time to the next find.
- Existing inventory and partial salvage time remain. A character with fewer
  than four finds can use its existing carry toward the shorter opening intervals
  on the next completed take. Pending pre-0.21 recordings retain their old cadence.
- Duplicate items stack. Later finds can have higher attunement grades. The best
  grade of each object is retained, so completing a base-item collection is not
  the end of item progression.
- A circuit descent contains two smaller encounters and a keeper. Each deeper
  descent has greater resistance. Its number keeps increasing, with no victory
  screen, reset requirement, forced prestige or final boss that ends the world.
- The first descent uses resistance 40 / 60 / 200. The next descent adds 12% of
  the original resistance, and the next adds another 12%, continuing indefinitely.
- Progress and loot already earned in older previews remain. Previously available
  regions stay available. Unfinished salvage time is carried proportionally into
  the current cadence rather than discarded.

The aim is a companion to months of recording. Do not tune it around maximum
modulation speed, loudness, note density, daily streaks or leaving a dialog open.

## Strata and keepers

### Implemented regions and recurring descents

| Region | First access for a new scavenger | Inhabitants | Keeper |
| --- | --- | --- | --- |
| Ferrite Ruins | Immediately | Copper Crawler, Coil Wisp | Coilkeeper |
| Oscillator Fields | 2 recorded hours | Trace Moth, Brass Strider | Root Colossus |
| Folded Cathedral | 8 recorded hours | Echo Bat, Bell Sentinel | Folded Warden |

Every region supports further descents. A region becoming available is a change
of scenery and history, not completion of the previous region.

### The open boards — implemented landscape direction

The Ferrite Ruins lie on broad boards, crossed by exposed copper routes and
broken contact pads. Temples and winding towers stand apart from one another.
The traveller's route is left to the imagination, with structures receding into
the distance. A temple facade can have a doorway; it must not turn the whole view
into a room. The Folded Cathedral is a scattering of freestanding sanctuaries,
coils and remnants of elevated busways under an open sky.

The second region, Oscillator Fields, contains the shapes of old LFOs as physical
architecture:

- **Sine ribs:** a weathered rising-and-falling causeway held by surviving piers.
- **Triangle scarps:** stepped copper-edged ridges rising from the board.
- **Hold terraces:** square-wave aqueduct fragments on unequal-height columns.

These three silhouettes are implemented; their names are lore vocabulary rather
than new selectable regions. Moss collects on their crests and broken supports.
They stay fixed even with animation enabled and do not follow today's curves or
LFO values. Perhaps they moved once, before anyone alive learned to listen.
Some scavengers say they are a single movement that took centuries to finish;
others say the machine simply forgot how to lower them again.

### Coilkeeper — canon and draft encounters

The Coilkeeper is a winding of memory around an empty space. It is neither a
villain nor a machine waiting to be switched off forever. It keeps paths from
unravelling too quickly. Scavengers loosen a knot, learn a route, and pass through.
Deeper down, another winding remembers a different version of the same place.

| Descent / chamber | Status | Narrative idea |
| --- | --- | --- |
| Ferrite Ruins, descent N | Implemented loop | The keeper returns at the end of each three-encounter descent |
| The First Winding | Draft | A shallow coil protects a reed growing through its centre; a careful first passage |
| The Warm Contact | Draft | A coil has learned to hold enough heat for a small garden |
| The Keeper With One Open Turn | Draft | One winding is missing; it listens for the shape that used to complete it |
| The Far-Wound Keeper | Draft | Its visible body is only one turn of something running far outside the chamber |
| The Uncounted Return | Draft | No one agrees whether this is the same keeper, or simply the same question |

### Additional strata — draft, not shipped regions

| Place | Scale / pacing idea | Story and possible finds |
| --- | --- | --- |
| Silt Between the Pins | Early side chambers | Scavengers first learn to read worn contact marks; loom needles and reed wicks |
| The Underbus Gardens | Several hours | Roots travel beside old shared pathways; Moss Diodes and Bus Cloaks |
| The Ceramic Rain | Days of accumulated recording | Fine ceramic dust falls from capacitor towers; insulator cloth and rain bells |
| The Memory Orchard | Long practice | Old patterns remain as faint paths through trees; knots that remember a hand |
| The Unlit Return | Longer wandering | A passage seems to arrive behind the traveller; echo tools and phase lenses |
| The Clockroot Sea | Ongoing depths | Copper roads disappear under a slow tidal pulse; living reefs around old timing roots |
| The Space Beyond the Next Turn | No terminal tier | Another winding is always visible beyond the current one; avoid a final-area presentation |

## Item ledger — implemented base objects

These are the stable save IDs and current display names. The first twelve IDs
retain their old spelling for save compatibility. Tool / Wrap / Relic replace
the old sword / armour / charm framing. All callings can use all objects.

| Save ID | Object | Kind | Base power | Lore |
| --- | --- | --- | ---: | --- |
| twigblade | Twig Blade | Tool | 1 | A little branch stiffened around a broken copper trace; a living bud still clings to its tip |
| mosscoat | Moss Cape | Wrap | 1 | A patched cape with living moss along its hem; soft enough to sleep under, warm beside old contacts |
| seedcharm | Root Token | Relic | 1 | A root has grown through a hole where a signal once passed |
| copperblade | Copper Probe | Tool | 3 | Its tip still finds warmth under the coldest floor |
| coilbow | Spool Hook | Tool | 4 | Used to carry a loose thread across an unreachable gap |
| ferritestaff | Ferrite Lantern | Tool | 5 | Gives no flame; becomes brighter beside a patient current |
| barkmail | Waxed Wrap | Wrap | 3 | Keeps ceramic rain out of the seams |
| coilplate | Coil Mantle | Wrap | 4 | A light winding sewn inside a traveller's shoulders |
| ruincloak | Ruin Coat | Wrap | 5 | Dust falls off it in patterns that resemble old roads |
| clockseed | Clock Seed | Relic | 3 | Too regular to be a seed, too alive to be a gear |
| echostone | Echo Stone | Relic | 4 | Holds the shape of a sound after its loudness has gone |
| rootglass | Root Glass | Relic | 5 | Shows a path through the moss when held at an angle |
| needle | Loom Needle | Tool | 3 | Pulls a fine thread through cracked insulation |
| siphon | Ember Siphon | Tool | 4 | Carries the last warmth of a contact to a colder place |
| tuningfork | Split Tuner | Tool | 5 | Its two prongs never quite agree, which makes it useful |
| surveyrod | Survey Rod | Tool | 4 | Measures distance by the echoes beneath a floor |
| wicktool | Wicklight | Tool | 3 | A reed wick wrapped around a scrap of copper |
| splicer | Trace Splicer | Tool | 5 | Joins two routes while leaving their old scars visible |
| oilskin | Silt Oilskin | Wrap | 3 | The inside smells of gardens that no longer have daylight |
| buscloak | Bus Cloak | Wrap | 4 | Its lining follows the old roads in several directions |
| reedcoat | Reed Coat | Wrap | 3 | Light enough to hear rain before it reaches the ground |
| insulator | Insulator Wrap | Wrap | 5 | Cut from cloth once placed between things that must not touch |
| veil | Dust Veil | Wrap | 4 | Collected from the curtains of an abandoned workshop |
| threadcoat | Thread Coat | Wrap | 5 | Every repair makes a small map of a previous expedition |
| brokenbeat | Broken Beat | Relic | 3 | Misses one pulse in a pattern nobody has counted to the end |
| mossdiode | Moss Diode | Relic | 4 | Something living has learned which way the warmth travels |
| keeperseal | Keeper Seal | Relic | 5 | Permission to pass, impressed into metal without a language |
| loopknot | Loop Knot | Relic | 4 | There is no obvious beginning, but there are several ways through |
| silentreed | Silent Reed | Relic | 3 | A reed that only answers after the traveller stops listening for it |
| phaselens | Phase Lens | Relic | 5 | Makes two adjacent traces appear to have different lengths |

### Further items — drafts for discussion

- **The Borrowed Turn:** a coil winding carried in a cloth loop; perhaps a future
  keeper-specific keepsake rather than simply a stronger weapon.
- **Rain Bell:** a ceramic cup that rings before rain arrives.
- **Mender's Thimble:** an insulator with a thumbprint on its inside surface.
- **Thread From an Empty Spool:** only visible against a lit contact.
- **Contact Map:** a paper rubbing of a road whose connections change at night.
- **Lantern of the Second Return:** remembers where it was last put down.
- **Gleaner's Basket:** shallow wire basket; a future cosmetic bag variation.
- **The Soft Gate:** a broken component wrapped carefully so its last charge lasts.
- **Nine Small Repairs:** not one object but a set of visible patches on a coat.
- **Orchard Key:** opens a door, but not always the door beside it.
- **Unfinished Coil:** a long-lived project item that can be tended without a final
  completion screen; avoid turning it into an obligation.
- **A Name Written Under Copper:** a story relic that invites another expedition.

Do not ship these as if they were already obtainable. Their mechanical roles,
rarities and art need a separate implementation pass.

## Character saves and portability — implemented

The active scavenger is autosaved. SETTINGS > SAVE names it and stores a local
character file. LOAD lists saved scavengers and offers New scavenger. Switching
stores the outgoing character first and keeps a recovery copy. Active recordings
must finish before a character can change, including recordings in another
connected Companion instance.

EXPORT writes a portable copperwild-character JSON envelope containing identity,
XP, disciplines, owned objects, grades, depth progress and journal reward IDs.
It does not include audio and strips local recording-folder links. IMPORT checks
the format, schema, ranges and file size before activation; imported journal links
are stripped too. Invalid files leave the current character untouched.

Local data: %APPDATA%/DigitaktCompanion/Copperwild/. Characters/ holds named saves;
Recoveries/ holds copies made before activation/import. Exporting does not upload
anything. A save made during a take contains completed progress; the live take is
awarded when its recording is successfully finalized.
