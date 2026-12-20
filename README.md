# Captain Claw Coop

![Captain Claw Coop](artwork/captain-claw-coop-github.jpg)

A fan-made, non-commercial two-player extension of
[OpenClaw](https://github.com/pjasicek/OpenClaw), the open-source
reimplementation of *Captain Claw* (Monolith, 1997). Claw gets a partner:
**Scarlet**, a sharp-tongued fox with a sword, throwing knives, magic and dynamite.

## Features

- **[Windows updater](UPDATES.md)**: close the game and run Update.exe to
  install a newer GitHub playtest release while keeping saves and settings.
- **Controller-only play**: navigate menus with either gamepad. Press A to
  claim a hero in solo or local co-op, or Enter to use the keyboard.
- **Local co-op campaign**: two gamepads or a keyboard and a gamepad,
  levels 1-11 with shared lives, magic, dynamite and treasure.
- **Scarlet's throwing knives** in solo, local and online co-op replace her pistol.
  She carries three and recovers one every four seconds, even while using another weapon.
- **Co-op camera** in the style of modern 2D Mario games: a shared view, and
  a player who falls behind floats back in a bubble.
- **Voices**: Scarlet has her own voice lines, and she and Claw talk to
  each other in short conversations. They take turns and never talk over
  each other.
- **Single Player as Claw or Scarlet**, chosen from the main menu.
- **PvP arena**: Claw against Le Rauxe or Scarlet.
- **Gamepad menus**: stick or d-pad to move, A to confirm, B to go back,
  Start to pause.
- **[Online co-op beta](ONLINE.md)** on Windows: share one short code in
  Multiplayer → Online Coop. The host plays Claw and chooses a level.
  Scarlet joins over WebRTC. If a direct connection fails, both clients
  automatically try an encrypted relay within the free service limits.
  Press F3 or click the right stick to show the build, role and round-trip
  time. No player accounts are required.

## Running it

You need your own copy of the original game: `CLAW.REZ` goes into
`Build_Release/` and is never part of this repository. Build on Windows with
Visual Studio Build Tools from Git Bash (`sh build_win.sh`), then start
`Build_Release/openclaw-coop.exe` and choose **Multiplayer > Local Coop**.
For online builds also run `& .\online\build.ps1` from PowerShell with Go
1.27.5 installed. Keep the companion, its notices and online-service.txt
beside the game. Players using the complete build need no developer tools.

## Documentation

Detailed documentation:

| File | Topic |
|---|---|
| [COOP.md](COOP.md) | Local co-op: controls, rules, camera, bubble, HUD, code map |
| [PVP.md](PVP.md) | PvP arena, Windows build |
| [ONLINE.md](ONLINE.md) | Online co-op: plan and current state |
| [SCARLET_VOICE.md](SCARLET_VOICE.md) | Scarlet's voice lines |
| [DIALOGUES.md](DIALOGUES.md), [DIALOGUE_RULES.md](DIALOGUE_RULES.md) | Claw and Scarlet conversations |
| [SCARLET_ANIMATION.md](SCARLET_ANIMATION.md) | Scarlet's animation timing |
| [SCARLET_MECHANICS.md](SCARLET_MECHANICS.md) | Scarlet's own mechanics |
| [PHYSICS.md](PHYSICS.md) | Player collision body and small steps |
| [AGENTS.md](AGENTS.md) | Rules for contributors, human or AI |

## Credits

- **Scarlet** (sprites in `Build_Release/scarlet-frames/`), the local co-op
  logic and the **artwork** in `artwork/` were created by Codex (OpenAI) for
  this project.
- **Code** by Codex and Claude Code (Anthropic), directed by the project
  owner.
- **Voices**: Scarlet's lines and Claw's new lines were generated with
  ElevenLabs (Creator plan) by the project owner. Claw's new lines use a
  voice cloned from the original game. Both are fan work. If a rights holder
  objects, the files will be taken down.
- *Captain Claw* and its data belong to their rights holders. The original
  game data is not included here.

Below is the README of the Miyoo Mini fork this project started from.

---

# OpenClaw — Miyoo Mini fork

This is a fork of [OpenClaw](https://github.com/pjasicek/OpenClaw), the
open-source reimplementation of *Captain Claw* (Monolith, 1997), carrying the
engine changes needed to run it on the **Miyoo Mini / Miyoo Mini Plus** under
OnionOS.

It is published separately because OpenClaw is GPLv3: the port ships a compiled
binary, so these modified sources have to be available.

| | |
|---|---|
| **Play the port** | [captain-claw-miyoo](https://github.com/ArticlessCZ-Coder/captain-claw-miyoo) — SD card package, install instructions, build system |
| **What was changed here** | [MIYOO_PORT.md](MIYOO_PORT.md) |
| **Why it was changed** | the engineering log in the port repository |
| **Upstream project** | [pjasicek/OpenClaw](https://github.com/pjasicek/OpenClaw) |
| **Upstream's own README** | [README-upstream.md](README-upstream.md) |

This repository is **not** built on its own — it cross-compiles in Docker
against the device's own SDL2, driven from the port repository.

The port was built by [ArticlessCZ-Coder](https://github.com/ArticlessCZ-Coder)
together with [Claude](https://claude.com/claude-code) (Anthropic), which wrote
most of these changes; all of them were directed and verified on real hardware
by the maintainer, which is where nearly every bug was actually found.

In short, the changes are: memory reductions for a 100 MB device, a
resource-cache use-after-free that corrupted every sprite once the cache filled,
death-handling and save-file robustness fixes, null dereferences that upstream
guards only with `assert()` (dropped in Release builds), handheld input, and
crash/hang diagnostics that stay in the shipped build. Everything platform-specific
sits behind `#ifdef MIYOO_MINI`, so other platforms build as before.
