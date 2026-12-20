# Scarlet's own mechanics

Claw stays faithful to the original game. Scarlet plays differently: an
agile duelist who avoids hits instead of soaking them. The owner chose four
mechanics on 2026-12-20 and no co-op rule changes for now (no head jump,
revive or pickpocket).

Solo Scarlet uses Claw's controller with her own drawings and throwing
knives. Agility and health changes apply to co-op and PvP Scarlet only.

| Mechanic | Status |
|---|---|
| Agile but fragile | Done |
| Dodge flip | On hold |
| Perfect parry | On hold |
| Throwing knives | Done in solo, local and online co-op |

Dodge and parry remain on hold for playtesting.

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

## 4. Throwing knives

Y with slot one selected throws a knife. LB still cycles to magic and
dynamite. Claw keeps the bullets, including pickups collected by Scarlet.
Solo keeps the bullet count in the shared checkpoint for Claw. Picking up
bullets never replenishes knives. PvP still disables ranged combat.

- `GameApp/ScarletKnives.h` starts each level with three knives. Both
  `AmmoComponent::VUpdate` (solo) and `RauxControllableComponent::VUpdate`
  (co-op host) advance the same timer logic in game time. One returns every
  4000 ms until full. Throws and weapon switches preserve partial progress.
  This allows a burst followed by 12 seconds to refill from empty, measured
  from the first throw. No pickup, save format or protocol change is needed.
- `ActorTemplates::CreateScarletKnife` uses player bullet collisions, 20 damage
  and speed 9.5 to preserve the pistol's effect on enemies and crates.
  Both level 3 and 4 Cut Throat definitions reference the level 3 projectile.
  Its PID in `/LEVEL3/IMAGES/KNIFE/` and Claw's sword swish come from the
  player's proprietary Monolith CLAW.REZ. No archive data is bundled.
- `test-online.ps1` cycles back to knives and checks the host snapshot after
  three throws, an empty attempt and all three refills.

## Testing

`test-coop.ps1` and `test-online.ps1` cover that the game still runs.
How each mechanic feels has to be checked in play; each section says what
was tried.

- **Agile but fragile:** the log line above appears in co-op; levels 1–11
  and the online loopback pass. Speed, jump and 75 health on the HUD are
  not checked in play yet.

## Changelog

- **2026-12-20:** Shared knife capacity and recharge timing with solo Scarlet. The solo ammo map still stores bullets for Claw.

- **2026-12-20:** Resumed knives only. Timed refills replace the proposed retrieval mechanic.

- **2026-12-20:** Created with the owner's choice of four mechanics.
  Implemented "agile but fragile".
- **2026-12-20:** Dodge, parry and knives put on hold until the owner
  has played the agile build; they need Codex animations first.
