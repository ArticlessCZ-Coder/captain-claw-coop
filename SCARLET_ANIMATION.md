# Claw and Scarlet • animation

The [Scarlet player](Build_Release/scarlet-animations.html) uses local images from the `scarlet-frames` folder. Open the HTML to switch clips, speed and single frames.

## How to read the table

- The times come from the 54 files in `CLAW/ANIS` in the local CLAW.REZ. The engine adds topclimb, topclimbdown, freeze and highfall in ControllableComponent.cpp. For jumpdynamite, Animation.cpp overrides the original 300 ms with 60 ms.
- FPS is the number of positions in the sequence divided by its duration in seconds. It is not the monitor refresh rate. The ms column is one pass including the last frame. Zeros are original values. For held poses, jumping, falling and charging, input or physics decide the real length.
- Default keys follow ActorController.cpp. Ctrl and Alt mean the left keys. Right Ctrl switches ammunition. The alternative controls use A/D, W/S, jump on W or Space, right mouse button for melee, left for shooting and E or right Ctrl to switch ammunition.
- **Arena** includes automatic reactions. **Terrain** needs a ladder or rope. Shooting is disabled in PvP. **Archive variant** has no binding found in the current Claw controller. With the magic sword, Claw picks swipe while standing. On a ladder he pauses on the last pose when he stops.
- The previews map Claw's positions onto the original Scarlet drawings. Some phases repeat the same sprite. Alternative attacks, carrying objects, empty weapons and effects are illustrative. The preview does not run game mechanics or sounds.

| Clip | Claw trigger | Group | Frames | ms | Ø FPS | Single frames in ms |
|---|---|---|---:|---:|---:|---|
| swipe | Ctrl • on ground 60 % | Arena | 7 | 285 | 24.56 | 25 25 25 125 35 25 25 |
| duckswipe | ↓ + Ctrl | Arena | 5 | 365 | 13.70 | 50 50 200 25 40 |
| jumpswipe | Ctrl in the air | Arena | 4 | 325 | 12.31 | 50 125 75 75 |
| uppercut | Ctrl • on ground 20 % | Arena | 4 | 275 | 14.55 | 35 25 150 65 |
| kick | Ctrl • on ground 20 % | Arena | 6 | 225 | 26.67 | 25 25 25 50 50 50 |
| stand | No movement | Arena | 8 | 880 | 9.09 | 110 110 110 110 110 110 110 110 |
| walk | ← / → | Arena | 10 | 800 | 12.50 | 80 80 80 80 80 80 80 80 80 80 |
| jump | Space | Arena | 27 | 1935 | 13.95 | 55 55 55 55 55 55 55 55 55 80 80 80 80 80 80 80 80 80 80 80 80 80 80 80 80 80 80 |
| fall | Falling | Arena | 4 | 305 | 13.11 | 65 80 80 80 |
| duck | ↓ | Arena | 1 | 250 | 4.00 | 250 |
| lookup | Hold ↑ | Arena | 2 | 125 | 16.00 | 100 25 |
| land | Landing from height | Arena | 2 | 400 | 5.00 | 100 300 |
| teeter | On a platform edge | Arena | 8 | 520 | 15.38 | 65 65 65 65 65 65 65 65 |
| idle | Long inactivity | Arena | 25 | 8420 | 2.97 | 500 200 1000 200 0 0 1000 350 300 250 270 200 250 150 200 150 200 150 200 150 1800 100 200 100 500 |
| damage1 | Hit | Arena | 2 | 350 | 5.71 | 150 200 |
| damage2 | Hit | Arena | 2 | 350 | 5.71 | 150 200 |
| highfall | Long fall | Arena | 1 | 2000 | 0.50 | 2000 |
| spikedeath | Death | Arena | 3 | 3000 | 1.00 | 1000 1000 1000 |
| climb | ↑ at a ladder | Terrain | 12 | 420 | 28.57 | 35 35 35 35 35 35 35 35 35 35 35 35 |
| climbdown | ↓ at a ladder | Terrain | 12 | 420 | 28.57 | 35 35 35 35 35 35 35 35 35 35 35 35 |
| topclimb | ↑ top edge | Terrain | 7 | 385 | 18.18 | 55 55 55 55 55 55 55 |
| topclimbdown | ↓ top edge | Terrain | 7 | 385 | 18.18 | 55 55 55 55 55 55 55 |
| swing | Touching a rope | Terrain | 4 | 300 | 13.33 | 75 75 75 75 |
| pistol | Alt • pistol | Outside PvP | 9 | 700 | 12.86 | 50 50 50 50 50 150 200 50 50 |
| duckpistol | ↓ + Alt • pistol | Outside PvP | 11 | 850 | 12.94 | 75 50 125 25 50 75 100 50 200 50 50 |
| jumppistol | Jumping + Alt • pistol | Outside PvP | 4 | 275 | 14.55 | 50 75 75 75 |
| magic | Alt • magic | Outside PvP | 3 | 425 | 7.06 | 75 100 250 |
| jumpmagic | Jumping + Alt • magic | Outside PvP | 4 | 350 | 11.43 | 50 200 50 50 |
| duckmagic | ↓ + Alt • magic | Outside PvP | 2 | 400 | 5.00 | 200 200 |
| predynamite | hold Alt • dynamite | Outside PvP | 7 | 33025 | 0.21 | 75 75 75 400 300 100 32000 |
| postdynamite | release Alt • dynamite | Outside PvP | 2 | 275 | 7.27 | 75 200 |
| duckpredynamite | ↓ + hold Alt • dynamite | Outside PvP | 1 | 4000 | 0.25 | 4000 |
| duckpostdynamite | ↓ + release Alt • dynamite | Outside PvP | 1 | 200 | 5.00 | 200 |
| jumpdynamite | Jumping + Alt • dynamite | Outside PvP | 1 | 300 | 3.33 | 300 |
| emptypistol | No ammo • Alt • pistol | Outside PvP | 6 | 550 | 10.91 | 50 50 75 250 75 50 |
| duckemptypistol | No ammo • ↓ + Alt • pistol | Outside PvP | 7 | 625 | 11.20 | 75 50 125 75 200 50 50 |
| emptyjumppistol | No ammo • Jumping + Alt • pistol | Outside PvP | 2 | 250 | 8.00 | 50 200 |
| emptymagic | No ammo • Alt • magic | Outside PvP | 2 | 400 | 5.00 | 150 250 |
| emptyjumpmagic | No ammo • Jumping + Alt • magic | Outside PvP | 5 | 350 | 14.29 | 50 50 150 50 50 |
| duckemptymagic | No ammo • ↓ + Alt • magic | Outside PvP | 1 | 400 | 2.50 | 400 |
| emptydynamite | No ammo • Alt • dynamite | Outside PvP | 4 | 625 | 6.40 | 75 75 75 400 |
| duckemptydynamite | No ammo • ↓ + Alt • dynamite | Outside PvP | 1 | 400 | 2.50 | 400 |
| emptyjumpdynamite | No ammo • Jumping + Alt • dynamite | Outside PvP | 1 | 300 | 3.33 | 300 |
| freeze | Frozen | Outside PvP | 1 | 500 | 2.00 | 500 |
| falldeath | No own binding | Archive variant | 2 | 150 | 13.33 | 150 0 |
| lift | No own binding | Archive variant | 2 | 500 | 4.00 | 250 250 |
| lift2 | No own binding | Archive variant | 1 | 50 | 20.00 | 50 |
| liftwalk | No own binding | Archive variant | 4 | 700 | 5.71 | 150 150 250 150 |
| ducklift | No own binding | Archive variant | 2 | 500 | 4.00 | 250 250 |
| throw | No own binding | Archive variant | 2 | 350 | 5.71 | 150 200 |
| climbidle | No own binding | Archive variant | 2 | 1458 | 1.37 | 560 898 |
| powerupswipe | No own binding | Archive variant | 8 | 286 | 27.97 | 25 25 25 1 125 35 25 25 |
| duckpowerupswipe | No own binding | Archive variant | 6 | 366 | 16.39 | 50 50 1 200 25 40 |
| jumppowerupswipe | No own binding | Archive variant | 5 | 326 | 15.34 | 50 1 125 75 75 |
| ninjakick | No own binding | Archive variant | 6 | 225 | 26.67 | 25 25 25 50 50 50 |
| quickland | No own binding | Archive variant | 1 | 25 | 40.00 | 25 |
| punch | No own binding | Archive variant | 3 | 135 | 22.22 | 35 50 50 |
| duckattack | No own binding | Archive variant | 4 | 340 | 11.76 | 40 225 50 25 |

