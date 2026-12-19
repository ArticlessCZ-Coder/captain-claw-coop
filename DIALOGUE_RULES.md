# Claw and Scarlet conversations: when the game plays them

Status: **wired up and recorded** (all 31 conversations). The lines and file
names are in [DIALOGUES.md](DIALOGUES.md). The game skips a conversation
whose recording is missing. Conversations run only in co-op.

The owner picked two groups: situations the game already recognises, and
small new detections. The game rules do not change. Hitting your partner
still does nothing and has no line either.

## Files and format

- Source MP3s in `assets-src/duo-voice/`, game WAVs in
  `Build_Release/duo-voice/`. Same format as the other lines: WAV, 8-bit
  unsigned, mono, 22,050 Hz. Convert both folders at once:
  `uv run --with av --with numpy python tools/convert_scarlet_voice.py`.
  The converter reports unknown file names.
- Name: `<scenario>_<NN>_<who>`. Lines with the same `NN` belong together.
- Where Claw answers with an original line, the table gives its number
  from `/CLAW/SOUNDS/`.

## Situations the game already recognises

| Scenario | When | Order |
|---|---|---|
| `idle_reply` | Claw says an original line while idle: 01 = 1055, 02 = 1110038, 03 = 1057, 04 = 1110037, 05 = 1110057, 06 = 1056. Chance 60 %. | Claw (original), Scarlet |
| `idle_banter` | instead of Scarlet's usual idle line, chance 50 % | Scarlet, Claw |
| `level_start` | start of a level, instead of `coop_level_start` (800 ms after Claw lands) | 01, 03: Scarlet, Claw. 02: Claw, Scarlet |
| `level_end` | end of a level, instead of `coop_level_end` (after 500 ms) | Scarlet, Claw |
| `claw_fell` | Claw dies on a deadly surface (pit, tar, water), 700 ms after death | Scarlet at once, Claw once he stands at the checkpoint (waits at most 15 s) |
| `boss_down` | boss defeated, after 1200 ms | Scarlet, Claw. In 01 Claw's original 1110033 "Haha!" |

Line 1055 ("Mirror, mirror…") was disabled in the original code. In co-op
Claw says it again so Scarlet can answer it. In solo it stays disabled.

## Small new detections

| Scenario | When | Order |
|---|---|---|
| `saved` | one player kills an enemy that was attacking and whose closest target was the other player. After 300 ms. | 01, 02: Scarlet saved Claw (Scarlet, Claw). 03, 04: Claw saved Scarlet (Claw, Scarlet) |
| `kill_steal` | one player hit an enemy and the other finished it within 3 s. Chance 50 %, after 300 ms. | 01, 02: Claw stole it (Scarlet, Claw; in 01 Claw's original 1110058 "Touché!"). 03: Scarlet stole it (Claw, Scarlet) |
| `combo` | both hit the same enemy within 500 ms, only once per enemy. No score bonus. | Scarlet, Claw. In 01 Claw's original 1110033 "Haha!" |
| `partner_low` | health drops from 25 or more to below 25 (not death) | 01, 02: Claw hurt (Scarlet, Claw). 03: Scarlet hurt (Claw, Scarlet) |
| `personal_space` | both on a rope or ladder for a second, at most 64 px apart horizontally and 160 px vertically. Again only after they separate. | Scarlet, Claw |

When a kill conversation starts, the kill lines (Claw's and Scarlet's) are
not played, so they don't talk over it.

## Playback rules

- A conversation runs through `ScarletVoice` (voices take turns, the
  exclamation mark sits above whoever speaks). The second line starts
  250 ms after the first ends (`TURN_GAP_MS`), and the same pause follows
  the end of the conversation.
- During a conversation `ScarletVoice::IsSpeaking()` returns true. Neither
  other Scarlet lines nor Claw's lines break in. The exception is Claw's
  short grunts when hit.
- **Events** (`level_start`, `level_end`, `claw_fell`, `boss_down`)
  interrupt whatever is being said, have no cooldown and don't count
  towards the shared limit.
- **Other scenarios** start only in silence, have their own cooldown (30 s
  for `saved`, `kill_steal`, `combo`, 60 s for the rest), and at least 20 s
  must pass between the starts of two such conversations.
- The same `NN` is not played twice in a row when there is a choice.
- The death of either player cancels the conversation, as does loading a
  level.
- A line that cannot start within 4 s of its time (15 s for `claw_fell`)
  drops the whole conversation.
- If any line's recording is missing, the conversation is never picked.
- Log: `[VOICE] conversation <scenario>_<NN>`, then each line with its time
  and length, or `cancelled` / `dropped`.

## Where it is in the code

| Where | What |
|---|---|
| `GameApp/ScarletVoice.*` | `Converse`, `InConversation`, `CancelConversation`, `NoteClawDeath`. The `EXCHANGES` table (each conversation, who starts, which original Claw line), cooldowns and times as named constants. The reply to a Claw line starts in `NoteSoundPlayed`. |
| `Actor/Components/RauxControllableComponent.cpp` | `level_start`, `idle_banter`, `boss_down` (`BossFightEndedDelegate`), `UpdateConversations` (`partner_low`, `personal_space`), cancelling on Scarlet's death. |
| `Actor/Components/ControllableComponent.cpp` | Line 1055 in co-op, `NoteClawDeath` when Claw dies. |
| `Actor/Components/EnemyAI/EnemyAIComponent.cpp` | `NoteCoopHit` (`combo`), `NoteCoopKill` (`saved`, `kill_steal`). |
| `Actor/Components/PickupComponents/PickupComponent.cpp` | `level_end`. |
| `tools/convert_scarlet_voice.py` | Converts `assets-src/duo-voice/` and checks names (`DUOS`). |

## Later (not done for now)

These change gameplay; each needs its own decision by the owner:

- **Treasure race:** the game counts each player's treasure and a
  conversation about the winner plays at the end of the level.
- **Jumping off the partner's head:** Scarlet bounces off Claw's head,
  Mario style.
- **Reviving Claw:** Scarlet has a few seconds to reach the fallen Claw and
  save his life.

## Changelog

- **2026-12-19:** Translated to English and renamed from
  `DIALOGY_PRAVIDLA.md`.

- **2026-12-19:** The owner's recordings converted into
  `Build_Release/duo-voice/` (53 files). Verified with the real recordings:
  `level_start`, `idle_banter` and `idle_reply` (Scarlet answered
  "Mirror, mirror…" 254 ms after Claw). The combat scenarios, `claw_fell`,
  `boss_down`, `partner_low`, `personal_space` and `level_end` are not
  verified yet; they need a game with a gamepad.

- **2026-12-19:** Conversations wired into the game (both chosen groups).
  Verified with placeholder recordings from Windows speech synthesis,
  deleted after the test: `level_start` and `idle_banter` ran with a 250 ms
  pause between lines. The other scenarios are not verified yet.

- **2026-12-19:** Rules separated from the lines to record (DIALOGUES.md).
  The owner picked situations the game already recognises and small new
  detections. `combo` gives no score bonus, so it doesn't change the rules.
