# Local co-op: Claw + Scarlet

A campaign for two players at one computer. Use two controllers or one
controller and a keyboard in either order. This mode is the base for online co-op: all of the
second player's state lives in one structure (`Coop.h`), which is what has to
be synchronised over the network. Online co-op is described in
[ONLINE.md](ONLINE.md).

The PvP arena (Claw against Le Rauxe or Scarlet) is described in
[PVP.md](PVP.md). Scarlet's animation timing is in
[SCARLET_ANIMATION.md](SCARLET_ANIMATION.md).

## Running

Build first: `sh build_win.sh` from Git Bash (needs VS Build Tools 2026 and
`CLAW.REZ` in `Build_Release/`, see [PVP.md](PVP.md)). Then in
`Build_Release/`:

| Launcher | Parameter | What it does |
|---|---|---|
| `openclaw-coop.exe` | none | Main menu with Single Player and Multiplayer. |
| `coop.bat` | `--coop` | New campaign straight from level 1, no menu. |
| `coop-menu.bat` | `--coop-menu` | Opens Local Coop directly. Back returns to Multiplayer. |
| `coop-continue.bat` | `--coop-continue` | Continues from the furthest checkpoint reached (searches from level 11 down, checkpoint 2 → 0). |
| `pvp-scarlet.bat` | `--pvp-scarlet` | PvP arena with Scarlet instead of Le Rauxe, see PVP.md. |

Use `openclaw-coop.exe` for both solo and multiplayer. `OpenClaw.exe` is an
older binary from the original repository. `build_win.sh` uses a different
name so that the build never overwrites it.

All co-op modes save to `COOP-SAVES.XML` (not `SAVES.XML`), so they never mix
with the solo campaign. The file is in `.gitignore`.

Without the `Build_Release/scarlet-frames/` folder (PNG frames 0–101) the
game does not crash, but uses Le Rauxe instead of Scarlet, and he has no
ranged weapons. The log then says
`Using Le Rauxe, failed to load scarlet-frames/...`.

## Origin

The Scarlet character (drawings in `Build_Release/scarlet-frames/`, 102
frames of 160×128 PNG), local co-op and its current logic were created by
Codex (OpenAI) at the project owner's request. They are not data from the
original game. The logic is still provisional: verified by smoke tests, not
by long play.

The project illustration in `artwork/` (README header and GitHub preview)
was also created by Codex (OpenAI). It is not from the original game's data.

Scarlet's voice (`assets-src/scarlet-voice/`, `Build_Release/scarlet-voice/`)
was synthesised with ElevenLabs (Creator plan, commercial licence). See
[SCARLET_VOICE.md](SCARLET_VOICE.md).

## Controls

### Choose devices

In **Multiplayer → Local Coop**, first claim **Player One (Claw)**, then
**Player Two (Scarlet)**. Press **A** on the controller you want to use or
**Enter** on the keyboard. B or Escape at the second prompt resets the first
choice. The same device cannot claim both heroes. The choice lasts through
level changes and is independent of saves. To swap roles, go back to
Multiplayer and enter Local Coop again. In Single Player, select a hero and
claim just one device.

For direct launches without menus, `--coop` and `--coop-continue` use the
first two SDL controllers in order if both are connected at startup.
Otherwise Claw uses the keyboard and Scarlet uses the first controller.
Use `--coop-menu` to choose manually.

**Player One on a controller** (also solo Scarlet) uses the left stick or
d-pad to move, duck and climb, A to jump, X for melee, Y to shoot (hold to
charge dynamite), and LB to cycle weapons. Start pauses from either pad.
**Player Two on the keyboard** uses arrows, Space, left Ctrl, left Alt and
right Ctrl for the same actions, plus left Shift to block and Backspace
to regroup.

`ScreenElementMenu::BeginAssignment` uses the campaign PCX glyphs and passes
the confirming device to `Gamepad::Assign` after the final choice. The log
uses -1 for keyboard and 0 or 1 for pad slots. `ActorController::OnUpdate`
reads the leader and `RauxControllableComponent::ReadInput` reads the partner.
SDL slots are checked every second when empty. An already open joystick
cannot be assigned to another slot when SDL renumbers devices after a disconnect.

