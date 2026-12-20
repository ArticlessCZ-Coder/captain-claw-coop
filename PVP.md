# PvP: Claw vs. Le Rauxe

The first step towards co-op: two players at one computer in the boss arena of level 2.

## Running

1. Copy `CLAW.REZ` (114 MB, from the original game) into `Build_Release/` once.
2. `sh build_win.sh` (Git Bash, needs Visual Studio Build Tools 2026).
3. `Build_Release/pvp.bat`, or `openclaw-coop.exe --pvp`.

## Controls

With two controllers connected at startup, the first controls Claw
(stick or d-pad, A to jump, X to attack) and the second controls the rival.
Both can pause with Start. With one controller, use the layout below.

| | Claw (keyboard) | Le Rauxe (Xbox controller) |
|---|---|---|
| Move | arrows | left stick / d-pad |
| Jump | Space | A |
| Attack | left Ctrl | X (slash), Y (stab, stronger) |
| Block | — | B or RB (hold), with down a low block |

Claw attacks with left Ctrl. On the ground without the magic sword he picks at random a swipe (60 %), a kick (20 %) or an uppercut (20 %). Jumping and ducking have their own swipe. Shooting with left Alt is disabled in PvP and ammunition is set to zero.

## Rules

- Both have 100 HP. Claw's health is at the top right, Raux's is the boss bar at the bottom.
- Whoever falls loses the round. Both then return to the start with full health. The score is only written to `log.txt` for now (`[PVP] ...`).
- Le Rauxe blocks only attacks from the front.

## How it works

- `--pvp` (`BaseGameApp::Initialize`) skips the menu and loads level 2.
- When the level is converted (`Converters.cpp`), the boss AI and its stager are left out. `PlayerRaux` (`CreatePlayerRauxActor`) is created in Raux's place.
- `PlayerRaux` has **the same physics body as Claw**: running, jumping and falling are computed by `PhysicsComponent` through the `ControllableComponent` interface. His own moves and animations (`/LEVEL2/ANIS/RAUX`) are handled by `RauxControllableComponent`, which reads the gamepad (`Util/Gamepad`) and also counts rounds.
- Claw's sword only hits the enemy layer, so Raux has an extra sensor ("hurtbox") in that layer. His own attack is an enemy attack on the player layer. `AreaDamageComponent` no longer hurts whoever dealt the blow.
- The players pass through each other (`ClawPhysics::VAddDynamicActor`).

## Debugging

- `Build_Release/log.txt` holds all logs. When the game crashes it also contains the call stack with functions and lines (`CrashHandler.cpp`, needs `openclaw-coop.pdb`).

## Scarlet (second player)

Run `Build_Release/pvp-scarlet.bat` or `openclaw-coop.exe --pvp-scarlet`.
The images are loaded from `Build_Release/scarlet-frames/`. If loading fails, Le Rauxe takes her place.

Scarlet attacks with **X**. On the ground the game picks one move at random for every new attack. Holding down gives priority to the low slash.

| Attack | Chance | Damage |
|---|---:|---:|
| Sabre slash | 40 % | 10 HP |
| Stab | 25 % | 15 HP |
| Quick punch | 15 % | 8 HP |
| Spinning kick | 20 % | 14 HP |

↓ holds a duck, ↓ + X does a low slash for 5 HP. X in the air always does a slash for 20 HP. Holding ↑ while standing looks up. On a ladder ↑ and ↓ set the direction. A jumps and lets go of a rope. B or RB blocks, low together with ↓. Y does nothing for Scarlet in PvP. In co-op Scarlet is meant to have the same special attacks as Claw.

Every fourth Scarlet jump has a forward flip (8 drawn poses, 24 phases of 15 ms). A jump in the opposite direction within 150 ms of running gets a backflip instead, even out of order. The jump path does not change. An attack or a hit interrupts the flip.

[Timing overview](SCARLET_ANIMATION.md) · [Animation player](Build_Release/scarlet-animations.html)

## Changelog

- **2026-12-20:** Direct PvP launches assign two connected gamepads in SDL
  order using `Gamepad::AutoAssignOnStartup`.

- **2026-12-19:** Translated to English.
- **2026-12-19:** Scarlet in PvP uses the same directional flips as in co-op.
