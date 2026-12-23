# The band's shadows in the imported venues

**Status: played (2026-12-22): the band casts its shadows. Meadowlands' yellow squares are gone.**

**Symptom.** In the venues imported from Guitar Hero World Tour, GH Metallica, GH Van Halen and GH Smash Hits nothing cast
a shadow, and the spotlights left no light on the stage. The shadows painted in the venue's textures were there.

**Cause.** WoR draws the moving shadows as part of its spotlights' projectors: the light a spot adds to the stage's floor
is taken away where the band stands in it. The game reads each spot's projector from the venue's light snapshots (`.snp`),
with an intensity and a shadow switch. The intensity came with Guitar Hero 5: in the older games the projector's color is the
whole light. The launcher's importer wrote the missing intensity as 0 and did not take the shadow switch from the
venue's light nodes, so every projector was off. GH5's and Band Hero's venues carry both.

**Fix.** The launcher's importer (`recomp_launcher/modules/guitar_hero/venue_import.cpp`, `HousingRecord`): for those four
games both intensities are 1.0 (`projectorintensity`, `hotspotintensity`; GH5's own value for nearly every spot), and
`projectorshadow` is the node's. **The venues have to be imported again** (DLC > Import says so).

**Checked** without the game: the new venues differ from the old ones in those three fields only, GH5's venues not at all.

**Yellow squares on Meadowlands' floor.** WoR adds the spotlights' light by drawing the stage's meshes again, with each
material's color and without its opacity. GH Metallica's artists had hidden a layer of yellow paint over the grates with an
opacity of 0.001, and that pass showed it; the older games draw the light on quads of their own. The importer makes the
color of such paint black (`HiddenPaint`, `venue_wt_models.cpp`), which adds nothing. Of the four games' materials only
that one is painted so.

**The Forum's floor went white in its strobe** (2.2.0). In the strobe's dark half the venue leaves three spotlights with a
color but a range of 0. GH Metallica draws each one's light where its cone meets the floor, and such a cone meets it
nowhere; WoR drew the three over the whole stage. The importer leaves a spot without a range or a radius off
(`HousingRecord`). The same data were in venues of World Tour and GH Van Halen. **Import the venues again** (version 3).

**The Forum's encore: three turning green lights had no beam.** Their beam has a pattern, and nothing in the venue says at
what scale: GH Metallica starts it at 1, WoR at 0, which reads one dark corner of the pattern. The importer writes the 1
in the lights that name a pattern (`PatternScale`).

**Few shadows in Meadowlands, as in GH Metallica.** Its three main stage lights have `projectorshadow = false` in the game's own
files: 37 of its 53 light snapshots light the stage without a shadow and 11 with one. It is the only venue of GH Metallica like that.

**Turn it off.** No switch: it is in the imported files.