**Claw (keyboard):** arrows, Space to jump, left Ctrl to attack, left Alt to
shoot, right Ctrl to switch weapons.

**Scarlet (gamepad, Xbox layout):**

| Input | Action |
|---|---|
| left stick / d-pad | walk, ↓ duck, ↑ while standing looks up, ↑↓ on ropes and ladders |
| A | jump, let go of a rope. Every fourth jump is a forward flip. Jumping the other way within 150 ms of running gives a backflip, out of turn. |
| X | melee attack. On the ground a random slash / thrust / punch / kick, with ↓ a low slash, in the air an air slash. |
| Y | shoot the current weapon. Dynamite charges while held. |
| LB | switch weapon (pistol for Claw or knives for Scarlet → magic → dynamite) |
| B or RB | block, with ↓ a low block |
| Back | bubble: Scarlet flies to Claw (see "Bubble") |
| Start | opens the menu (pause), see "Gamepad in menus" |

Melee damage (the `GetMove` table in `RauxControllableComponent.cpp`):

| Move | Damage | Chance on the ground |
|---|---|---|
| slash | 10 | 40 % |
| thrust | 15 | 25 % |
| punch | 8 | 15 % |
| kick | 14 | 20 % |
| duckslash (low slash) | 5 | only with ↓ |
| airslash | 20 | only in the air |

With the fire, frost or lightning sword power-up Scarlet always slashes and
fires the sword's projectile instead of hitting. With catnip every attack
deals 100.

### Sounds of attacks, shots, footsteps and landing

Claw's sounds are written into the frames of his animations
(`CLAW/ANIS/*.ANI`). Scarlet draws her own frames, so code has to play them
(`PlayEffect` in `RauxControllableComponent.cpp`). She uses the same files
as Claw, with the same falloff by distance from the camera:

| Action | Sound | When |
|---|---|---|
| slash, thrust, low slash, air slash | `SWORDSWISH` | attack start |
| punch | `LEFTSWING1` | hit |
| kick | `UPPERCUT1` | hit |
| fire / frost / lightning sword | also `FIRESWORD` / `ICESWORD` / `LIGHTSWORD` | attack start |
| throwing knife | `SWORDSWISH` | release |
| magic | `1002` | shot |
| dynamite | `DYNATHRW` | throw |
| no knives left | silent | no attack until a knife returns |
| magic without ammo | `EMPTYMAGIC` | instead of the shot |
| walking | `LEFTFOOT1`, `RIGHTFOOT1` | 5th and 10th frame of the walk cycle (after 320 and 720 ms, then every 800 ms), as in `WALK.ANI` |
| landing from above `clawMinFallHeight` | `LAND` | landing |
| short landing | `LEFTFOOT1` at volume 150 | landing, as for Claw |

Dynamite without ammo is silent, as it is for Claw. The paths are lower case,
as for animations. `ScarletVoice::IsClawLine` only counts upper-case numbered
files in `/CLAW/SOUNDS/` as Claw's lines, so `1002.wav` (magic) is not taken
for a line and Scarlet never silences it. In PvP as Le Rauxe his own
animations play their sounds and none of this is used.

## Hero choice in Single Player

In `Build_Release/openclaw-coop.exe` without parameters choose
**Single Player**, then **Claw** or **Scarlet**. Claw is the default. On the
hero page the shortcuts **C** and **S**, arrows and Enter, and the usual
gamepad menu controls all work. Claim your device, then choose **New Game** or **Load Game**.
Back or Escape from that menu returns to the hero choice.

Both heroes share the solo saves and unlocked levels in `SAVES.XML` (or the
file from the configuration). The choice holds for the campaign in progress,
including later levels. Nothing is written to the save file, so a checkpoint
reached with Claw can be loaded as Scarlet and the other way round. Local
Coop stays separate.

