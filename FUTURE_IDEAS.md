# Future ideas and implementation status

## Control artwork (deferred)

Explore small pixel symbols for controls where the shape could convey
the function, such as oscillator blend or filter type. Keep a visible
value, a clear label and the existing gestures.

## Built-in effects (deferred)

Try one lightweight effect in the same four-slot chain. Evaluate open-source
DSP for licensing, attribution, CPU cost, latency and project recall before
choosing a port. Retain the same wet, bypass and modulation controls.

## Copperwild

Preview 0.29 adds acquisition history and clearer equipped-class labels.
Core connected chapter milestones are implemented; optional repeat approaches,
known-path browsing, Warm Contact alternatives and later strata remain future
work. Preparation XP remains deliberately out; Host remains a practice only.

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

Current preview 0.27 restricts the rune to REC, adds explicit calling selection,
and ships the first three prepared-return encounters. Class and one item per
gear slot are frozen at departure. Blocked notes suggest useful kit. Preparation
outside recording still earns no XP. Later destinations remain proposed.

Current Copperwild presentation (preview 0.26): slim REC shortcuts open the four
sound slots and two curve editors. The Ferrite landmark toggles the RPG from
musical pages and is the application icon. Clickable skill and equipment cards,
the first-entry introduction and the first persistent discovery are implemented;
the larger interconnected narrative map remains planned. The world retains a static landscape with expedition
progress, a separate approved character-sheet portrait, and encounter sightings
in completed journal entries. There is no live combat display. The earlier
implementation stages below remain as history.

## Copperwild recording RPG — first three steps implemented in preview 0.18

An optional doorway on the standalone REC page opens a small pixel world,
character/equipment view, journal and settings. Accepted recording time, effective
native curve use, mapped incoming CC changes and active engines/slots earn
bounded progression. Successful takes are awarded once through a separate worker
and persistent ledger, even when the RPG remains closed. See
`Windows/COPPERWILD.md` and `COPPERWILD_IMPLEMENTATION_PLAN.md`.

Preview 0.19 adds yellow/bronze art with sparse vegetation, three switchable
classes, three regions/nine creatures, equipment/XP/training combat strength,
duplicate stacks, part discoveries and shared-profile plugin support. Synthetic
balance fixtures cover sparse/modulated/CC-heavy sessions and longer jams.
Later work: physical hardware/DAW stress validation, preparation bonuses and
further story content, encounter abilities and regions.

Preview 0.20 adds slim scavengers, a DT-yellow interface with red copper and cool
structures, Weaving/Channeling/Listening callings, slower endless depths, thirty
salvage objects and local/portable character saves. `COPPERWILD_LORE.md` is the
living ledger for Coilkeeper lore, rank vocabulary, additional strata and items.
Only the first three regions and thirty listed runtime objects are implemented;
future strata, story events and additional draft items remain design work.

Preview 0.21 refines the direction with a smaller yellow-clad scavenger, moss
cape, twig blade and more overgrown yet open landscapes. Faster opening finds
and ranks ease the first sessions while ongoing depths retain a slower cadence.
The Coilkeeper and drafted strata/items remain in the living lore ledger.

Preview 0.22 implements the open-board direction and fossilised LFO structures in
Oscillator Fields, retaining the hooded scavenger. Further regions and authored
story events remain drafts in the lore ledger.

Preview 0.23 implements the approved native copper-pack traveller and sparse
first-level scenery, with dark distance colours and per-region background caches.
The small hood, fuller long coat, distinct pack and single eye glint now appear
in the runtime rather than only in concept studies.

Preview 0.24 replaces the hand-redrawn character with the actual approved copper
pack artwork and adds richer footing/ruin fragments to the first two regions.
The scene now composites all art on one native grid before display scaling.

Captured on 25 October 2026; status updated 26 October 2026. The broader visual
redesign remains a future idea. Vertex LFOs are implemented in preview 0.7, and
the track8 mixer/recorder and modulation CC output in preview0.8, generalized to device-based recording in0.9.

## Track 8 multitrack recorder — implemented in preview 0.8

The recorder now detects the selected audio device's input/output inventory and
supports up to64 named mono/stereo input lanes, including external inputs when
exposed, four Companion stems, optional final app mix and both CC lanes. Shared
capture timing/background disk streaming remain; source bindings persist by
device/channel identity. See `Windows/RECORDING.md` for boundaries. This includes
the original eight-track hardware proposal without fixing the layout to Digitakt.

## Vertex modulation — implemented in preview 0.7

Two independent LFOs per curve can target stable vertex X, Y or outgoing Bend/Z,
with free/synced rate, signed amount, waveform, phase and smoothing. Effective
geometry is displayed while base points remain editable. The notes below record
the original proposal; a separate third spatial/depth dimension is not added.

- Add a new page for LFO modulation of individual vertices' X, Y and Z controls.
- Define Z before implementation: it could represent outgoing curve/tension or
  a separate depth dimension. The present editor has X, Y and outgoing bend.
- Consider per-vertex rates, waveforms, phase, depth, sync and destination enables.
- Keep X ordered, retain endpoint constraints, and keep Y/Z within their ranges.
- Animate the effective vertex positions while preserving the editable base
  curve and saving the LFO configuration independently for curves 1 and 2.

## Fresher interface with parameter animations

- Keep the single-page workflow and recognizable pixel/hardware character, while
  refreshing hierarchy, spacing and visual feedback.
- Supplement knobs with graphics showing the function they control, inspired by
  newer Elektron interfaces: waveforms, FM algorithm topology, filter response,
  envelopes, modulation motion, pan and FX activity.
- Show the current action of a parameter, including modulation, instead of
  relying exclusively on a knob and number.
- Explore readable animation timing, reduced-motion controls and display scaling.
- Prototype visual alternatives before changing the production design. No such
  animation redesign is part of the current changes.
