# PvP: Claw vs. Le Rauxe

První krok k co-opu: dva hráči u jednoho počítače v aréně bosse z levelu 2.

## Spuštění

1. Jednou zkopírovat `CLAW.REZ` (114 MB, z původní hry) do `Build_Release/`.
2. `sh build_win.sh` (Git Bash, potřebuje Visual Studio Build Tools 2026).
3. `Build_Release/pvp.bat`, nebo `openclaw-coop.exe --pvp`.

## Ovládání

| | Claw (klávesnice) | Le Rauxe (Xbox ovladač) |
|---|---|---|
| Pohyb | šipky | levá páčka / d-pad |
| Skok | mezerník | A |
| Útok | levý Ctrl | X (sek), Y (bodnutí, silnější) |
| Blok | — | B nebo RB (držet), s dolů nízký blok |

Claw má jen meč: střelba je v PvP vypnutá a munice vynulovaná.

## Pravidla

- Oba mají 100 HP. Clawovo zdraví je vpravo nahoře, Rauxovo ukazuje bossův ukazatel dole.
- Kdo padne, prohrává kolo. Pak se oba vrátí na start s plným zdravím. Skóre se zatím píše jen do `log.txt` (`[PVP] ...`).
- Rauxe blokuje jen útok zepředu.

## Jak to funguje

- `--pvp` (`BaseGameApp::Initialize`) přeskočí menu a načte level 2.
- Při převodu levelu (`Converters.cpp`) se vynechá bossovo AI a jeho stager. Na Rauxově místě vznikne `PlayerRaux` (`CreatePlayerRauxActor`).
- `PlayerRaux` má **stejné fyzikální tělo jako Claw**: běh, skok i pád počítá `PhysicsComponent` přes rozhraní `ControllableComponent`. Jeho vlastní pohyby a animace (`/LEVEL2/ANIS/RAUX`) řeší `RauxControllableComponent`. Ta čte gamepad (`Util/Gamepad`) a počítá i kola.
- Clawův meč zasahuje jen vrstvu nepřátel, proto má Rauxe navíc senzor („hurtbox“) v té vrstvě. Jeho vlastní útok je nepřátelský útok na vrstvu hráčů. `AreaDamageComponent` nově nezraní toho, kdo ránu zasadil.
- Hráči skrz sebe procházejí (`ClawPhysics::VAddDynamicActor`).

## Ladění

- `Build_Release/log.txt` obsahuje všechny logy. Při pádu hry je v něm i zásobník volání s funkcemi a řádky (`CrashHandler.cpp`, potřebuje `openclaw-coop.pdb`).
