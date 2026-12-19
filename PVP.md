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

Claw útočí levým Ctrl. Na zemi bez magického meče vybírá náhodně sek (60 %), kop (20 %) nebo zvedák (20 %). Ve skoku a v podřepu má vlastní sek. Střelba levým Altem je v PvP vypnutá a munice vynulovaná.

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

## Scarlet (druhý hráč)

Spusť `Build_Release/pvp-scarlet.bat` nebo `openclaw-coop.exe --pvp-scarlet`.
Obrázky se načítají z `Build_Release/scarlet-frames/`. Při chybě načtení nastoupí Le Rauxe.

Scarlet útočí tlačítkem **X**. Na zemi hra při každém novém útoku náhodně vybere jeden pohyb. Při držení směru dolů má přednost nízký sek.

| Útok | Pravděpodobnost | Zranění |
|---|---:|---:|
| Sek šavlí | 40 % | 10 HP |
| Bodnutí | 25 % | 15 HP |
| Rychlý úder pěstí | 15 % | 8 HP |
| Kop s otočkou | 20 % | 14 HP |

↓ drží podřep, ↓ + X provede nízký sek za 5 HP. X ve vzduchu vždy provede sek za 20 HP. Podržení ↑ v klidu spustí pohled nahoru. Na žebříku ↑ a ↓ určují směr. A slouží ke skoku a puštění lana. B nebo RB blokuje, v kombinaci s ↓ nízko. Y je v PvP u Scarlet neaktivní. V co-opu má mít Scarlet stejné speciální útoky jako Claw.

Každý čtvrtý skok Scarlet má salto dopředu (8 kreslených póz, 24 fází po 15 ms). Při skoku opačným směrem do 150 ms od běhu má přednost salto vzad, a to i mimo pořadí. Dráha skoku se nemění. Útok nebo zásah salto přeruší.

[Přehled časování](SCARLET_ANIMACE.md) · [Přehrávač animací](Build_Release/scarlet-animations.html)

## Historie změn

- **2026-12-19:** Scarlet v PvP používá stejná směrová salta jako v co-opu.
