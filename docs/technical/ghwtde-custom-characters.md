# GHWT:DE custom characters

Characters made by the community for Guitar Hero World Tour: Definitive Edition, played in Warriors of Rock. The
launcher converts them from the player's own folder of mods (**Custom > Characters**); nothing of any mod or game ships.

## What a mod needs

An unpacked folder with its `character.ini` (`Name=`, `Mesh=`), its `.skin` and `.tex`, and its `.ske` when it has its
own skeleton. Folders may be nested; the launcher remembers the chosen one.

## What the import does

- Several meshes become one body, in the layout of Warriors of Rock's characters; translucent hair is drawn last.
- Pictures (DDS or PNG) become Xbox 360 textures.
- The mod's skeleton is kept (or the game's stock one); a T-pose is brought to the game's A-pose.
- The size its mod gives it (`Scale=`, which GHWT:DE adds to 1: `-0.5` is half) goes in the definitions as `scale=`. The
  game puts it in the character's appearance as `Model_Scale`, which its own `create_band_member` applies. From 0.1 to
  4; `ScaleX`, `ScaleY` and `ScaleZ` are not read. Characters imported before this have to be imported again, and
  **Custom > Characters** says so.
- That size is the body's only. The game's own scale takes the whole model, and the instrument is a part of it: a SpongeBob
  at half size, 1 m wide, played a kit of half size and still looked like a giant. `src/character_size.cpp` puts the size in
  each pose instead: the drum kit, the sticks, the guitar and the microphone stay as the game has them; the microphone's
  stand follows the body. The game also multiplies by the size the places it works out from the pose: the strings' ends,
  and the cameras and objects held to a bone. Up to 2.4.0 they had it twice, and the strings were drawn off the guitar
  (4 cm at 0.97 of the size); now they are left as the pose has them (`GHWoRBoneOf*Hook`).
- Heels and platforms (`DiffAnim=`): one of the six animations World Tour has for them, written as `diff_anim=` by its
  name here (`HighPlat` is `Plat`). Without one, `none`: up to 2.2.0 a character had the heels of the one it is based on
  (Pandora's, for some).
- A character is fitted to the game's limits (1200 KB of model, 7850 KB of textures) by simplifying its triangles
  (meshoptimizer) and reducing its textures.

## Hair that moves

The mods carry no cloth, and their hair has no bones of its own. The import makes the game's own cloth (a `.clt`) from the
model:

- **Finding it** (`hair_find.cpp` in the launcher). The crown's color against the skin's, then every piece of the mesh of
  that color, and the ones that touch them. A piece that stands between the neck and the eyes is a head, not hair (Homer).
- **The cloth** (`hair_cloth.cpp`). Points along the hair, joined by the mesh's own edges and by links that resist bending.
  Those within 3 cm of the scalp or above the eyes stay with the head. No walls at the torso: they threw long hair about and
  stretched it. At most 800 points and 320 KB, the room the game gives a body's cloth.
- With fewer than 20 free points or less than 5 cm to swing, none is made, and the character is as before.

Measured on 28 characters: 5 have hair that moves (100 to 200 KB each), the other 23 are byte for byte the same. Two of
them in the lobby cost no CPU time that could be measured.

**Turn it off**, for a character: X on it in **Custom > Characters**, or its id in `imported_characters_still` (separated by
`|`); it needs no new import. Characters imported before this have to be imported again to have it.

## The pack

The result is one pack, `Mods/imported-ghwtde`. A mod that cannot be converted is left out and shows **Not compatible**
with the reason (the pack's `left_out.txt`).

## Lists

The player's lists are the setting `imported_character_lists`; each is a group in **Choose a rocker** and the Rocker
Creator, after the games. A character in none is under **GHWT:DE**. The game reads them at its start.

## Limits

- Clothes do not move, nor does hair the import could not tell apart; the launcher's preview shows the hair still.
- On a very wide body (SpongeBob's) part of the guitar is inside it.
- Characters with very different proportions may animate oddly, and their drumsticks may sit a little off.
- Online, a player without the character sees a random rocker.
- At most 2,048 imported looks on at once, counting every source ([the room](imported-characters-room.md)).

## Turning it off

A character's switch, **Delete** (removes the pack), the pack's switch in **Mods > Packs**, or
`imported_characters = false` (every imported character).

## Credit

The formats were learned with [KleitonMustaine's
research](https://github.com/KleitonMustaine/Guitar-Hero-WoR-Character-conversion); the code is our own. The characters'
size is aleximberdata's idea ([#53](https://github.com/ElGuslml/GHWoR-Ultimate-Edition/issues/53)), who found where the
game takes it.
