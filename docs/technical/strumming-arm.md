# The strumming arm of imported guitarists

Two test options, both 0 by default, which leaves the game's own code in charge:

- `ghwor_strum_elbow_degrees`: swings the strumming elbow about the line from the shoulder to the hand, out of the guitar's front.
- `ghwor_strum_twist_degrees`: is added to the elbow's twist, the angle by which the game chooses the strumming hand's clips.

## The problem

The strumming forearm of a character imported from another game goes into the guitar's body, and the hand seems to come out from behind it. The game bends the arm so that the hand reaches its place on the guitar, but nothing tells the elbow where to go: it stays where the clip has it. On a body with other proportions than the disc's, that is further back.

## How it works

`GHWoRStrumElbowHook` (`0x825D7BE4`, in the solver of the `Ik` nodes, `sub_825D5B48`) swings the elbow after a chain is bent and before the game blends the result by the chain's strength, so the swing comes and goes with the hand's own tie to the guitar.

The tree bends this arm twice a frame: in a node with only this chain (`righthandik`), and then in the body's node (`Ik`), which also has the other hand and the feet. Each starts from the elbow the last one left. Only the body's node swings it, recognized by its having two chains or more; swinging in both turned 20 degrees into 40.

`GHWoRStrumTwistHook` (`0x821085D8`, in `sub_82108318`, the `chordhand` nodes) changes the twist before the clips are mixed. The node reads the elbow the last frame left, so a swing also changes which clips it chooses.

## Measurements

One song, its first 113 to 116 seconds, a guitarist. The share of frames, while the hand is tied to the guitar, in which the forearm is deeper than 1, 2 and 3 cm in the guitar's body, the deepest point, and the share with the wrist bent over 60 degrees. "Casey (GH III)" is the imported one.

| Character | Swing | Twist | > 1 cm | > 2 cm | > 3 cm | Deepest | Wrist > 60 degrees |
|---|---|---|---|---|---|---|---|
| Casey (GH III) | 0 | 0 | 26.2 % | 9.0 % | 2.6 % | 5.0 cm | 0.00 % |
| Casey (GH III) | 20 | 0 | 10.2 % | 2.8 % | 0.2 % | 4.0 cm | 0.78 % |
| Casey (GH III) | 40 | 0 | 2.3 % | 0.3 % | 0.0 % | 3.0 cm | 5.25 % |
| Casey (GH III) | 20 | 12 | 5.6 % | 1.2 % | 0.1 % | 3.3 cm | 1.96 % |
| Casey (the disc's) | 0 | 0 | 4.6 % | 1.6 % | 0.3 % | 3.8 cm | 0.14 % |

- The swing is the one measured in the recording (medians 20.0, 39.9 and 20.1 degrees). The rows at 20 / 0 and 40 / 0 come from the first version of the hook, with the option at half of it, because of the double swing.
- Each row is one recording, except Casey (GH III) at 0: a second one gave 26.4, 9.0 and 2.6 %, 4.8 cm and 0.00 %.
- The rows at 0 were recorded with an earlier build of the game, without the hooks.
- 20 and 12 bring the imported character near the disc's. The hand then plays about 2 cm further along the neck.
- With the first version, the pose was compared before and after the hook in the same run: only the turns of the upper arm and the hand changed, in the guitarist and the bassist. The left hand, the feet, the drummer and the singer were untouched by it.

## Not measured yet

- The disc's characters with the swing: the options apply to every guitarist and bassist.
- The bassist's forearm.
- Other imported characters.
- The rows at 0 with the same build as the others.
