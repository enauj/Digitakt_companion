# Copperwild artwork sources - preview 0.30

FirstWinding.png, UnderbusGardens.png, MemoryOrchard.png and CeramicRain.png
are byte-for-byte copies of the four user-approved v1 images in Drafts/.
Their generation prompts are preserved in Drafts/PROMPTS.md and
Drafts/PROMPTS-Gardens-Rain.md. Built-in image_gen used the approved earlier
landscapes as style references. Green dominates the Gardens and blue-grey the
Rain, retaining the existing colour families.

All four are embedded and prepared with the same nearest-neighbour sampling
and near-black matte cleanup as the existing backgrounds. Each small CPU cache
is 196 by 76; full source decodes are released before paint. The World view
shows the artwork alone, never a traveller or creature overlay. Discovery
availability is derived from narrative choices, not a new progression system.
The originals and generation notes remain separate from runtime assets.

# Copperwild artwork sources — preview 0.26

`AppIcon.png` is a nearest-neighbour enlargement of the 48-by-48 Ferrite landmark
crop at (101,18) in the game's prepared Ferrite background. It is used for the
Windows executable icon; the shared in-app rune uses the same crop. No new
illustration or traveller pixels were introduced. Reproduce the PNG after building:
`AdventureTests.exe --export-icon <absolute-path-to-AppIcon.png>`.
The PNG is used instead of the design SVG because the Windows icon generator
does not preserve that SVG's cropped viewport.

The traveller source is an unchanged copy of the user-approved `12-copper-pack-eye-right.png` study. SHA-256: `1E80C2C975A9C45DDAADAADD08D4FE7B069315C9958DB8A1048DA75E49114D4D`.

`TravellerApproved.png` retains the complete approved drawing sheet. The UI loader finds the large left-hand figure, removes only edge-connected black matte, preserves its enclosed black hood opening, and samples a cached 24-by-34 RGBA sprite with nearest-neighbour scaling. The former hand-drawn approximation is no longer the renderer. The character sheet now shows this as a still portrait; the world does not draw the traveller. All callings share the approved appearance; their training and equipment statistics remain independent.

`FerriteGrounded.png` and `WaveformsGrounded.png` were refined with built-in image_gen from the earlier approved background studies. They add broken board footing, moss, traces and low ruins while retaining dark distance. The large PNG sources are embedded for portability; only small UI-prepared caches are used for drawing. They are never decoded or accessed in the audio callback. Full decode images are released after preparation.

The world now draws only its cached 196-by-76 background, with nearest-neighbour display scaling. Traveller, creature and companion overlays are removed in preview 0.25. The character sheet separately uses the cached approved portrait.

## Exact landscape edit prompts

### 14-ferrite-grounded

Edit the supplied Copperwild pixel-art scene as a BACKGROUND LAYER for the existing game. Keep the same palette, coarse square-pixel language, open circuit-board world, muted dark fog and principal old structures. The user likes this art direction but says the implemented landscape is TOO SPARSE and the traveller seems oddly placed. Make the ground a little more tangible and inhabited by old ruins while retaining negative space and quiet atmosphere.

Add a modest amount of grounding detail: irregular low blue-grey ferrite slabs and half-buried circuit surfaces, a few broken copper contacts and pads, low ruined plinths or component remnants, moss mats and two or three roots/ivy clusters. Let these form a broken foreground/midground route on which the traveller could stand. The lower-left foreground needs readable ground and a little space for the player, without a bright platform edge or rectangle. Roughly fifty-five to sixty-five percent of the image can remain black or very dark; avoid the original almost-eighty-percent blankness. Fill some of the featureless gaps with low-contrast broken terrain, not lots of new tall buildings. Keep depth shallow and perspective restrained.

Retain yellow highlights on nearby ancient architecture and contacts, red-copper paths, cool dark blue-grey ruin faces and moss-green growth. Midground and distant shapes fade towards desaturated almost-black so visibility remains limited. Fog is suggested by darker flat pixel colours rather than soft grey clouds or glowing gradients. Keep all pixel blocks deliberate and coherent with a small native game grid. No dense tiny texture, no grid covering the terrain, no closed room, side walls or corridor. The composition should convey a vast, old, overgrown place through selected fragments.

IMPORTANT: output BACKGROUND ONLY. Remove any existing character in the input, including any little hooded traveller at lower left; do not add characters, staffs, packs, creatures, text, captions, HUD or borders. The real approved sprite will be layered separately by the game. Keep the full wide image composition.
Keep the broken yellow ferrite gateway and faint copper winding in their established locations. Add broken stone/circuit slabs, a few low overgrown contact remnants and moss around the approach, with a partially visible path through the foreground. Preserve the gateway's shape and the sense of unseen ruins beyond fog.

### 15-waveforms-grounded

Edit the supplied Copperwild pixel-art scene as a BACKGROUND LAYER for the existing game. Keep the same palette, coarse square-pixel language, open circuit-board world, muted dark fog and principal old structures. The user likes this art direction but says the implemented landscape is TOO SPARSE and the traveller seems oddly placed. Make the ground a little more tangible and inhabited by old ruins while retaining negative space and quiet atmosphere.

Add a modest amount of grounding detail: irregular low blue-grey ferrite slabs and half-buried circuit surfaces, a few broken copper contacts and pads, low ruined plinths or component remnants, moss mats and two or three roots/ivy clusters. Let these form a broken foreground/midground route on which the traveller could stand. The lower-left foreground needs readable ground and a little space for the player, without a bright platform edge or rectangle. Roughly fifty-five to sixty-five percent of the image can remain black or very dark; avoid the original almost-eighty-percent blankness. Fill some of the featureless gaps with low-contrast broken terrain, not lots of new tall buildings. Keep depth shallow and perspective restrained.

Retain yellow highlights on nearby ancient architecture and contacts, red-copper paths, cool dark blue-grey ruin faces and moss-green growth. Midground and distant shapes fade towards desaturated almost-black so visibility remains limited. Fog is suggested by darker flat pixel colours rather than soft grey clouds or glowing gradients. Keep all pixel blocks deliberate and coherent with a small native game grid. No dense tiny texture, no grid covering the terrain, no closed room, side walls or corridor. The composition should convey a vast, old, overgrown place through selected fragments.

IMPORTANT: output BACKGROUND ONLY. Remove any existing character in the input, including any little hooded traveller at lower left; do not add characters, staffs, packs, creatures, text, captions, HUD or borders. The real approved sprite will be layered separately by the game. Keep the full wide image composition.
Keep the ancient stationary sine causeway on the left, dim triangular ridge and broken square-wave aqueduct on the right. Add a few low stepped board plates, worn contacts and mossy rubble between and beneath these structures, so their foundations and the foreground are more tangible. Remove the little traveller entirely; retain clear placement space for the separate game sprite.