Solo Scarlet uses player one's controls, physics and melee attacks.
Y or Left Alt throws a knife in the first slot. Three knives are available
at level start and one returns every four seconds until full. The gold
counter uses the original pistol plate mirrored under the knife on both
HUDs. Switching heroes preserves Claw's saved bullet count. She is
played on the keyboard or gamepad like Claw. The second player's block is not added to
the solo controls. Top right she has her own portrait. The game needs all
102 frames `scarlet-frames/0.png` to `101.png`. If any fails to load, it
logs an error and uses Claw.

`UserInterface.cpp` adds the `MenuPage_ChooseHero` page between the main
menu and the original Single Player page. `GameApp/Solo.h` keeps the choice
for the current game. Returning to the main menu resets it. The log line
`[SOLO] Scarlet ready` confirms that all drawings loaded. Details are in
[animations](SCARLET_ANIMATION.md) and [voice lines](SCARLET_VOICE.md).

## Multiplayer in the main menu

In `Build_Release` start `openclaw-coop.exe` without parameters and choose
**Multiplayer → Local Coop**. **New Game** starts the selected unlocked level
from the beginning. **Load Game** offers a level and its saved checkpoints.
At first only La Roca is available. Finishing a level writes the start of
the next one (checkpoint 0) into the co-op save, which unlocks it in the
list. The campaign supports levels 1 to 11.

**Back**, Escape or B go one page back: from the level list to Local Coop,
from there to Multiplayer and then to the main menu. **Online Coop** is
described in [ONLINE.md](ONLINE.md).

### How the menu picks saves

- `AddCampaignPages` in `UserInterface/UserInterface.cpp` extends a private
  copy of the main `MENU.XML` on load. The original archive stays unchanged.
  Local Coop uses the original New Game and Load Game buttons and the same
  level and checkpoint pages. The pause menu has its own definition.
- `BaseGameLogic::SelectCampaign` creates a new `GameSaveMgr` when the mode
  changes and loads `COOP-SAVES.XML` or the original file from the
  configuration (usually `SAVES.XML`). `RefreshCheckpointLock` re-evaluates
  the `CheckpointReached` conditions each time a page opens. Unlocking in one
  campaign does not unlock the other. The log shows the save path and page
  changes under `[MENU]`.

### Menu font and colours

In the main menu **M** opens Multiplayer. The underlined letters **L** and
**O** there open Local Coop and Online Coop.

`MenuLabel` in `UserInterface/UserInterface.cpp` loads the original
`MULTIPLAYER/010_TITLE.PCX` heading and builds the new labels from letter
images in `STATES/MENU/IMAGES/MAIN/` inside the player's `CLAW.REZ`. The
`headings` and `buttons` tables hold letter coordinates for headings (29 px)
and buttons (22 px). The gold shading is part of the letters. The shadow is
offset 2 px right and down. On the selected item a glow is computed instead
of the shadow, from the palette of the highlighted Load Game, out to about
4 px.

The word GAME is copied whole from the normal (yellow) Game Lobby item,
`MULTIPLAYER/003_GAMELOBBY.PCX`. Disabled items recolour every letter,
GAME included, to the seven brown shades of the original disabled Game
Lobby. J is built from strokes of U. Spacing, glow and
underlines of the new labels are reconstructed. Everything is made in memory
when the menu loads. The original game's graphics stay in the player's
licensed archive; no images from it are added to the repository.

To check switching, use two campaigns with different progress. Open
New Game in Local Coop, Single Player and Local Coop again without
restarting. Each menu must offer only its own levels. In Load Game check the
return to a specific checkpoint as well.

## Gamepad in menus

The game's menus only understand keys. `Gamepad::PumpMenuKeys`
(`Util/Gamepad.cpp`) therefore queues, every frame before events are read,
the SDL key events a keyboard would send. It is called from the main loop in
`BaseGameApp.cpp`. Either pad can navigate and pause.

| Button | In a menu | In play |
|---|---|---|
| left stick, d-pad ↑↓ | up and down arrows | assigned hero |
| left stick, d-pad ←→ | left and right arrows (volume sliders) | assigned hero |
| A | Enter: confirm | assigned hero |
| B | Escape: back | assigned hero |
| Start | in a level Escape (closes the menu or goes one page back), outside a level Enter | Escape: opens the menu |

