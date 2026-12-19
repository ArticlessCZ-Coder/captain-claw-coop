# Lokální co-op: Claw + Scarlet

Kampaň pro dva hráče u jednoho počítače. Claw hraje na klávesnici, Scarlet na
gamepadu. Online (P2P) režim zatím neexistuje. Tenhle režim je jeho základ:
veškerý stav druhého hráče je v jedné struktuře (`Coop.h`), kterou bude
později potřeba synchronizovat po síti.

PvP aréna (Claw proti Le Rauxe nebo Scarlet) je popsaná v [PVP.md](PVP.md).
Časování Scarletiných animací je v [SCARLET_ANIMACE.md](SCARLET_ANIMACE.md).

## Spuštění

Nejdřív sestavit: `sh build_win.sh` z Git Bash (potřebuje VS Build Tools 2026
a `CLAW.REZ` v `Build_Release/`, viz [PVP.md](PVP.md)). Pak v `Build_Release/`:

| Spouštěč | Parametr | Co dělá |
|---|---|---|
| `coop.bat` | `--coop` | Nová kampaň rovnou od levelu 1, bez menu. |
| `coop-menu.bat` | `--coop-menu` | Co-op přes normální hlavní menu (výběr levelu, načtení hry). |
| `coop-continue.bat` | `--coop-continue` | Pokračuje od nejdál dosaženého checkpointu (hledá od levelu 11 dolů, checkpoint 2 → 0). |
| `pvp-scarlet.bat` | `--pvp-scarlet` | PvP aréna se Scarlet místo Le Rauxe, viz PVP.md. |

Všechny co-op režimy ukládají do `COOP-SAVES.XML` (ne do `SAVES.XML`), takže se
nemíchají se sólo kampaní. Soubor je v `.gitignore`.

Bez složky `Build_Release/scarlet-frames/` (PNG snímky 0–101) hra nespadne,
ale místo Scarlet použije Le Rauxe a ten nemá střelné zbraně. V logu je pak
`Using Le Rauxe, failed to load scarlet-frames/...`.

## Původ

Postavu Scarlet (kresby v `Build_Release/scarlet-frames/`, 102 snímků
160×128 PNG), lokální co-op i jeho současnou logiku vytvořil Codex
(OpenAI) na zadání majitele projektu. Nejsou to data z původní hry. Logika
je zatím prozatímní: ověřená smoke testem, ne dlouhým hraním.

## Ovládání

**Claw (klávesnice):** šipky, mezerník skok, levý Ctrl útok, levý Alt
střelba, stejně jako v původní hře.

**Scarlet (gamepad, Xbox rozložení):**

| Vstup | Akce |
|---|---|
| levá páčka / D-pad | chůze, ↓ podřep, ↑ v klidu pohled nahoru, ↑↓ na lanech a žebřících |
| A | skok, puštění lana. Každý čtvrtý skok je salto. |
| X | útok na blízko. Na zemi náhodně sek / bodnutí / úder / kop, s ↓ nízký sek, ve vzduchu letecký sek. |
| Y | střelba aktuální zbraní. Dynamit se nabíjí držením. |
| LB | přepnutí zbraně (pistole → magie → dynamit) |
| B nebo RB | blok, s ↓ nízký blok |
| Back | přivolání k Clawovi (regroup) |

Poškození útoků na blízko (tabulka `GetMove` v `RauxControllableComponent.cpp`):

| Pohyb | Poškození | Šance na zemi |
|---|---|---|
| slash (sek) | 10 | 40 % |
| thrust (bodnutí) | 15 | 25 % |
| punch (úder) | 8 | 15 % |
| kick (kop) | 14 | 20 % |
| duckslash (nízký sek) | 5 | jen s ↓ |
| airslash (sek ve vzduchu) | 20 | jen ve vzduchu |

S power-upem ohnivého, ledového nebo bleskového meče Scarlet vždy sekne a
místo zásahu vystřelí projektil meče. S catnipem dává každý útok 100.

## Pravidla týmu

