# Captain Claw Coop: rules for everyone who contributes

These apply to people and to AI agents. Codex reads this file (`AGENTS.md`)
directly, Claude Code through `CLAUDE.md`, which only imports it. The rules
change only here. The project owner requires **careful documentation of
every change**. Work without it is not finished.

Project goal: OpenClaw (the C++ port of Captain Claw) → PvP arena → local
co-op → online co-op over P2P (the host runs the game, TURN as a fallback).

## Language

- **Everything in the repository is in English** (owner's decision,
  2026-12-19): documentation, `README.md` files, code comments, commit
  messages, the repository description, release titles and notes. Anything
  pushed to GitHub is public, so it has to read for an international
  audience.
- **Talk to the owner in Czech.** Replies, questions and handover summaries
  for the owner are in Czech; the files they are about stay English.
- When you add a feature players will see, add it to the **Features**
  section of `README.md` as well.

## Where things are described

| File | Contents |
|---|---|
| [README.md](README.md) | Project overview, features, credits |
| [COOP.md](COOP.md) | Local co-op Claw + Scarlet: running, controls, rules, camera and bubble, architecture, tests |
| [PVP.md](PVP.md) | PvP arena (Le Rauxe / Scarlet), Windows build |
| [SCARLET_ANIMATION.md](SCARLET_ANIMATION.md) | Timing of Claw's animations and how Scarlet follows them |
| [SCARLET_VOICE.md](SCARLET_VOICE.md) | Scarlet's voice lines: texts, file names, conversion, when the game plays them |
| [DIALOGUES.md](DIALOGUES.md) | Claw and Scarlet conversations: texts and file names to record |
| [DIALOGUE_RULES.md](DIALOGUE_RULES.md) | When and in what order the game plays the conversations |
| [UPDATES.md](UPDATES.md) | Windows updater, release layout and recovery |
| [ONLINE.md](ONLINE.md) | Online co-op, current handover status between agents, next step, tests and operation |
| [SCARLET_MECHANICS.md](SCARLET_MECHANICS.md) | Scarlet's own mechanics: stats, dodge, parry, knives |
| [PHYSICS.md](PHYSICS.md) | Player collision body, stepping over small lips between tiles, seam test |
| [MIYOO_PORT.md](MIYOO_PORT.md) | Changes inherited from the Miyoo Mini fork |
| `build_win.sh` | Windows build (VS Build Tools 2026, 32-bit) |
| `test-coop.ps1` | Co-op smoke test over levels 1–11 |
| `tools/convert_scarlet_voice.py` | Converts voice recordings to the game's format (see SCARLET_VOICE.md, DIALOGUE_RULES.md) |
| `assets-src/` | Source files of assets (voice MP3s) the game data is made from |
| `artwork/` | Project illustration (README, GitHub preview). Made by Codex, see `artwork/README.md` |

## Required for every change

1. **Documentation for people.** Every change of behaviour, controls,
   launch parameters or save format goes into the matching `.md`. A new
   feature without its own document gets a new `.md` and a row in the table
   above. Describe *what* it does and *why*, including the numbers (damage,
   times, distances) and where in the code they live.
2. **Changelog.** At the end of the document touched (section "Changelog")
   add the date and one or two sentences about the change.
3. **Code comments.** Every new class, struct, field and non-trivial
   function has a comment explaining its purpose and reason, not a
   restatement of the code. Magic numbers get a named constant or a comment
   with their origin (e.g. "from CLAW/ANIS", "measured in game"). When you
   change code, fix any comment that stopped being true.
4. **Logging.** Log important game events with a prefix (`[COOP]`,
   `[PVP]`, `[VOICE]`, …), so they can be checked from
   `Build_Release/log.txt` and by tests.
5. **Verify before committing.**
   - `sh build_win.sh` passes without errors.
   - Co-op: `& .\test-coop.ps1` passes all levels (run it with `&`, not
     `powershell -File`, or `-Levels 1,2` is read as 12).
   - Whatever a script cannot verify (gamepad controls, how a fight feels),
     report as **not verified** in the handover. Do not claim it works.
6. **Commits.** Small and on one topic, in the repository's style: the first
   line says what changed for players or developers, the body explains why.
   Commit your own changes, documentation included, after every verified
   step. In shared files stage only your own edits. Never push or create a
   remote repository without the owner's consent.
7. **Handover.** At the end of the work summarise for the owner (in Czech):
   what changed, where it is documented, what was tested and how, what is
   still open.

## Online co-op handover

When working on online co-op, start with the "Handover" section in
[ONLINE.md](ONLINE.md). Record that you are taking over a phase and which
files. After every working step, test, change of decision, newly found
blocker and before interrupting work, update the status at the top, the
phase line and the short changelog. State the exact next step, so Codex or
Claude can carry on without reading the previous conversation.

## Technical principles

- Co-op state belongs in `CoopSession` (`Engine/GameApp/Coop.h`). IDs and
  values only, no pointers to actors. It is the future network state, so
  nothing may hide elsewhere.
- Keep co-op and PvP branches behind `Coop().enabled` / `IsPvP()`, so the
  solo game stays unchanged.
- Some files have CRLF line endings (e.g. `ActorFactory.cpp`,
  `AreaDamageComponent.cpp`). `sed -i` in Git Bash turns them into LF and the
  diff then changes every line. Edit them with an editor or Python and check
  `git diff --stat`.
- During tests the game starts `MidiProc.exe`, which keeps running after the
  game is killed. Stop only processes you started yourself (by PID or path).
- `CLAW.REZ` (114 MB, the original game's copyrighted data) never goes into
  git.
- For new graphics and sound assets record their origin and licence in the
  documentation.
