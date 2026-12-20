# Scarlet's own mechanics

Claw stays faithful to the original game. Scarlet plays differently: an
agile duelist who avoids hits instead of soaking them. The owner chose four
mechanics on 2026-12-20 and no co-op rule changes for now (no head jump,
revive or pickpocket).

They apply where `RauxControllableComponent` drives Scarlet: local co-op,
online co-op (the host simulates her from the guest's input) and the PvP
arena with Scarlet. **Solo Scarlet** (Single Player → Scarlet) still uses
Claw's controller with her drawings (`SoloScarlet` in
`ControllableComponent.cpp`) and does not have them yet.

| Mechanic | Status |
|---|---|
| Agile but fragile | Done |
| Dodge flip | On hold |
| Perfect parry | On hold |
| Throwing knives | On hold |

The owner put the other three on hold the same day: gameplay should not
change too much. They first play with the faster, more fragile Scarlet and
decide then. Each of the three would also need new animations from Codex.
The designs below stay as the starting point if they come back.

## 1. Agile but fragile

| Value | Claw | Scarlet | Where |
|---|---:|---:|---|
| Run speed | 4.5 m/s (`RunSpeed`) | ×1.15 = 5.2 m/s | `SCARLET_RUN_SCALE` |
| Jump height | 155 px (`MaxJumpHeight`) | ×1.15 = 178 px | `SCARLET_JUMP_SCALE` |
| Maximum health | 100 | 75 | `SCARLET_MAX_HEALTH` |

The constants are in `RauxControllableComponent.cpp`. Le Rauxe in the PvP
arena keeps Claw's values.

How it works: `ControllableComponent` has two virtual scales,
`RunSpeedScale()` and `JumpHeightScale()`, both 1.0 for Claw.
`PhysicsComponent` multiplies the shared run speed (also the Catnip speed)
and the jump height by them. `RauxControllableComponent` returns 1.15 when
it shows Scarlet. Her health ceiling is set with
`HealthComponent::SetMaxHealthLimit` once her drawings are loaded; a save
with 100 health is clamped to 75 when it is restored. The log shows
`[SCARLET] Agile build: max health 75, run x1.15, jump x1.15`.

## 2. Dodge flip (on hold)

- **RT** on a controller, **Z** for a keyboard partner, a new bit in the
  online input.
- On the ground only: a quick flip in the stick direction (or the way she
  faces), about 200 px in 300 ms, using the existing flip drawings 30–37.
- Invulnerable for the whole dodge. 700 ms cooldown after it ends.

## 3. Perfect parry (on hold)

- Block (B or RB) pressed at most 150 ms before a hit lands.
- The hit does nothing, the attacker staggers and her next hit within
  1.5 s deals double damage.
- Projectiles blocked this way fly back at enemies.

## 4. Throwing knives (on hold)

- Y throws a knife instead of Claw's pistol, magic and dynamite; Claw keeps
  all ammunition pickups.
- She carries 3 knives. A thrown knife sticks where it lands and is picked
  up again by touching it.
- The knife image needs to be chosen or drawn (Codex), recorded in this
  document with its origin.

## Testing

`test-coop.ps1` and `test-online.ps1` cover that the game still runs.
How each mechanic feels has to be checked in play; each section says what
was tried.

- **Agile but fragile:** the log line above appears in co-op; levels 1–11
  and the online loopback pass. Speed, jump and 75 health on the HUD are
  not checked in play yet.

## Changelog

- **2026-12-20:** Created with the owner's choice of four mechanics.
  Implemented "agile but fragile".
- **2026-12-20:** Dodge, parry and knives put on hold until the owner
  has played the agile build; they need Codex animations first.