## Scarlet in single player

`SoloScarlet` in `ControllableComponent.cpp` maps 58 clips, following
`scarlet-animations.html`, onto the existing Scarlet drawings. The frame
index in player 1's running animation picks the drawing. The original solo
controller still decides attack length, hit timing, ammunition and
collisions. `RenderComponent.h` separates the displayed drawing from the
image the game logic uses, so the mirrored orientation of the Scarlet
drawings does not change the knockback direction after a hit. `ScarletFlip.h`
shares the flip phases between the solo player and the second player in
co-op and PvP.

## Scarlet's flip direction

In solo, co-op and PvP every fourth jump starts a forward flip. If Scarlet
was running on the ground and jumps off in the opposite direction within
150 ms, she does a backflip regardless of the jump count. Such a jump also
counts towards the four. On a vertical jump the direction she faces is used.

In `RauxControllableComponent.cpp`, `ReadInput` tracks the last ground
movement in both directions. `VOnStartJumping` picks the flip direction and
stores the sprite orientation at take-off. `UpdateScarlet` uses drawings
30–37 and 24 phases of 15 ms (360 ms in total). A forward flip goes through
angles from 360° to 0°, a backflip from 0° to 360°. Air control changes the
path without turning the drawing during the flip. An attack or a hit
interrupts the animation. The log shows `[SCARLET]` with the kind of flip
and its direction.

## Differences for Scarlet

X on the ground picks a slash (40 %), a stab (25 %), a punch (15 %) or a kick (20 %). Scarlet's stab lasts 375 ms (50, 50, 175, 50, 50 ms). The lunge hits at 100 ms. The punch uses the timing of Claw's uppercut. ↓ + X forces a low slash, X in the air a jumping slash. Blocks and the flip stay Scarlet's own moves. The first player controls the camera. In PvP the death sequence ends with a round reset after three seconds. The player shows the mapping by the length of Claw's clips, so the timing of transitions driven by physics and by the round reset may differ.

## Changelog

- **2026-12-20:** Solo Scarlet uses the co-op throw poses on the pistol ANI timeline, with a sword swish at release.

- **2026-12-20:** Co-op knives reuse poses 26/96 standing, 22/45 low and 46/98 airborne. Release starts at 150/275/50 ms respectively and lasts 145 ms. Recovery ends at 650/825/275 ms.

- **2026-12-19:** Translated to English and renamed from `SCARLET_ANIMACE.md`.
- **2026-12-19:** Solo Scarlet maps her drawings onto player 1's 58 clips
  and uses the same directional flip as the second player.
- **2026-12-19:** Added a forward flip in the jump direction and a backflip
  after a quick change of direction.
