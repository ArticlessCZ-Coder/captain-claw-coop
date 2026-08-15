# Miyoo Mini port of OpenClaw

This is a fork of [OpenClaw](https://github.com/pjasicek/OpenClaw) with the
engine changes needed to run on the Miyoo Mini / Miyoo Mini Plus under OnionOS.

It exists as a separate repository because OpenClaw is GPLv3: the port ships a
compiled binary, so the modified sources have to be published too.

**The packaging, build system and documentation live in the main port
repository** — this repository is only the engine.

## What was changed

All of it is behind `#ifdef MIYOO_MINI` where the behaviour differs from
upstream, so the code still builds for other platforms.

- **Memory.** The device has 100 MB of RAM. Wholesale `VPreload` of `/CLAW/*`,
  `/GAME/*`, `/STATES/*` and `/LEVELn/*` is skipped (the actor loop lazy-loads
  what it needs), and the raw level data is released once the XML tree is built.
- **Startup and gameplay stalls.** Level sounds and the small level-agnostic
  effect sprites (explosions, pickup points, hit sparks, HUD digits) are warmed
  during the loading screen, which is where the mid-gameplay hitches came from.
- **A resource-cache use-after-free.** The level palette is handed out as a raw
  pointer into a cache entry that nothing ever re-fetches, so it was the first
  thing evicted when the cache filled — after which every sprite decoded its
  colours out of freed memory. Its handle is now pinned while in use.
- **Save robustness.** Health is signed in the engine and unsigned in the
  checkpoint struct, so a death could write `4294967295` and `std::stoi` would
  then throw at startup, before the menu, with no way for a player to recover.
  Health is clamped when saving and save values are parsed without exceptions.
- **Death handling.** Physics callbacks no longer cancel a death in progress
  (drowning could be "run out of"), and the last life no longer respawns behind
  the GAME OVER screen.
- **Null dereferences reachable at runtime** in the Box2D contact listener and
  the enemy AI, which upstream guards with `assert()` — dropped in Release.
- **Timestep clamp**, so a long stall cannot advance the world far enough for
  actors to tunnel through floors.
- **Input**, for a handheld with no keyboard: START opens the pause menu, SELECT
  acts as Escape in menus, holding MENU quits.
- **Diagnostics that stay in the shipped build** because they cost nothing until
  something breaks: a crash handler that writes a symbolisable report on a fatal
  signal, a build id baked in from `git describe`, and a watchdog that turns a
  hung main loop into a crash report.

The reasoning behind each of these — including the several wrong diagnoses along
the way — is in the engineering log in the main port repository.

## Building

Not standalone: see the build instructions in the main port repository. It
cross-compiles in Docker against the device's own SDL2.
