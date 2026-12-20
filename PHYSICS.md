# Player physics: the sole and small steps

How the players' collision body touches the ground, why Claw used to get
stuck on an invisible obstacle while running, and how that is fixed and
tested.

## The body

`ClawPhysics::VAddDynamicActor` builds both players (Claw, and Scarlet or
Le Rauxe as the second player) from a 40×90 px box at 75 px per meter:

- a **head** circle at the top;
- a **torso** box;
- a **sole**: a flat polygon with 8 px chamfered lower corners, reaching
  10 px below the nominal box (this sets the standing height);
- a **foot sensor** below the sole that counts ground contacts.

The level ground is a grid of separate axis-aligned boxes, one per tile
collision rectangle, merged only along runs of the same tile
(`BaseGameLogic::CollideableTileCreatedDelegate`). Neighbouring tiles often
differ in height by a few pixels.

## History

1. **Original OpenClaw:** the foot was a circle as wide as the body. Once
   Claw's centre passed a platform corner, he rested on the corner, the
   contact normal tilted and he slid off the edge instead of teetering.
2. **Flat sole (commit c3e1cc7, Miyoo fork):** fixed the sliding. A plain
   flat box then caught on seams; the 8 px chamfer fixed that for lips up to
   8 px.
3. **Remaining bug:** Claw got stuck now and then while just running. The
   circle used to ride up lips of up to 17 px; the chamfered sole climbs only
   8 px. From 9 px up, Box2D takes the next box's vertical side as the
   contact face, the normal is horizontal, the solver cancels the run speed
   and he runs on the spot against a step too small to see.

## The fix: SeamFilter

`OpenClaw/Engine/Physics/SeamFilter.h`, called from
`PhysicsContactListener::PreSolve` and `EndContact`.

A contact is turned off for as long as all of these hold:

- one fixture is the **lowest solid fixture of a player body** (the sole,
  category `CollisionFlag_Controller`), the other belongs to static or
  kinematic geometry;
- the player's **vertical speed is at most 1 m/s** (`SEAM_MAX_VERTICAL_SPEED`),
  so jumps and falls keep every collision;
- the contact normal is **at least half sideways** (`SEAM_MIN_SIDE_NORMAL`
  = 0.5; the chamfer gives 0.707);
- the other box's top is **at most 16 px above (or below) the sole**
  (`SEAM_MAX_STEP_PX`).

The player keeps standing on the box he is on. When the sole moves over the
next box, Box2D switches to its top face, the filter turns the contact back
on and it lifts the player onto the step. Walls and anything taller than
16 px still stop him. Edges still work: the sole stays flat on a corner.

This copy of Box2D keeps a contact's enabled flag between steps (the
re-enable in `b2Contact::Update` is commented out, the one-way platforms
depend on it). The filter therefore remembers which contacts it turned off
and turns back on only those, so it never overrides the one-way platform
logic in `BeginContact`.

A contact that ends while the filter has it off is turned back on first
thing in `EndContact`. The listener removes a one-way platform from the
player's ground list only for an enabled contact. Without this, leaving a
platform at the wrong moment left a phantom platform in the list: the player
counted as on ground even in mid-air, `UpdateTeeterState` held him over the
phantom's edge and zeroed his horizontal speed every frame, so he ran on the
spot (playtest on level 1, found with the debug probe).

## Test

`sh tools/seam-test/run.sh` (Git Bash, Visual Studio 2026 Build Tools)
compiles `tools/seam-test/seam_test.cpp` with the project's Box2D sources
and the same `SeamFilter.h`. It rebuilds the player body exactly, runs it at
`RunSpeed` (4.5 m/s) across 40 separate 64 px boxes, each one a set lip
higher or lower than the last, with random start offsets and 12–22 ms frames.
A run counts as stuck after 20 frames without progress. It exits with 0 when
every lip up to `SEAM_MAX_STEP_PX` passes with the filter.

Result on 2026-12-20, stuck runs out of 200:

| Lip (px) | Old round foot | Flat sole | Flat sole + filter |
|---:|---:|---:|---:|
| 0–8 | 0 | 0 | 0 |
| 9 | 0 | 172 | 0 |
| 12 | 0 | 179 | 0 |
| 16 | 0 | 200 | 0 |
| 17 | 0 | 200 | 0 |
| 18 | 179 | 200 | 200 |
| 24 | 200 | 200 | 200 |
| −4 to −16 (down) | 0 | 0 | 0 |

Plain seams between boxes of equal height did not block the flat sole in
this test, so the cause is the small steps, not the seams themselves.

**Not verified:** the harness models solid ground only. One-way platforms,
elevators, conveyor belts and the actual level layouts were checked only by
`test-coop.ps1` (levels 1–11 load and play) and `test-online.ps1`, not by
running across each level. The owner's own playtesting decides whether the
sticking is gone.

## Live debugging

`OpenClaw/Engine/GameApp/DebugProbe.cpp` lets anyone, including an agent,
look into the running game without a debugger. It works through files in
the game folder (`Build_Release/` in development):

1. Write one or more commands, one per line, to `debug-request.txt`.
2. Within about half a second the game runs them, writes the answers to
   `debug-reply.txt` (first line: frame and game time) and deletes the
   request. It answers only while a level is running.

| Command | Answer |
|---|---|
| `state` | Each player: position (px), velocity (m/s), run intent, ground, jump, fall and climb flags, animation, and every touching contact |
| `seam on`, `seam off` | Turns SeamFilter on or off, for A/B tests at the same spot |
| `cmd <text>` | Runs an in-game console command; its output appears in the console |

A contact line reads, for example:
`sole -> fixtureType 1 static box(639,4790)-(704,4800) normal(0,1) enabled lip -1.3px`.
The fixture of the player (`sole`, `torso`, `head`, `sensor`), the other
fixture's type (`FixtureType` in `Interfaces.h`, 1 = solid) and box in
pixels, the normal pointing away from the player, whether the contact is
enabled, and for the sole the lip and `ignored-by-seam-filter` when the
filter turned it off. Standing on flat ground the lip is about −1.3 px:
Box2D keeps polygons apart by their skins.

**Stuck detector:** when a player asks to run, stands on ground and has not
moved more than 0.3 px a frame for 500 ms, `log.txt` gets
`[PHYS] Stuck: …` with the same description, once per episode, and
`[PHYS] Moving again` afterwards. It also fires when running into a real
wall; the contacts show which it was.

The request and reply files are in `.gitignore`. A normal game only checks
for the request file twice a second.

## Changelog

- **2026-12-20:** Fixed a regression of SeamFilter: a one-way platform
  contact that ended while filtered stayed in the ground list and froze the
  player's horizontal movement. The probe now also prints foot contacts and
  one-way grounds. Seam test and test-coop.ps1 pass; the owner's playtest is
  pending.

- **2026-12-20:** Added the live debugging probe and the stuck detector,
  after a playtest where Scarlet kept running on the spot on level 1.

- **2026-12-20:** Created. Measured the cause of the invisible obstacle
  (lips of 9–17 px the old round foot climbed) and added SeamFilter with
  the seam test.