- **Žádná palba do vlastních.** Útoky Clawa a Scarlet se navzájem
  nezraňují (`AreaDamageComponent::VOnApply`).
- **Sdílené sbírání.** Když Scarlet sebere poklad, munici, život, checkpoint,
  warp nebo konec levelu, hra to započítá Clawovi jako vedoucímu kampaně.
  Zdraví a předměty se zásahem do plochy (`ApplyToCollector()`) si nechá
  Scarlet. Mrtvá Scarlet nesbírá nic. Každý předmět jde sebrat jen jednou
  pro celý tým (`m_CollectedByTeam`).
- **Sdílená munice.** Scarlet střílí z Clawovy zásoby. Pistole, magie a
  dynamit jsou jedna společná hromádka.
- **Power-upy.** Power-up sebraný Clawem dostane i Scarlet (catnip
  zrychlení, neviditelnost, nezranitelnost, meče).
- **Smrt Scarlet.** Leží 2,5 s (`reviveMs`), pak se oživí u Clawa s plným
  zdravím a 1,2 s nezranitelnosti. Životy se jí neodečítají.
- **Smrt Clawa** funguje jako v sólo hře (checkpoint, ztráta života).
  Scarlet se s ním přesune na checkpoint.
- **Přivolání (regroup).** Scarlet se teleportuje vedle Clawa, když:
  - je od něj dál než 78 % šířky nebo 72 % výšky obrazovky déle než 500 ms,
  - hráč stiskne Back,
  - Claw projde warpem (teleport s efektem přes obrazovku), zemře nebo
    spustí intro bosse,
  - na začátku levelu, jakmile Claw stojí na zemi.

  Teleport proběhne jen tehdy, když Claw stojí na pevné zemi. Hra zkouší
  místa vedle něj v pořadí −68, +68, −48, +48, −96, +96 px. U každého
  paprskem ověří, že mezi nimi není zeď a pod ním je podlaha. Když žádné
  nevyhoví, postaví Scarlet přímo na Clawovu pozici.

## Kamera a HUD

- **Kamera** míří doprostřed mezi Clawa a Scarlet (`CameraNode` v
  `SceneNodes.cpp`). Nedělá to při intru bosse, když je Scarlet mrtvá, ani
  když jsou od sebe skoro přes celou obrazovku. Tím se při warpu nebo
  respawnu kamera netáhne přes celou mapu.
- **HUD** (`HumanView.cpp`) má rámeček pro Scarlet:
  - zdraví,
  - odpočet oživení,
  - varování `PAD`, když gamepad není připojený,
  - aktuální zbraň a její munici.

## Ukládání

Checkpoint uložený v co-opu má navíc `ScarletHealth` a `ScarletWeapon`
(`GameSaves.h`, `SetPartner`). Po načtení dostane Scarlet uložené zdraví a
zbraň a objeví se na místě, kde začíná Claw. Chyby při ukládání se nově
zapisují do logu.

## Jak je to postavené

