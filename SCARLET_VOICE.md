# Scarlet's voice lines

Scarlet's lines. She is smart, sarcastic and bold. The lines are in English,
as Claw and all the enemies speak English in the game.

All 49 lines are recorded and the game plays them (section "In the game" at
the end). The MP3 sources are in `assets-src/scarlet-voice/`, the game's WAV
files in `Build_Release/scarlet-voice/`.

**Origin of the voice:** the recordings were made by the project owner with
ElevenLabs speech synthesis (2026-12-19) on the paid Creator plan. Paid
ElevenLabs plans include a commercial licence for the generated audio, so
the lines may be published and even used commercially. The texts come from
this document.

## Where it comes from

Each group matches one situation in which Claw speaks. Each lists the sound
in `CLAW.REZ` (`/CLAW/SOUNDS/...`), the constant in `SoundStrings.h` and
what Claw says. Claw's lines were transcribed from the original WAV files
with Whisper (model `small.en`), not from memory. A transcription marked (?)
is uncertain.

When Claw speaks (`ControllableComponent.cpp`):

- **melee kill:** after he kills an enemy with the sword, one of the lines
  is picked at random,
- **shot:** on a pistol shot, with a 33 % chance,
- **dynamite:** on a dynamite throw, with about an 11 % chance,
- **power-up:** when he picks up a sword,
- **hurt:** when he is hit,
- **idle:** when the player does nothing for a while.

An exclamation mark shows above Claw (`m_pExclamationMark`) while a line
plays.

Scarlet's character in practice:

- **Smart:** she comments on what she sees and knows things before others.
- **Sarcastic:** she teases Claw as an equal partner and treats enemies as
  amateurs. Never mean, just sharp.
- **Bold:** she enjoys a fight, danger amuses her, she does not complain.

She is a fox (going by the drawings in `scarlet-frames/`), Claw is a cat. A
few lines build on that.

---

## Melee kill

Claw (`SOUND_CLAW_KILL_MELEE1–6`, `LAND_LOVER1/2`): 1001 "Haha! Take that!",
1004A "Scallywag!", 1004B "Scatterag!" (?), 1010 "Chew on that!",
1110058 "Touché!", 1110059 unintelligible (?), 1007A/B "Landlubber!"

| Scarlet |
|---|
| Was that your best? Pity. |
| Lesson's over. |
| Too slow, too loud, too bad. |
| Next time, bring a sharper friend. |
| Down you go, sweetheart. |
| Bilge rat! |
| Touché — and goodbye. |

## Pistol shot

Claw (`SOUND_CLAW_KILL_PISTOL1`, 1003): "Eat lead!"

| Scarlet |
|---|
| Should've ducked. |
| Faster than your sword, darling. |
| Bang. Class dismissed. |

## Dynamite throw

Claw (`SOUND_CLAW_SCREW_ALL_THIS`, 1009): transcribed as "Who owned this?!"
(?), going by the constant's name more likely "Screw all this!".

| Scarlet |
|---|
| Subtlety is overrated. |
| Stand back. Or don't. |
| Fine — the loud way! |

## Magic

