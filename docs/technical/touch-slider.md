# World Tour's touch slider

**Symptom.** The touch slider on the neck of the Guitar Hero World Tour and Guitar Hero 5 guitars did nothing in a song,
though the game has it: its own pause menu has a switch for it, on by default.

**Cause.** The game looks for the slider once, when the guitar connects. It reads it only from an Xbox 360 guitar of
subtype 7 (Guitar Hero's; Rock Band's are 6) whose capabilities have the flag 0x0001 (`sub_823CF718`). Neither was there:
- SDL gives every guitar one type, so the SDK told the game 6 for all of them.
- Windows does not pass that flag: for a World Tour guitar through the wireless receiver it gives 0x0006 (wireless,
  headset).

The slider's position is the left stick's X, which the game was already getting: nine places from green (-107) to orange
(127), a pair of frets between each two, and not touched between -16 and 16.

**Fix** (SDK change next-21). `hid.guitar_subtype = -1`, the game's default: a guitar is told as Windows tells it, from
the subtype that SDL keeps at the end of the controller's GUID. A Guitar Hero one is 7, with the flag. A Rock Band one
stays 6.

**Limits.**
- Windows does not say which Guitar Hero guitars have a slider, so all of them get the flag. One without a slider keeps
  that axis at 0, which is not touched.
- Only Xbox 360 guitars. The PlayStation 3 and Wii ones give other values, and are not read as this kind of guitar.

**Turning it off.** The switch in the game's pause options, for each player; or `hid.guitar_subtype = 0` in `ghwor.toml`.

**Status:** tried in songs with a wireless World Tour guitar. Not yet with a Guitar Hero 5 one.