- The menu is active when the game is not in `GameState_IngameRunning`
  (main menu, score screen, cutscenes) or when the in-game menu is open
  (`HumanView::IsIngameMenuVisible`).
- A held direction repeats: the first move at once, the next after 400 ms,
  then every 130 ms (`MENU_REPEAT_DELAY_MS`, `MENU_REPEAT_INTERVAL_MS`). The
  menu itself ignores repeated keys (`repeat`).
- Each pad has separate menu button and repeat state. Holding A through
  confirmation will not jump until the button is released and pressed again.
- B in a menu is only the B button, not RB, although RB also blocks in play.
- On the first page of the main menu B leads to the quit prompt, like Escape
  on the keyboard.

## Team rules

- **No friendly fire.** Claw's and Scarlet's attacks never hurt each other
  (`AreaDamageComponent::VOnApply`).
- **Shared pickups.** When Scarlet picks up treasure, ammo, a life, a
  checkpoint, a warp or the end of a level, the game credits Claw as the
  campaign leader. Health and items applied to the collector
  (`ApplyToCollector()`) stay with Scarlet. Dead Scarlet picks up nothing.
  Each item can be taken only once by the team (`m_CollectedByTeam`).
- **Ammo.** Both heroes share magic and dynamite. Bullets go to Claw.
  Scarlet starts each level with three [knives](SCARLET_MECHANICS.md).
  One returns every four seconds of play until full.
- **Power-ups.** A power-up Claw picks up also goes to Scarlet (catnip speed,
  invisibility, invulnerability, swords).
- **Scarlet's death.** She lies down for 2.5 s (`reviveMs`), then comes back
  in a bubble with full health. She loses no lives.
- **Claw's death** works as in the solo game (checkpoint, a life lost).
  Scarlet moves to the checkpoint with him.
- **Instant placement (regroup).** Where the picture cuts anyway, Scarlet
  appears right next to Claw, without a bubble:
  - at the start of a level, once Claw stands on the ground,
  - when Claw goes through a warp (teleport with a screen effect),
  - when Claw dies (after his respawn at the checkpoint),
  - when Claw starts a boss intro.

  The placement happens once Claw stands on solid ground. `FindSpotBeside`
  looks for a spot next to him: it tries 68, 48 and 96 px, first on the side
  Scarlet comes from. For each spot a raycast checks that no wall is between
  them and that there is floor under Scarlet. If none fits, she is put right
  at Claw's position.

## Camera

Inspiration: the co-op cameras of the modern 2D Mario games (New Super Mario
Bros. Wonder and the earlier "New" games). Four principles come from them:

1. **One shared view.** The camera aims halfway between Claw and Scarlet.
2. **The leader never leaves the view.** Claw always stays at least 96 px
   from the side edges and 80 px from the top and bottom
   (`LEADER_MARGIN_X/Y`). When the players are further apart than the view
   can hold, the camera keeps Claw and Scarlet drops out of the view. Claw
   leads the campaign: he collects, saves checkpoints, and his death costs a
   life.
3. **Height holds to the floor.** The camera does not follow every jump. For
   each player it remembers the height where they last stood (or hung on a
   rope or ladder). A jump does not move the height. A fall below it is
   followed at once. A climb above it is followed only once the player is
   more than 22 % of the screen height above it (`FLOOR_LOCK_BAND`).
4. **Whoever is left out of the view comes back in a bubble**, instead of
   dying or being moved out of sight (see the next section).

Camera movement is eased (`CameraNode::SetViewPosition` in
`SceneNodes.cpp`). Horizontally it covers about two thirds of the way to the
target in 90 ms, vertically in 140 ms. When the target jumps by more than
90 % of the screen (warp, respawn, level start), the camera cuts straight
there, as in the solo game.

Where the camera should aim is computed by `UpdateCameraFocus` in
`RauxControllableComponent.cpp` and stored in `Coop().cameraFocus`.
`CameraNode` only eases toward it. Scarlet does not pull the camera while
she is in a bubble, lies dead, or a boss intro runs. While Claw dies the
original camera takes over. Looking up and down and the camera shift of a
boss intro work as before, because they are added separately
(`m_CameraOffset`).

