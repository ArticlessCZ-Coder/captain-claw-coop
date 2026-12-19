# Captain Claw Coop

![Captain Claw Coop](artwork/captain-claw-coop-github.jpg)

Tento repozitář rozšiřuje OpenClaw o hru pro dva hráče: [PvP aréna](PVP.md),
[lokální co-op Claw + Scarlet](COOP.md), později online co-op přes P2P.
Pravidla pro přispěvatele (dokumentace, testy, commity) jsou v [AGENTS.md](AGENTS.md).

Níže je původní README forku pro Miyoo Mini, ze kterého projekt vychází.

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
