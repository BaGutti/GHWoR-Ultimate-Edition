# The venue at the full frame rate

**Status: built, off by default (2026-11-15); at 160 FPS busy songs can drop to about 130 (below).**

**What the console does:** Guitar Hero: Warriors of Rock (and Guitar Hero 5, the same engine; not GH Metallica, GH Van
Halen or GH Aerosmith) draws its 3D scene over two frames. In one frame the render stages up to the "split" one run and
the scene is copied; in the next the stages after it run over that copy, and each scene's mask names the frames it is
drawn in. In a song one frame holds the venue and the crowd, the other the band and the screen effects. The engine
calls this the split render mode (`SetSplitRenderMode`, `IsPrimaryFrame`). So the 3D image changes 30 times a second on
the console at 60 FPS, while the note highway and the HUD are drawn in every frame. Here the split counts frames too:
at 120 FPS the venue moves at 60, at 160 at 80.

**The option:** Settings > Display > Smoothness > "Venue at the full frame rate" (`ghwor_scene_every_frame`, off by default). On, a hook
at the start of the main thread's frame (`src/split_render.cpp`, `0x8242C46C` in `sub_8242C450`) writes the mode to 0
in both copies of the render state (`0x829C0FD8`, the main thread's; `0x829BBAB8`, the render thread's; 1 from the
renderer's init, `sub_8242B988`). The engine then takes its own path without the split: every render stage of every
scene in every frame, `IsPrimaryFrame` always true. The log says `[split render] off: the 3D scene is drawn in every
frame`.

**Measured** (Party Play, the mode written to 0 in a running game, then the build with the option): every frame about
1060-1090 indexed draws (468 and 416 in turn with the split), 0 failed draws, the image whole on both renderers, SMAA
on both scene copies of each frame (1200 in 600 frames, was 900). At 160 FPS and a 3440x1440 internal resolution:
155-159 FPS, the process 2.60 cores (1.74 with the split), NativeXRenderer's thread 80 % of a core (44 %), the GPU about
65 % (about 42 %). About twice the 3D work a frame: on a slower PC the frame rate can fall, hence off by default.

**At 160 FPS in a busy song** (2026-11-15, Gustavo's song on an i7-13700K and an RTX 4070 Ti, 3440x1440, SMAA): with
the option the song's frames held 973 draws (1,498 at most) and NativeXRenderer's thread took 5.5 ms a frame (7.2 at
most, ~5 us a draw) of the 6.25 ms a frame at 160 FPS: 11 of 31 ten-second stretches fell below 156 FPS, the worst to
132. The same song without it: 484 draws (665), 2.9 ms (3.8), 158-160 FPS throughout. The GPU had room both times
(3.5 and 1.9 ms). The limit is the processor's thread that draws, not the graphics card: at 120 FPS a frame has 8.33 ms,
more than the heaviest stretch took (not measured at 120). The launcher's help and the players' README say so.

**What needs it:** NativeXRenderer's ray tracing (the ambient occlusion's rays, the reflections, the bounced light, the
ray-traced shadows), its dust and its smoke run only with the option on. With the split, the view ends in the band's
frame, which has not the draws of the stage's, so the renderer leaves them out (`g_pair_continues` in its
`src/renderer.cpp`) and the ambient occlusion comes from the depth alone. The settings stay on and nothing else says so;
the log does: `ray tracing (D-next-15): 0 views`. A comparison of frame rates with and without the option compares the
effects too: two sessions on an RX 9070 XT at 1920x1080 took about 6.7 ms of graphics card a frame with it and 2.3 to
3.1 without, in different shots.

**Off:** the launcher's switch, or `ghwor_scene_every_frame = false` in `ghwor.toml` (the default).

## The band moved in steps

**Status: built, not yet judged in the game; its cost on the processor is not measured.**

**Symptom.** With the option on, the band's members moved in steps while the camera and the venue moved evenly, most
visible on a member close to the camera.

**Cause.** The game poses two of the four members in the even frames and two in the odd ones (`create_band_member`:
`only_animate_on_frames`, read each frame by `sub_8245E828`). With the scene drawn once in two frames, every image has a new
pose. Drawn in every frame, each member moved every second image: 80 times a second at 160 FPS, 30 at 60.