Why there is no **zoom out**, which the older "New" Mario games have: the
engine draws the whole picture at one scale (`g_pApp->GetScale()`), including
the HUD and culling of off-screen projectiles (`IntersectsWithPoint`). Zoom
would mean rewriting rendering. Wonder does without it, and for Scarlet the
bubble replaces it.

## Bubble

Scarlet goes into a bubble when:

- she is out of the view for more than 1 s (`OFFSCREEN_BUBBLE_MS`). She is
  out of the view when she is more than 24 px past a side edge or 48 px past
  the top or bottom. The second forgives a jump that peeks above the view.
- the player presses **Back**,
- her revive after death ends (`reviveMs`). In that case she also gets full
  health.

In the bubble:

- her Box2D body is switched off (`VDeactivate`). It has no contacts: walls,
  enemies, items or death tiles.
- she is invulnerable and the controller does nothing,
- she flies into the view from its edge (48 px inside), so the flight is
  seen,
- she flies toward Claw at 0.22 px/ms plus 0.3 % of the distance per ms, so
  long and short trips take about as long,
- while Claw is in the air she hovers behind and above him (56 px beside,
  70 px higher),
- she is semi-transparent and a pulsing blue ball with a highlight is drawn
  around her (`SDL2ActorSceneNode::VRender`). The HUD says `BUBBLE`.

The bubble pops when Claw stands on the ground, it has lasted at least
600 ms and Scarlet is within 20 px of the spot next to him
(`FindSpotBeside`). Then:

- the body is switched on again,
- Scarlet stands next to Claw,
- she gets 1 s of invulnerability, so she does not land straight in a hit.

