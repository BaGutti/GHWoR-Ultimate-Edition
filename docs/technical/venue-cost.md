# How demanding each venue is

Measured on 2026-12-27 to know which venues to test with: a change that holds the frame rate in Metallica's studio may
not in Las Vegas. Frame budget at 165 Hz: 6.06 ms.

**Setup:** RX 9070 XT, RADV (Mesa 26.3.3), Linux, 1920x1080, every effect on (ray traced occlusion with 4 rays,
reflections, bounced light, ray traced shadows, dust, smoke, depth of field, bloom, light detail, HD textures), FSR 4
Native, the lighter rays (D-next-27) off, the frame rate free. The first song of the quickplay plays by itself, about
20 s.

**How far to trust it:** one run a venue, and the game picks its camera shots at random, so differences under about
0.5 ms mean little. The LHC gave 7.96 ms here and 5.42 ms in another run. A 2D game limited to 60 FPS was open during
part of the runs. "Slowest" is the slowest window of 600 frames. Imported venues are named by their zone.

## What the heavy ones have in common

- By pass, reflections (0.6 to 1.2 ms) and ambient occlusion (0.65 to 0.85 ms) weigh most, then bounced light, ray
  traced shadows, the rays' structures and the upscaler, 0.4 to 0.5 ms each. Neither the triangles nor the draws of a
  venue tell its place.
- On one paused shot of Las Vegas (6.31 ms): occlusion high instead of ultra 6.23, its rays 2 instead of 4 6.14,
  shadow maps 2x instead of 4x 6.27, no reflections 5.94, lighter rays 5.90, SMAA 5.66, FSR 4 Quality 5.92, no ray at
  all 4.99.
- The renderer's thread takes 4 to 5 ms of each frame with FSR, so there the processor is close behind the card.

## Held at 165 FPS

Average FPS with V-Sync and the lighter rays on; between parentheses the slowest window.

| Venue | FSR 4 Native | SMAA | FSR 4 Quality |
|---|---|---|---|
| LHC | 156.8 (147.3) | 151.4 (130.0) | 164.8 (164.2) |
| Metallic Lab (load_z_riothouse) | 157.9 (149.9) | 164.1 (161.6) | 163.3 (157.2) |
| Great Wall | 161.0 (155.0) | 162.6 (159.0) | 164.9 (164.2) |
| Nashville | 164.5 (162.6) | 165.0 (164.7) | 164.7 (164.2) |

FSR 4 Quality also held 163.9 to 165.1 in London, Quebec, San Francisco, Egypt, the Forum, Paris and Metallica's
studio; Las Vegas gave 161.0 (158.0), its renderer's thread at 5.5 ms.

## All of them