Claw (`SOUND_CLAW_MAGIC_CLAW`, 1002): "Magic Claw!" (transcribed as "Magic
Floor!")

| Scarlet |
|---|
| A little sorcery! |
| Abracadabra — you're done. |

## Swords (power-ups)

Claw (`SOUND_CLAW_PICKUP_FIRE/FROST/LIGHTNING_SWORD`, 1110001/012/022):
"Yes, Fire Sword!", "Haha! Frost Sword!", "Ha ha! Lightning Sword!"

| Sword | Scarlet |
|---|---|
| fire | Now we're cooking! |
| frost | Chill out, boys — frost blade! |
| lightning | A storm in my hand. Lovely. |

## Joy and success

Claw (`SOUND_CLAW_WOOHOO` 1021 "Whoa!", `SOUND_CLAW_HAHA` 1110033 "Haha!",
`SOUND_CLAW_YES_LONG/SHORT` 1110063/064 "Yes!")

| Scarlet |
|---|
| Ha! Easy. |
| Oh, I'm good. |
| Mine! |
| Yes! |

## Hurt

Claw (`SOUND_CLAW_TAKE_DAMAGE1–4`, 1110048–051): short grunts ("Oh!", "Go!")

| Scarlet |
|---|
| Ow! |
| Rude! |
| Lucky shot! |
| Hey! |

## Refusal

Claw (`SOUND_CLAW_NOT_THIS_CAT_JACK`, 1062): "Not this cat, Jack." Not used
in the OpenClaw code yet.

| Scarlet |
|---|
| Not this fox, pal. |
| Nice try. Really. No. |

## Idle

Claw (`SOUND_CLAW_IDLE1–12`):

- 1054 "Don't waste my time!"
- 1055 "Mirror, mirror on the wall, who's the handsomest cat of all?"
- 1056 "Hello! I'm in the middle of an adventure here!"
- 1057 "I don't have all day."
- 1058 "Excuse me, I have someplace to go."
- 1110035 "Hello!"
- 1110037 "I'm not getting any younger!"
- 1110038 "At least bring me something back from the kitchen."
- 1110043 "I'm growing impatient!"
- 1110045 "I'm waiting."
- 1110056 "The gems won't find themselves!"
- 1110057 "The amulet awaits."

| Scarlet |
|---|
| Mirror, mirror... never mind. I already know. |
| Are we sightseeing or plundering? |
| Tick-tock, Captain. |
| Treasure doesn't steal itself. |
| If you're making tea, mine's with rum. |
| I've had sword fights shorter than this pause. |
| Hello? Still breathing over there? |
| Wake me when the adventure starts. |
| That amulet won't wait for your nap. |

## Co-op only

Situations Claw does not have, because they came with the second player
(see [COOP.md](COOP.md)).

| Situation | Scarlet |
|---|---|
| bubble, left behind | Wait for me, you overgrown kitten! |
| bubble, left behind | Fine, I'll float. Don't you dare laugh. |
| bubble from the Back button | Taxi! |
| revive after death | Did you miss me? Of course you did. |
| bubble pops | And I'm back. Try to keep up. |
| Claw dies | Captain! Get up, you're embarrassing us. |
| Claw picks up big treasure | Half of that is mine, by the way. |
| Claw picks up treasure in front of her | Rude. I saw it first. |
| boss intro | Big, ugly and slow. My favourite. |
| checkpoint | Progress. How novel. |
| level start | Let's go break something valuable. |
| level end | Same time tomorrow, Captain? |

## Files

From recording to game:

1. Save the MP3 (or WAV, OGG, FLAC) in `assets-src/scarlet-voice/`.
2. From the repository root run:

   ```
   uv run --with av --with numpy python tools/convert_scarlet_voice.py
   ```

3. The script writes WAV files to `Build_Release/scarlet-voice/` in the
   format of Claw's lines in `CLAW.REZ`: 8-bit unsigned PCM, mono,
   22,050 Hz. Along the way it trims silence at the start and end and
   levels the volume (peak at −1 dBFS).
4. It flags unknown names with `?`.

A file is named `name.mp3` (one take) or `name_01.mp3` to `name_20.mp3`
(several takes; the game picks at random and never plays the same one twice
in a row). The numbers follow the order of the rows in the tables above.

| Name | Group |
|---|---|
| `kill_01` … `kill_07` | Melee kill |
| `pistol_01` … `pistol_03` | Pistol shot |
| `dynamite_01` … `dynamite_03` | Dynamite throw |
| `magic_01`, `magic_02` | Magic |
| `sword_fire`, `sword_frost`, `sword_lightning` | Swords |
| `joy_01` … `joy_04` | Joy and success |
| `hurt_01` … `hurt_04` | Hurt |
| `refuse_01`, `refuse_02` | Refusal |
| `idle_01` … `idle_09` | Idle |
| `coop_bubble_01`, `coop_bubble_02` | bubble, left behind |
| `coop_taxi` | bubble from the Back button |
| `coop_revive` | revive after death |
| `coop_pop` | bubble pops |
| `coop_claw_down` | Claw dies |
| `coop_treasure` | Claw picks up treasure |
| `coop_snatched` | Claw picks up treasure right next to her |
| `coop_boss` | boss intro |
| `coop_checkpoint` | checkpoint |
| `coop_level_start` | level start |
| `coop_level_end` | level end |

## In the game

`ScarletVoice` (`Engine/GameApp/ScarletVoice.*`) plays the lines. How it
works:

- The files are looked up at the first line. The log gets
  `[VOICE] Scarlet has N recorded lines`.
- Every line played is logged as `[VOICE] Scarlet: <file>`.
- While one line plays, no other starts. She never talks over herself.
- Only one line can be delayed at a time. Delays keep her from talking over
  Claw.
- The volume is 220. Claw uses 200 to 260.
- The files are read from disk, not from `CLAW.REZ`: `WavResourceLoader`
  takes a path without a leading `/` as a file next to the game.
- Le Rauxe does not speak in the PvP arena; only Scarlet has lines.

| Line | When | Chance | Delay | Where in the code |
|---|---|---|---|---|
| kill | she kills an enemy in melee | 36 % (as Claw) | — | `EnemyAIComponent::VOnHealthBelowZero` |
| pistol | retired in co-op | never for knives | — | reserved |
| magic | standing magic shot | 33 % | — | `UpdateRanged` |
| dynamite | standing dynamite throw | 11 % (as Claw) | — | `UpdateRanged` |
| refuse | shooting without ammo | 50 % | — | `UpdateRanged` |
| sword_* | Claw picks up a sword | 100 % | 1.3 s, after Claw's line | `ClawGameLogic` (power-up mirroring) |
| joy | she picks something up herself, except health | 25 % for treasure, 15 % otherwise | — | `PickupComponent::SayPickupLine` |
| hurt | hit | 60 % | — | `VOnHealthChanged` |
| idle | gamepad connected, 15 s without input, standing | 100 % | — | `ReadInput` |
| coop_bubble | bubble, left off-screen | 100 % | — | `StartBubble` |
| coop_taxi | bubble from the Back button | 100 % | — | `StartBubble` |
| coop_revive | back after death | 100 % | — | `StartBubble` |
| coop_pop | bubble pops | 50 % | — | `EndBubble` |
| coop_claw_down | Claw dies | 100 % | 0.9 s | `ClawDiedDelegate` |
| coop_treasure | Claw picks up treasure far from her | 5 % | 0.4 s | `PickupComponent::SayPickupLine` |
| coop_snatched | Claw picks up treasure within 160 px of her | 30 % | 0.4 s | `PickupComponent::SayPickupLine` |
| coop_boss | boss intro | 100 % | 1.5 s | `BossStagerTriggerComponent` |
| coop_checkpoint | checkpoint | 50 % | 0.7 s | `ClawGameLogic` (checkpoint save) |
| coop_level_start | level start, Claw first stands | 100 % | 0.8 s | `UpdateCoop` |
| coop_level_end | level end | 100 % | 0.5 s | `EndLevelPickupComponent` |

In co-op, `coop_level_start` and `coop_level_end` give way to a conversation
with Claw when one is recorded (see [DIALOGUE_RULES.md](DIALOGUE_RULES.md)).

### Exclamation mark and turn taking

While Scarlet speaks, the same exclamation mark as Claw's shows above her
head (`/GAME/IMAGES/EXCLAMATION`, `FollowableComponent` in
`CreatePlayerRauxActor`). It shows for the whole length of the line.

Claw and Scarlet never talk over each other. `ScarletVoice` takes care of
it:

- Every sound goes through `ScarletVoice::NoteSoundPlayed` (`HumanView`).
  Claw's lines are recognised as the numbered files in `/CLAW/SOUNDS/`.
  Scarlet stays quiet for the length of Claw's line.
- Claw's chance lines (kill, shot, dynamite, idle) ask
  `ScarletVoice::IsSpeaking()` before they start. The idle line waits until
  Scarlet is done.
- Claw's other lines, such as on picking up a sword, do not start during a
  line of Scarlet's. The log then has `Claw held back while Scarlet speaks`.
- A delayed line of Scarlet's waits for silence for at most 4 s and is then
  dropped. The moment it belonged to has passed.
- Between the end of one line and the start of the next there is a 250 ms
  pause (`TURN_GAP_MS`), so it sounds like an exchange, not a collision.
- Exception: Claw's grunt when hit (`SOUND_CLAW_TAKE_DAMAGE1–4`) always
  plays; it is feedback for the hit. It may briefly overlap a line of
  Scarlet's.

In the log every line has a time and a length, for example
`[VOICE] 16091 ms Scarlet: scarlet-voice/idle_04.wav (2311 ms)`.

### Verified

On 2026-12-19 with the real recordings:

- Converting all 49 MP3 files gave 8-bit, mono, 22,050 Hz.
- A Whisper transcription of the resulting WAV files matches the texts in
  the tables and the order of the numbers.
- In the game the level start line, idle lines and the bubble line played.
  The exclamation mark above Scarlet is visible in a screenshot.
- Turn taking: both left alone for 15 s. Scarlet said her line, Claw started
  254 ms after it ended. The second time the same (253 ms).
- The smoke test passed all 11 levels.

Not verified by listening: how the lines sound and whether the volume (220)
is right. Situations that need a gamepad or a fight are not verified either:
kills, shooting, swords, hurt, Back.

## Single Player

When Scarlet is chosen, `ClawControllableComponent` registers her as the
speaker and keeps playback updated without a second player.
`ScarletVoice::NoteSoundPlayed` catches Claw's numbered voice lines and,
by event, picks an existing recording of Scarlet's for a hit, weapon, sword,
kill, joy, refusal or waiting. A missing recording stays silent. Environment
and weapon sounds play as in the original campaign.

## Changelog

- **2026-12-20:** Co-op knife throws suppress pistol lines.

- **2026-12-19:** Translated to English and renamed from SCARLET_HLASKY.md.
  The Czech meanings of the lines were dropped.

- **2026-12-19:** Choosing Scarlet in Single Player uses her existing voice
  recordings instead of Claw's numbered lines.

- **2026-12-19:** Recordings of all 49 lines (ElevenLabs) converted for the
  game. Scarlet has an exclamation mark above her head while she speaks.
  Claw and Scarlet take turns and do not talk over each other.

- **2026-12-19:** The game can play Scarlet's lines (`ScarletVoice`, WAV
  loading from disk). Added the converter `tools/convert_scarlet_voice.py`
  and the file naming rules.

- **2026-12-19:** First draft of the lines. Claw's lines are transcribed
  with Whisper from `CLAW/SOUNDS`.