| Kde | Co |
|---|---|
| `Engine/GameApp/Coop.h` | `CoopSession`, jediné místo se stavem co-opu (singleton `Coop()`). Drží jen ID a hodnoty, žádné ukazatele na actory ani textury, aby po unloadu levelu nic nevisílo. |
| `Engine/GameApp/BaseGameApp.cpp` | Parametry `--coop*` a `--pvp-scarlet`. |
| `Engine/Util/Converters.cpp` | Při načtení levelu v co-opu zavolá `ResetLevel()` a přidá druhého hráče (`CreatePlayerRauxActor`) na start levelu. |
| `Engine/GameApp/BaseGameLogic.cpp` | Po spawnu Clawa zapíše `claw`, nastaví Scarlet zdraví a zbraň z checkpointu, teleportuje ji a nastaví `ready`. Obsahuje i hledání checkpointu pro `--coop-continue`. |
| `Engine/Actor/Components/RauxControllableComponent.cpp` | Ovladač druhého hráče, společný pro PvP i co-op: `UpdateCoop` (regroup a oživení), `Rejoin`, `UpdateRanged` (střelba), pózy Scarlet. |
| `Engine/Actor/Components/RenderComponent.*`, `Scene/ActorSceneNode.cpp` | `SetPoseOverride(image, angle)`: kreslení vlastního snímku (Scarlet) místo animace z REZ, včetně natočení. |
| `ClawGameLogic.cpp` | Checkpoint sebraný Scarlet se připíše Clawovi. Power-up se zrcadlí na Scarlet. Intro bosse spustí regroup. |
| `PickupComponent.*` | Sdílené sbírání (viz výše). |
| `AreaDamageComponent.cpp` | Žádná palba do vlastních. |
| `EnemyAIStateComponent.cpp` | Nepřátelé pronásledují a útočí i na Scarlet. Útoky naskrčené postavy se kontrolují přes `GetController()->IsDucking()`. |
| `RopeComponent.cpp`, `PhysicsComponent.*` | Lana a žebříky přes obecný `ControllableComponent`, ne jen Clawa. |
| `SoundTriggerComponent.cpp`, `LocalAmbientSoundComponent.cpp`, `BossStagerTriggerComponent.cpp` | Zvukové triggery a spouštěč bosse reagují jen na Clawa, aby se hlášky a intro nespouštěly dvakrát. |
| `PhysicsContactListener.cpp` | Rozpadající se kolíky (crumbling pegs) berou Scarlet jako Clawa. |
| `ClawPhysics.cpp` | Druhý hráč nekoliduje s neviditelnými kontrolery (`InvisibleController`), ani po změně velikosti. |
| `Util/Gamepad.*` | Tlačítka LB (`bNextWeapon`) a Back (`bRegroup`). |

Příznaky v `CoopSession`:

- `enabled`: co-op je zapnutý pro celé spuštění hry.
- `ready`: Claw i Scarlet v aktuálním levelu existují a jsou propojené.
  Dokud není `ready`, co-op logika nic nedělá. Shazuje se v `ResetLevel()`
  při každém načtení levelu.
- `regroup`: žádost o přivolání. Splní ji `UpdateCoop`, jakmile Claw stojí
  na zemi.
- `bossIntro`: běží intro bosse. Kamera se nerozpůlí a vstup z gamepadu
  se ignoruje (Scarlet stojí).

## Testování

```powershell
cd C:\Users\artic\captain-claw-coop
& .\test-coop.ps1                    # všechny levely 1–11, 20 s každý
& .\test-coop.ps1 -Levels 1,2 -Seconds 10
```

Skript pro každý level vytvoří dočasnou kopii `Build_Release`, vygeneruje
`COOP-SAVES.XML` s checkpointem v daném levelu a spustí `--coop-continue`.
V logu pak hledá:

- `[COOP] Level n at`, tedy že level se načetl a Scarlet se propojila,
- `[COOP] Scarlet regrouped`, tedy že proběhl úvodní regroup,
- žádný `CRASH` ani `FATAL`.

Skript spouštěj přes `& .\test-coop.ps1`. Při `powershell -File` se
`-Levels 1,2` načte jako číslo 12.

Skript ověří jen to, že se level načte a nespadne. Hratelnost (souboje,
lana, bossy) musí vyzkoušet člověk s gamepadem.

## Známá omezení a otevřené otázky

- Gamepad je jen jeden (index 0) a patří Scarlet. Claw na gamepadu zatím
  hrát nejde.
- Náhodné útoky a regroup používají `rand()`. Pro online režim bude potřeba
  rozhodovat je jen na hostiteli.
- Náhledové obrázky (`Build_Release/*preview*.png`, `scarlet.png`,
  `scarlet-combat.png`, `scarlet-animations.html`) jsou pracovní pomůcky,
  ne data hry. Jsou v `.gitignore` a zůstávají jen lokálně.

## Historie změn

- **2026-12-19:** Lokální co-op kampaň, Scarlet jako druhý hráč, PvP se
  Scarlet. Doplněno: `test-coop.ps1` po sobě ukončí `MidiProc.exe` spuštěný
  z testovací složky. Dřív ji zamykal a dočasné složky zůstávaly na disku.