| Venue | GPU ms | Slowest | Renderer CPU ms | FPS |
|---|---|---|---|---|
| `load_z_lhc` | 7.96 | 8.54 | 4.85 | 122 |
| Metallic Lab (`load_z_riothouse`) | 6.44 | 7.11 | 4.13 | 155 |
| `load_z_nashville` | 6.30 | 6.97 | 5.03 | 153 |
| `load_Z_Quebec` | 6.17 | 6.39 | 4.69 | 157 |
| `load_Z_GreatWall` | 6.16 | 6.33 | 5.31 | 155 |
| `load_z_vegas` | 6.07 | 6.47 | 4.32 | 164 |
| `load_z_paris` | 6.00 | 6.60 | 4.60 | 161 |
| `load_z_montreux` | 5.84 | 6.54 | 4.67 | 165 |
| `load_z_neworleans` | 5.78 | 6.08 | 4.75 | 167 |
| `load_z_ghsh_london` | 5.76 | 6.15 | 7.25 | 149 |
| The Monument (`load_z_finalbattle`) | 5.75 | 6.25 | 5.30 | 162 |
| `load_z_norway` | 5.74 | 6.26 | 5.17 | 167 |
| Rush - 2112 (`load_z_modular`) | 5.72 | 5.93 | 4.24 | 174 |
| Thorn Fortress (`load_z_epicstage`) | 5.72 | 6.13 | 4.53 | 174 |
| The Stage of Kings (`load_z_egypt`) | 5.72 | 6.18 | 6.15 | 158 |
| `load_Z_Atlantis` | 5.72 | 6.42 | 4.19 | 169 |
| CBGB's (`load_z_punkstage`) | 5.71 | 6.20 | 4.34 | 174 |
| Infernal Hall (`load_z_houseband`) | 5.71 | 6.26 | 4.55 | 175 |
| `load_z_sanfrancisco` | 5.71 | 6.58 | 5.41 | 157 |
| `load_z_NewYork` | 5.68 | 6.29 | 5.03 | 169 |
| `load_z_amazon` | 5.67 | 5.87 | 4.74 | 172 |
| `load_z_easterisland` | 5.67 | 5.78 | 5.75 | 163 |
| `load_z_Fairgrounds` | 5.66 | 6.12 | 4.79 | 170 |
| `load_z_awardshow` | 5.65 | 6.08 | 4.71 | 173 |
| `load_z_mall` | 5.65 | 6.20 | 5.13 | 173 |
| Beast Dethroned (`load_z_credits`) | 5.63 | 6.27 | 4.85 | 174 |
| `load_z_centralpark` | 5.63 | 5.95 | 5.22 | 170 |
| `load_z_carhenge` | 5.60 | 6.04 | 4.26 | 172 |
| Razorback Forest (`load_z_festival`) | 5.54 | 6.44 | 4.05 | 180 |
| `load_z_gorge` | 5.54 | 5.80 | 6.36 | 164 |
| `load_Z_Sphinx` | 5.54 | 6.33 | 4.38 | 175 |
| `load_z_Forum` | 5.53 | 6.12 | 5.77 | 161 |
| Paramourn Manor (`load_z_mansionstudio`) | 5.52 | 6.08 | 3.91 | 180 |
| `load_z_cabo` | 5.52 | 5.76 | 5.45 | 175 |
| `load_z_Metalfest` | 5.51 | 6.28 | 4.45 | 175 |
| `load_z_Tushino` | 5.51 | 6.11 | 4.90 | 176 |
| `load_z_Ballpark` | 5.49 | 5.67 | 4.20 | 177 |
| Serpent's Stronghold (`load_z_barbarian`) | 5.47 | 5.96 | 4.34 | 180 |
| `load_z_freakshow` | 5.47 | 5.98 | 5.42 | 175 |
| `load_z_subway` | 5.47 | 5.76 | 4.72 | 177 |
| Hypersphere (`load_z_cube`) | 5.41 | 6.01 | 4.66 | 181 |
| `load_Z_Donnington` | 5.38 | 6.01 | 4.04 | 179 |
| `load_z_MoP` | 5.38 | 5.72 | 5.05 | 180 |
| `load_z_cairo` | 5.37 | 5.75 | 5.65 | 174 |
| `load_z_Harbor` | 5.37 | 5.72 | 4.55 | 180 |
| `load_z_hob` | 5.37 | 5.83 | 5.32 | 178 |
| Wormhole (`load_z_visualizer`) | 5.35 | 6.05 | 4.50 | 183 |
| `load_z_tokyo` | 5.35 | 5.58 | 4.33 | 181 |
| `load_z_Justice` | 5.33 | 6.04 | 4.41 | 180 |
| `load_z_dragrace` | 5.32 | 5.94 | 4.51 | 181 |
| `load_z_meadowlands` | 5.30 | 5.72 | 4.78 | 181 |
| `load_Z_Canyon` | 5.29 | 5.88 | 4.10 | 181 |
| `load_Z_Icecap` | 5.29 | 5.49 | 5.83 | 178 |
| `load_z_mexicocity` | 5.26 | 6.34 | 5.17 | 168 |
| `load_z_IceCave` | 5.24 | 5.50 | 3.68 | 180 |
| `load_z_Military` | 5.24 | 6.06 | 5.13 | 179 |
| `load_z_dublin` | 5.19 | 5.60 | 4.95 | 185 |
| `load_z_Recordstore` | 5.06 | 5.64 | 3.94 | 191 |
| `load_z_Hotel` | 5.03 | 5.34 | 4.58 | 191 |
| `load_z_Stone` | 5.00 | 5.56 | 4.46 | 193 |
| `load_z_Castle` | 4.99 | 5.26 | 4.78 | 191 |
| `load_z_Scifi` | 4.93 | 5.35 | 4.11 | 195 |
| `load_z_goth` | 4.90 | 5.26 | 4.43 | 197 |
| `load_z_bayou` | 4.85 | 5.62 | 4.29 | 199 |
| `load_z_cathedral` | 4.82 | 5.00 | 4.39 | 197 |
| `load_z_frathouse` | 4.75 | 5.13 | 4.42 | 201 |
| `load_z_Studio2` | 4.68 | 5.14 | 3.98 | 213 |
| `load_z_space` | 4.50 | 4.53 | 4.28 | 216 |
| `load_z_soundcheck2` | 4.20 | 4.54 | 4.06 | 229 |
| `load_z_ghwt_credits` | 4.16 | 4.83 | 4.06 | 232 |
| `load_z_tool` | 2.42 | 2.53 | 3.32 | 334 |