If an instant placement comes during a bubble (warp, Claw's death), the
bubble pops right at the new spot.

In the log: `[COOP] Scarlet bubble (off-screen|button|revive) at ...`, then
`[COOP] Scarlet regrouped at ...` and `[COOP] Scarlet bubble popped at ...`.

## HUD

Scarlet's panel is top left, Claw's top right. In the middle is the shared
score with the chest and, under it, the timer of a temporary power. Solo and
PvP keep the original layout.

- The heart shows each character's own health. The icon under it matches the
  weapon that player has chosen. Only magic and dynamite share counts.
- The portraits show the same number of campaign lives left. A life is lost
  when Claw dies. Under Scarlet's portrait the seconds to her return count
  down while she is dead. Other states are `BUBBLE` while she returns in a
  bubble, `THROW...` while she winds up a throw and `PAD` when the controller
  is unplugged.
- `ScreenElementHUD::DrawPartner` in `GameHUD.cpp` uses the game's original
  digits. `SDL2HUDSceneNode::DrawIcon` mirrors icons without mirroring the
  digits. `HumanView::AmmoUpdatedDelegate` updates ammo during a bubble too.
- Scarlet's portrait is a crop of the project's existing sprite
  `Build_Release/scarlet-frames/0.png` from (63, 19), 35 × 27 px. The game
  turns it toward the middle of the screen and draws it at 22 × 18 px. The
  same licence terms as for the source sprite apply. No new external
  graphics are added.

## Saving

A checkpoint saved in co-op also holds `ScarletHealth` and `ScarletWeapon`
(`GameSaves.h`, `SetPartner`). After loading, Scarlet gets the saved health
and weapon and appears where Claw starts. Save errors are now logged.

## How it is built

| Where | What |
|---|---|
| `Engine/GameApp/Coop.h` | `CoopSession`, the one place holding co-op state (singleton `Coop()`). It keeps only IDs and values, no pointers to actors or textures, so nothing dangles after a level unloads. |
| `Engine/GameApp/BaseGameApp.cpp` | The `--coop*` and `--pvp-scarlet` parameters. |
| `Engine/Util/Converters.cpp` | On a co-op level load calls `ResetLevel()` and adds the second player (`CreatePlayerRauxActor`) at the level start. |
| `Engine/GameApp/BaseGameLogic.cpp` | After Claw spawns, stores `claw`, sets Scarlet's health and weapon from the checkpoint, teleports her and sets `ready`. Also holds the checkpoint search for `--coop-continue`. |
| `Engine/Actor/Components/RauxControllableComponent.cpp` | The second player's controller, shared by PvP and co-op: `UpdateCoop` (regroup, revive, off-screen), `UpdateCameraFocus` (where the camera aims), `StartBubble` / `UpdateBubble` / `EndBubble`, `FindSpotBeside`, `Rejoin`, `UpdateRanged` (shooting), Scarlet's poses. All camera and bubble constants are named at the top of the file. |
| `Engine/Actor/Components/RenderComponent.*`, `Scene/ActorSceneNode.cpp` | `SetPoseOverride(image, angle)`: draws an own frame (Scarlet) instead of a REZ animation, with rotation. Draws the bubble. |
| `Engine/Scene/SceneNodes.*` | `CameraNode`: eases the camera to `Coop().cameraFocus`. |
| `ClawGameLogic.cpp` | A checkpoint taken by Scarlet is credited to Claw. Power-ups are mirrored to Scarlet. A boss intro starts a regroup. |
| `PickupComponent.*` | Shared pickups (see above). |
| `AreaDamageComponent.cpp` | No friendly fire. |
| `EnemyAIStateComponent.cpp` | Enemies chase and attack Scarlet too. Attacks on a ducking character are checked through `GetController()->IsDucking()`. |
| `RopeComponent.cpp`, `PhysicsComponent.*` | Ropes and ladders through the general `ControllableComponent`, not only Claw. |
| `SoundTriggerComponent.cpp`, `LocalAmbientSoundComponent.cpp`, `BossStagerTriggerComponent.cpp` | Sound triggers and the boss stager react only to Claw, so lines and intros do not start twice. |
| `PhysicsContactListener.cpp` | Crumbling pegs treat Scarlet like Claw. |
| `ClawPhysics.cpp` | The second player does not collide with invisible controllers (`InvisibleController`), also after a resize. |
| `Engine/GameApp/ScarletVoice.*` | Scarlet's voice lines: finding the files, choosing, playing. The wiring is described in SCARLET_VOICE.md. The Claw and Scarlet conversations (`Converse`) are described in DIALOGUE_RULES.md. |
| `Resource/Loaders/WavLoader.cpp` | A path without a leading `/` is loaded as a WAV from disk (Scarlet's lines). |
| `Util/Gamepad.*` | The LB (`bNextWeapon`) and Back (`bRegroup`, starts the bubble) buttons. `PumpMenuKeys`: gamepad in menus. |
| `UserInterface/HumanView.h` | `IsIngameMenuVisible()` for the gamepad in menus. |

Flags in `CoopSession`:

- `enabled`: co-op is on for the whole run of the game.
- `ready`: Claw and Scarlet both exist in the current level and are linked.
  Until it is `ready`, the co-op logic does nothing. Cleared in
  `ResetLevel()` on every level load.
- `regroup`: a request for instant placement. `UpdateCoop` carries it out
  once Claw stands on the ground.
- `bubble`: Scarlet is in a bubble.
- `cameraFocus`, `cameraFocusValid`: where the shared camera should aim.
  Invalid means the camera follows Claw only.
- `bossIntro`: a boss intro is running. The camera does not split and
  gamepad input is ignored (Scarlet stands).

## Testing

```powershell
cd C:\Users\artic\captain-claw-coop
& .\test-coop.ps1                    # all levels 1–11, 20 s each
& .\test-coop.ps1 -Levels 1,2 -Seconds 10
```

For each level the script makes a temporary copy of `Build_Release`,
generates `COOP-SAVES.XML` with a checkpoint in that level and starts
`--coop-continue`. In the log it then looks for:

- `[COOP] Level n at`, i.e. the level loaded and Scarlet was linked,
- `[COOP] Scarlet regrouped`, i.e. the opening regroup happened,
- no `CRASH` and no `FATAL`.

Run the script as `& .\test-coop.ps1`. With `powershell -File`, `-Levels 1,2`
is read as the number 12.

The script only checks that a level loads and does not crash. Gameplay
(fights, ropes, bosses) has to be tried by a person with a gamepad.

The off-screen bubble can be checked without a gamepad. Start `coop.bat` and
run right with Claw. Behind the wall at the start of level 1 a step has to be
jumped. Scarlet without a controller stays put, drops out of the view and
flies in a bubble after a second. The log shows `bubble (off-screen)` and
`bubble popped`.

## Known limits and open questions

- There is one gamepad (index 0) and it belongs to Scarlet. Claw cannot be
  played on a gamepad yet.
- Random attacks and the regroup use `rand()`. For online play they must be
  decided on the host only.
- Preview images (`Build_Release/*preview*.png`, `scarlet.png`,
  `scarlet-combat.png`, `scarlet-animations.html`) are working aids, not game
  data. They are in `.gitignore` and stay local.

## Changelog

- **2026-12-20:** Restored the original gold ammo background for knives and enabled them in Single Player.

- **2026-12-20:** Scarlet now has three rechargeable knives in her pistol slot.

- **2026-12-20:** GAME in HOST GAME and JOIN GAME was taken from the
  disabled (brown) Game Lobby image, so it stayed unlit next to the bright
  HOST and JOIN. It now comes from the normal image; checked on a screenshot
  of the Online Coop menu.

- **2026-12-20:** Online Coop now starts code-based multiplayer on Windows.
  The host uses the local co-op level picker and saves. See ONLINE.md.

- **2026-12-20:** Added controller assignment for solo and co-op, both-pad
  menu controls and automatic two-pad selection for direct launches.

- **2026-12-19:** Documentation translated to English, as everything
  published on GitHub is. SCARLET_HLASKY.md is now SCARLET_VOICE.md,
  SCARLET_ANIMACE.md is SCARLET_ANIMATION.md, DIALOGY.md is DIALOGUES.md and
  DIALOGY_PRAVIDLA.md is DIALOGUE_RULES.md.

- **2026-12-19:** Origin of the artwork in `artwork/` recorded (Codex).

- **2026-12-19:** Claw and Scarlet talk to each other: 31 short
  conversations (level start and end, idling, a fall, a boss, a rescue, a
  stolen kill, a team attack, low health, a shared rope). Texts in
  DIALOGUES.md, rules in DIALOGUE_RULES.md.

- **2026-12-19:** Single Player offers Claw or Scarlet before a new game and
  before loading a save. Progress stays shared by both solo heroes.

- **2026-12-19:** Scarlet's flip turns forward in the direction of the jump.
  A quick turn into a jump starts a backflip. Both animations are described
  in [SCARLET_ANIMATION.md](SCARLET_ANIMATION.md).

- **2026-12-19:** The Multiplayer menu uses the original graphics and PCX
  palette. The underlined keys L and O open their pages.

- **2026-12-19:** Multiplayer opens Local Coop with the original level and
  checkpoint selection and separate saves. The `coop-menu.bat` launcher goes
  straight to Local Coop.

- **2026-12-19:** Scarlet has the same style of indicators as Claw on the
  left and her own portrait. The shared score and timer moved to the middle
  in co-op.

- **2026-12-19:** Scarlet has footstep and landing sounds, the same as Claw.

- **2026-12-19:** Scarlet has attack and shot sounds (the same files as
  Claw). The gamepad drives the menus: stick and d-pad move, A confirms,
  B goes back, Start opens the menu in a level. Before, menus worked with the
  keyboard only.

- **2026-12-19:** Scarlet speaks when recordings are in
  `Build_Release/scarlet-voice/`. See SCARLET_VOICE.md.

- **2026-12-19:** Co-op camera after the modern 2D Mario games: leader Claw
  never leaves the view, height holds to the floor, movement is eased.
  Scarlet comes back in a bubble when off-screen, after a revive or on Back.
  Before, she was teleported once she had been further than 78 % of the
  screen for 500 ms. Back used to teleport, now it starts the bubble.

- **2026-12-19:** Local co-op campaign, Scarlet as the second player, PvP
  with Scarlet. Added: `test-coop.ps1` stops the `MidiProc.exe` started from
  its test folder. Before, it locked the folder and temporary folders stayed
  on disk.