**Fix.** `GHWoRBandPoseHook` (`src/split_render.cpp`, `0x8245E934`): with the option on, even and odd count as every frame. The
animations keep their speed: their clock already ran in every frame. The band's poses and cloth are worked out twice as often.

**Turn it off.** `ghwor_band_every_frame = false` in `ghwor.toml`. With the venue's option off it does nothing.

## The drummer's hands moved in steps

**Status: built on Linux, measured in copies of the game; not yet judged by a player.**

**Symptom.** With the option on and the band posed in every frame, the drummer's body moved in every image, but the
hands, the sticks and the right foot stood still in about half of them.

**Cause.** The game's script `drummer_controlscript` (`0x473164C7`, compiled: `sub_82248320`) writes how far each hit
has gone (`av_drum_anim_hand_l`, `_hand_r`, `_foot_r`), and the clips of the hands and the foot are read at that time.
Each pass takes two frames: `getframelength`, `WaitOneGameFrame`, `getframelength`, the step for the sum of both,
`WaitOneGameFrame`. With the scene drawn once in two frames every image has a new step.

**Fix.** `GHWoRDrummerStepHook` (`src/split_render.cpp`, `0x8224B710`): with both options on, the first wait is skipped
and its frame's length counts as 0, so a pass takes one frame and steps by that frame's length.

The script's own fault beside it: a hit whose note has passed, with no note after it yet, divides by a millionth of a
frame, and its progress goes -1e4, 1e10, -1e16 with each pass until the next note. With twice the passes it went past
what a float holds (`nan` for 9 seconds of "Hot For Teacher", in which the foot has no note; the clip's time never was).
The hook holds such a hit at 1, done.

**Measured** on Linux with an RX 9070 XT, a small window, Party Play. With the fix on and off in turn every 8 seconds of
the same song: at 60 FPS a pass takes 16.7 ms instead of 33.3, and the hit is complete 2 to 15 ms after its note instead
of 12 to 23. At 165 FPS asked ("Fury of the Storm" and "Hot For Teacher", about 155 to 160 reached with and without the
fix) a pass takes 6.1 ms instead of 12.1, and the hit is complete 1 to 4 ms after its note instead of 5 to 13. The
countdown to each hit follows the song's clock in both, so the arms do not play faster, and the short hits of the foot
(under 200 ms) were all completed; about 4 % of the hands' hits stop a little short of it (3 % without the fix), where
the next one takes over. "Hot For Teacher" whole with the fix: no value past what a float holds, and in the 9
seconds' rest of the foot, compared between two runs, its clip goes on as without the hold. Not tried: Windows, another
graphics card, the picture judged by a player.

**Turn it off.** `ghwor_band_every_frame = false`, which also poses the band in every second frame again.

## The game closed after a jump into a song

**Status: fixed (2026-12-27).** Found by shreddingvegeta.

**Symptom.** With the option on, in a busy venue (CBGB's), a few seconds after the debug menu's Skip Into Song: a write to guest
`0x00001308`, `lr 8243A938`.

**Cause.** The engine takes each pose of the animations from a memory of 1,007,080 bytes (163 poses) that it empties every frame,
and does not check for a full one: the node left without a pose crashes in `sub_8243A930`. With two of the band's members posed in
each frame it is enough; with the four of them in every frame it can run out. CBGB's in a song took up to 706 KB of it, and 860 KB
seven seconds after a jump.

**Fix.** The three memories of a frame (nodes, jobs, poses) are twice as large (`src/game_memory.cpp`, `hooks/game_memory.toml`):
1.25 MB more, of the guest's unused virtual memory. A frame's work is now at most what the console did in two, so it fits.

**Checked** in CBGB's, on a copy of the profile: with the poses' memory cut to 600,000 bytes the same crash, the same address and
the same calls; with the fix, the same jump at 860 KB of 2,014 KB and the song goes on. **Turn it off:**
`ghwor_memory_virtual_heaps = false` (the console's sizes, for every heap).
