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
| `openclaw-coop.exe` | bez parametrů | Hlavní nabídka se Single Player a Multiplayer. |
| `coop.bat` | `--coop` | Nová kampaň rovnou od levelu 1, bez menu. |
| `coop-menu.bat` | `--coop-menu` | Otevře přímo Local Coop. Přes Back se vrátíš do Multiplayer. |
| `coop-continue.bat` | `--coop-continue` | Pokračuje od nejdál dosaženého checkpointu (hledá od levelu 11 dolů, checkpoint 2 → 0). |
| `pvp-scarlet.bat` | `--pvp-scarlet` | PvP aréna se Scarlet místo Le Rauxe, viz PVP.md. |

Pro sólo i multiplayer používej `openclaw-coop.exe`. Soubor `OpenClaw.exe`
je starší binární verze z původního repozitáře. Skript `build_win.sh`
používá jiné jméno, aby tento soubor při sestavení nepřepisoval.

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

Ilustraci projektu v `artwork/` (záhlaví README a náhled na GitHubu)
vytvořil také Codex (OpenAI). Není z dat původní hry.

Hlas Scarlet (`assets-src/scarlet-voice/`, `Build_Release/scarlet-voice/`)
vznikl syntézou v ElevenLabs (tarif Creator, komerční licence). Viz
[SCARLET_HLASKY.md](SCARLET_HLASKY.md).

## Ovládání

**Claw (klávesnice):** šipky, mezerník skok, levý Ctrl útok, levý Alt
střelba, stejně jako v původní hře.

**Scarlet (gamepad, Xbox rozložení):**

| Vstup | Akce |
|---|---|
| levá páčka / D-pad | chůze, ↓ podřep, ↑ v klidu pohled nahoru, ↑↓ na lanech a žebřících |
| A | skok, puštění lana. Každý čtvrtý skok je salto dopředu. Skok opačným směrem do 150 ms od běhu vyvolá salto vzad i mimo pořadí. |
| X | útok na blízko. Na zemi náhodně sek / bodnutí / úder / kop, s ↓ nízký sek, ve vzduchu letecký sek. |
| Y | střelba aktuální zbraní. Dynamit se nabíjí držením. |
| LB | přepnutí zbraně (pistole → magie → dynamit) |
| B nebo RB | blok, s ↓ nízký blok |
| Back | bublina: Scarlet odletí ke Clawovi (viz „Bublina“) |
| Start | otevře menu (pauzu), viz „Menu gamepadem“ |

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

### Zvuky útoků, střelby, kroků a dopadu

Claw má zvuky zapsané přímo ve snímcích svých animací (`CLAW/ANIS/*.ANI`).
Scarlet kreslí vlastní snímky, takže je musí pouštět kód
(`PlayEffect` v `RauxControllableComponent.cpp`). Používá stejné soubory
jako Claw, se stejným ztišením podle vzdálenosti od kamery:

| Akce | Zvuk | Kdy |
|---|---|---|
| sek, bodnutí, nízký sek, sek ve vzduchu | `SWORDSWISH` | začátek útoku |
| úder | `LEFTSWING1` | zásah |
| kop | `UPPERCUT1` | zásah |
| ohnivý / ledový / bleskový meč | navíc `FIRESWORD` / `ICESWORD` / `LIGHTSWORD` | začátek útoku |
| pistole | `GUNSHOT` | výstřel |
| magie | `1002` | výstřel |
| dynamit | `DYNATHRW` | hod |
| pistole bez nábojů | `DRYGUNSHOT1` | místo výstřelu |
| magie bez nábojů | `EMPTYMAGIC` | místo výstřelu |
| chůze | `LEFTFOOT1`, `RIGHTFOOT1` | 5. a 10. snímek cyklu chůze (po 320 a 720 ms, pak každých 800 ms), jako `WALK.ANI` |
| dopad z výšky nad `clawMinFallHeight` | `LAND` | dopad |
| krátký dopad | `LEFTFOOT1` na hlasitost 150 | dopad, jako u Clawa |

Dynamit bez nábojů je potichu, stejně jako u Clawa. Cesty jsou malými
písmeny jako u animací. `ScarletVoice::IsClawLine` bere jako Clawovy
hlášky jen čísla ve `/CLAW/SOUNDS/` velkými písmeny, takže `1002.wav`
(magie) se nepočítá jako hláška a Scarlet ho nikdy neztlumí. V PvP za
Le Rauxe hrají zvuky jeho vlastní animace a tohle se nepoužije.

## Výběr postavy v Single Player

V `Build_Release/openclaw-coop.exe` bez parametrů vyber **Single Player**,
pak **Claw** nebo **Scarlet**. Výchozí volbou je Claw. Na stránce postav
fungují zkratky **C** a **S**, šipky a Enter i běžné ovládání menu gamepadem.
Potom zvol **New Game** nebo **Load Game**. Back či Escape z této nabídky
vrací k výběru postavy.

Obě postavy používají stejné sólo pozice a odemčené úrovně v `SAVES.XML`
(nebo v souboru z konfigurace). Výběr platí pro rozehranou kampaň, včetně
dalších úrovní. Do souboru pozic se nezapisuje. Checkpoint získaný s Clawem
tedy můžeš načíst za Scarlet a naopak. Local Coop zůstává oddělený.

Scarlet v sólu používá ovládání, fyziku, zásahy a zbraně prvního hráče.
Hraje se na klávesnici jako za Clawa. Blok druhého hráče se do sólo
ovládání nepřidává. Vpravo nahoře má Scarlet vlastní portrét.
Hra vyžaduje všech 102 snímků `scarlet-frames/0.png` až `101.png`.
Pokud některý nedokáže načíst, zapíše chybu do logu a použije Clawa.

`UserInterface.cpp` přidává stránku `MenuPage_ChooseHero` mezi hlavní
nabídku a původní stránku Single Player. `GameApp/Solo.h` drží volbu
pro aktuální hru. Návrat do hlavního menu volbu vynuluje. V logu
`[SOLO] Scarlet ready` potvrzuje načtení všech kreseb. Podrobnosti jsou
v [animacích](SCARLET_ANIMACE.md) a [hláškách](SCARLET_HLASKY.md).

## Multiplayer v hlavní nabídce

V `Build_Release` spusť `openclaw-coop.exe` bez parametrů a zvol
**Multiplayer → Local Coop**. Položka **New Game** začne vybranou
odemčenou úroveň od začátku. **Load Game** nabídne úroveň a její uložené
checkpointy. Na začátku je přístupná La Roca. Dokončením úrovně se do
co-op pozice zapíše začátek další (checkpoint 0), čímž se odemkne ve
výběru. Kampaň podporuje úrovně 1 až 11.

**Back**, Escape nebo B vrací o stránku zpět. Z výběru úrovní se tak
vrátíš do Local Coop, z něj do Multiplayer a potom do hlavního menu.
**Online Coop** zatím ukazuje pouze neaktivní položky Host Game a Join Game.
Podrobnosti jsou v [ONLINE.md](ONLINE.md).

### Jak menu vybírá pozice

- `AddCampaignPages` v `UserInterface/UserInterface.cpp` rozšíří při načtení
  soukromou kopii hlavního `MENU.XML`. Původní archiv zůstává beze změny.
  Local Coop používá původní tlačítka New Game a Load Game a tytéž stránky
  pro výběr úrovní a checkpointů. Pauza má samostatnou definici.
- `BaseGameLogic::SelectCampaign` při změně režimu vytvoří nový
  `GameSaveMgr` a načte `COOP-SAVES.XML` nebo původní soubor z konfigurace
  (obvykle `SAVES.XML`). `RefreshCheckpointLock` při každém otevření stránky
  znovu vyhodnotí podmínky `CheckpointReached`. Odemčení v jedné kampani
  neodemkne druhou. V logu je cesta k pozicím a přechod mezi stránkami
  pod značkou `[MENU]`.
### Písmo a barvy menu

V hlavním menu otevře **M** nabídku Multiplayer. Podtržená písmena
**L** a **O** v ní otevírají Local Coop a Online Coop.

`MenuLabel` v `UserInterface/UserInterface.cpp` načte původní nadpis
`MULTIPLAYER/010_TITLE.PCX` a pro nové názvy skládá písmena z obrázků
v `STATES/MENU/IMAGES/MAIN/` uvnitř hráčova `CLAW.REZ`. Tabulky
`headings` a `buttons` obsahují souřadnice písmen pro nadpisy (29 px)
a tlačítka (22 px). Zlaté stínování je součástí písmen. Stín je posunutý
o 2 px doprava a dolů. U vybrané položky se místo stínu dopočítá záře
podle palety zvýrazněného Load Game, do vzdálenosti přibližně 4 px.

Neaktivní Host Game a Join Game používají hnědou paletu a slovo GAME
z původní neaktivní položky Game Lobby. J je složené z tahů U. Mezery,
záře a podtržení nových názvů jsou rekonstruované. Vše vzniká v paměti
při načtení menu. Grafika původní hry zůstává v licencovaném archivu
hráče, do repozitáře se žádné obrázky z něj nepřidávají.

Pro kontrolu přepínání použij dvě kampaně s rozdílným postupem. Otevři
New Game postupně v Local Coop, Single Player a znovu v Local Coop bez
restartu hry. V každé nabídce musí být přístupné pouze její úrovně.
V Load Game zkontroluj také návrat na konkrétní checkpoint.

## Menu gamepadem

Menu ve hře znají jen klávesy. `Gamepad::PumpMenuKeys` (`Util/Gamepad.cpp`)
proto každý snímek před čtením událostí vloží do fronty SDL klávesy,
které by poslala klávesnice. Volá se z hlavní smyčky v `BaseGameApp.cpp`.
Ovládá to první gamepad, tedy ten Scarletin.

| Tlačítko | V menu | Ve hře |
|---|---|---|
| levá páčka, D-pad ↑↓ | šipky nahoru a dolů | (Scarlet) |
| levá páčka, D-pad ←→ | šipky doleva a doprava (posuvníky hlasitosti) | (Scarlet) |
| A | Enter: potvrzení | (Scarlet) |
| B | Escape: zpět | (Scarlet) |
| Start | ve hře Escape (zavře menu nebo jde o stránku zpět), mimo level Enter | Escape: otevře menu |

- Menu je aktivní, když hra není ve stavu `GameState_IngameRunning`
  (hlavní menu, skóre po levelu, filmečky) nebo když je ve hře otevřené
  menu (`HumanView::IsIngameMenuVisible`).
- Držený směr se opakuje: první posun hned, další po 400 ms, pak každých
  130 ms (`MENU_REPEAT_DELAY_MS`, `MENU_REPEAT_INTERVAL_MS`). Menu samo
  opakované klávesy (`repeat`) ignoruje.
- Menu má vlastní paměť stisknutých tlačítek, oddělenou od Scarlet. Stisk
  v menu tak Scarlet „nesní“ a naopak. Když je menu otevřené, gamepad se
  čte přes `Gamepad::Read`, aby Scarlet po zavření menu nebrala ještě
  držené A jako nový skok.
- B v menu je jen tlačítko B, ne RB, i když RB ve hře taky blokuje.
- V hlavním menu B na první stránce vede na dotaz na ukončení hry, stejně
  jako Escape na klávesnici.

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
- **Smrt Scarlet.** Leží 2,5 s (`reviveMs`), pak se vrátí v bublině
  s plným zdravím. Životy se jí neodečítají.
- **Smrt Clawa** funguje jako v sólo hře (checkpoint, ztráta života).
  Scarlet se s ním přesune na checkpoint.
- **Okamžité přemístění (regroup).** Kde obraz stejně přeskočí, se Scarlet
  objeví rovnou vedle Clawa, bez bubliny:
  - na začátku levelu, jakmile Claw stojí na zemi,
  - když Claw projde warpem (teleport s efektem přes obrazovku),
  - když Claw zemře (po jeho respawnu na checkpointu),
  - když Claw spustí intro bosse.

  Přemístění proběhne, až Claw stojí na pevné zemi. Místo vedle něj hledá
  `FindSpotBeside`: zkouší vzdálenosti 68, 48 a 96 px, nejdřív na straně,
  odkud Scarlet přichází. U každého místa paprskem ověří, že mezi nimi není
  zeď a pod Scarlet je podlaha. Když žádné nevyhoví, postaví ji přímo na
  Clawovu pozici.

## Kamera

Inspirace: co-op kamery nových 2D her Mario (New Super Mario Bros. Wonder a
starší díly „New“). Od nich jsou převzaté čtyři zásady:

1. **Jeden společný obraz.** Kamera míří doprostřed mezi Clawa a Scarlet.
2. **Vedoucí nikdy nevypadne z obrazu.** Claw zůstane vždy aspoň 96 px od
   bočních okrajů a 80 px od horního a dolního (`LEADER_MARGIN_X/Y`). Když
   jsou hráči od sebe dál, než se vejde do obrazu, kamera drží Clawa a
   z obrazu vypadne Scarlet. Claw je vedoucí kampaně: sbírá, ukládá
   checkpointy, jeho smrt stojí život.
3. **Výška se drží podlahy.** Kamera nesleduje každý skok. Pro každého
   hráče si pamatuje výšku, kde naposledy stál (nebo visel na laně či
   žebříku). Skok s výškou nehne. Pád pod ni kamera sleduje hned.
   Výstup nad ni sleduje, až když je hráč víc než 22 % výšky obrazovky nad
   ní (`FLOOR_LOCK_BAND`).
4. **Kdo zůstane mimo obraz, vrátí se v bublině**, místo aby umřel nebo
   se přenesl mimo dohled (viz další oddíl).

Pohyb kamery je vyhlazený (`CameraNode::SetViewPosition` v
`SceneNodes.cpp`). Vodorovně urazí asi dvě třetiny cesty k cíli za 90 ms,
svisle za 140 ms. Když cíl skočí o víc než 90 % obrazovky (warp, respawn,
začátek levelu), kamera přeskočí rovnou, stejně jako v sólo hře.

Kam má kamera mířit, počítá `UpdateCameraFocus` v
`RauxControllableComponent.cpp` a ukládá do `Coop().cameraFocus`.
`CameraNode` jen plynule dojíždí. Scarlet kameru netahá, když je v bublině,
leží mrtvá nebo běží intro bosse. Když Claw umírá, přebírá řízení původní
kamera. Pohled nahoru a dolů a posun kamery při intru bosse fungují jako
dřív, protože se přičítají zvlášť (`m_CameraOffset`).

Proč chybí **oddálení (zoom)**, které mají starší „New“ Maria: engine kreslí
celý obraz v jednom měřítku (`g_pApp->GetScale()`), včetně HUD a ořezu
projektilů mimo obraz (`IntersectsWithPoint`). Zoom by znamenal přepsat
vykreslování. Wonder se bez něj obejde a Scarlet ho nahrazuje bublina.

## Bublina

Scarlet se dostane do bubliny, když:

- je mimo obraz déle než 1 s (`OFFSCREEN_BUBBLE_MS`). Mimo obraz je, když
  je o víc než 24 px za bočním okrajem nebo 48 px za horním či dolním.
  Vteřina odpustí skok, který vykoukne nad obraz.
- hráč stiskne **Back**,
- skončí její oživení po smrti (`reviveMs`). V tom případě dostane i plné
  zdraví.

V bublině:

- její tělo v Box2D je vypnuté (`VDeactivate`). Nemá žádné kontakty: zdi,
  nepřátele, předměty ani smrtící dlaždice.
- je nezranitelná a ovladač nic nedělá,
- vlétne do obrazu z jeho okraje (48 px dovnitř), aby byl let vidět,
- letí ke Clawovi rychlostí 0,22 px/ms plus 0,3 % vzdálenosti za ms.
  Dlouhá i krátká cesta tak trvají podobně dlouho.
- dokud je Claw ve vzduchu, vznáší se za ním a nad ním (56 px vedle,
  70 px výš),
- je poloprůhledná a kolem ní se kreslí pulzující modrá koule s odleskem
  (`SDL2ActorSceneNode::VRender`). V HUD je napsáno `BUBBLE`.

Bublina praskne, když Claw stojí na zemi, trvá aspoň 600 ms a Scarlet je do
20 px od místa vedle něj (`FindSpotBeside`). Pak:

- se tělo zase zapne,
- Scarlet stojí vedle Clawa,
- dostane 1 s nezranitelnosti, aby nedopadla rovnou do rány.

Když během bubliny přijde okamžité přemístění (warp, Clawova smrt), bublina
praskne rovnou na novém místě.

V logu: `[COOP] Scarlet bubble (off-screen|button|revive) at ...`, pak
`[COOP] Scarlet regrouped at ...` a `[COOP] Scarlet bubble popped at ...`.

## HUD

Scarlet má svůj panel vlevo nahoře, Claw vpravo. Uprostřed je společné
skóre s truhlou a pod ním stopky dočasné schopnosti. V sólu a PvP zůstává
původní rozložení.

- Srdce ukazuje vlastní zdraví každé postavy. Ikona pod ním odpovídá zbrani,
  kterou si daný hráč zvolil. Oba čerpají ze stejných zásob munice.
- U portrétů je stejný počet zbývajících životů kampaně. Život se odečte
  při smrti Clawa. Pod portrétem Scarlet se při její smrti odpočítávají
  sekundy do návratu. Další stavy jsou `BUBBLE` při návratu v bublině,
  `THROW...` při přípravě hodu a `PAD` při odpojeném ovladači.
- `ScreenElementHUD::DrawPartner` v `GameHUD.cpp` používá původní číslice
  hry. `SDL2HUDSceneNode::DrawIcon` zrcadlí ikony bez obracení číslic.
  `HumanView::AmmoUpdatedDelegate` aktualizuje munici i během bubliny.
- Portrét Scarlet je výřez z existujícího projektového spritu
  `Build_Release/scarlet-frames/0.png` od bodu (63, 19) o velikosti 35 × 27 px.
  Hra jej otočí směrem doprostřed obrazovky a vykreslí na 22 × 18 px.
  Platí stejné licenční podmínky jako pro zdrojový sprite. Žádná nová
  externí grafika se nepřidává.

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
| `Engine/Actor/Components/RauxControllableComponent.cpp` | Ovladač druhého hráče, společný pro PvP i co-op: `UpdateCoop` (regroup, oživení, mimo obraz), `UpdateCameraFocus` (kam míří kamera), `StartBubble` / `UpdateBubble` / `EndBubble`, `FindSpotBeside`, `Rejoin`, `UpdateRanged` (střelba), pózy Scarlet. Všechny konstanty kamery a bubliny jsou pojmenované nahoře v souboru. |
| `Engine/Actor/Components/RenderComponent.*`, `Scene/ActorSceneNode.cpp` | `SetPoseOverride(image, angle)`: kreslení vlastního snímku (Scarlet) místo animace z REZ, včetně natočení. Kreslení bubliny. |
| `Engine/Scene/SceneNodes.*` | `CameraNode`: plynulé dojíždění kamery na `Coop().cameraFocus`. |
| `ClawGameLogic.cpp` | Checkpoint sebraný Scarlet se připíše Clawovi. Power-up se zrcadlí na Scarlet. Intro bosse spustí regroup. |
| `PickupComponent.*` | Sdílené sbírání (viz výše). |
| `AreaDamageComponent.cpp` | Žádná palba do vlastních. |
| `EnemyAIStateComponent.cpp` | Nepřátelé pronásledují a útočí i na Scarlet. Útoky naskrčené postavy se kontrolují přes `GetController()->IsDucking()`. |
| `RopeComponent.cpp`, `PhysicsComponent.*` | Lana a žebříky přes obecný `ControllableComponent`, ne jen Clawa. |
| `SoundTriggerComponent.cpp`, `LocalAmbientSoundComponent.cpp`, `BossStagerTriggerComponent.cpp` | Zvukové triggery a spouštěč bosse reagují jen na Clawa, aby se hlášky a intro nespouštěly dvakrát. |
| `PhysicsContactListener.cpp` | Rozpadající se kolíky (crumbling pegs) berou Scarlet jako Clawa. |
| `ClawPhysics.cpp` | Druhý hráč nekoliduje s neviditelnými kontrolery (`InvisibleController`), ani po změně velikosti. |
| `Engine/GameApp/ScarletVoice.*` | Hlášky Scarlet: hledání souborů, výběr, přehrávání. Napojení je popsané v SCARLET_HLASKY.md. Rozhovory Clawa a Scarlet (`Converse`) popisuje DIALOGY_PRAVIDLA.md. |
| `Resource/Loaders/WavLoader.cpp` | Cesta bez úvodního `/` se načte jako WAV z disku (hlášky Scarlet). |
| `Util/Gamepad.*` | Tlačítka LB (`bNextWeapon`) a Back (`bRegroup`, spouští bublinu). `PumpMenuKeys`: ovládání menu gamepadem. |
| `UserInterface/HumanView.h` | `IsIngameMenuVisible()` pro ovládání menu gamepadem. |

Příznaky v `CoopSession`:

- `enabled`: co-op je zapnutý pro celé spuštění hry.
- `ready`: Claw i Scarlet v aktuálním levelu existují a jsou propojené.
  Dokud není `ready`, co-op logika nic nedělá. Shazuje se v `ResetLevel()`
  při každém načtení levelu.
- `regroup`: žádost o okamžité přemístění. Splní ji `UpdateCoop`, jakmile
  Claw stojí na zemi.
- `bubble`: Scarlet je v bublině.
- `cameraFocus`, `cameraFocusValid`: kam má mířit společná kamera.
  Neplatný znamená, že kamera sleduje jen Clawa.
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

Bublina mimo obraz se dá ověřit i bez gamepadu. Spusť `coop.bat` a
s Clawem utíkej doprava. Za zdí u startu levelu 1 je potřeba přeskočit
schod. Scarlet bez ovladače zůstane stát, vypadne z obrazu a po vteřině
přiletí v bublině. V logu se objeví `bubble (off-screen)` a `bubble popped`.

## Známá omezení a otevřené otázky

- Gamepad je jen jeden (index 0) a patří Scarlet. Claw na gamepadu zatím
  hrát nejde.
- Náhodné útoky a regroup používají `rand()`. Pro online režim bude potřeba
  rozhodovat je jen na hostiteli.
- Náhledové obrázky (`Build_Release/*preview*.png`, `scarlet.png`,
  `scarlet-combat.png`, `scarlet-animations.html`) jsou pracovní pomůcky,
  ne data hry. Jsou v `.gitignore` a zůstávají jen lokálně.

## Historie změn

- **2026-12-19:** Zapsán původ ilustrace v `artwork/` (Codex).

- **2026-12-19:** Claw a Scarlet spolu mluví: 31 krátkých rozhovorů
  (začátek a konec levelu, nečinnost, pád, boss, záchrana, ukradené
  zabití, týmový útok, málo zdraví, společné lano). Texty v DIALOGY.md,
  pravidla v DIALOGY_PRAVIDLA.md.

- **2026-12-19:** Single Player nabízí výběr Clawa nebo Scarlet před novou
  hrou i načtením pozice. Postup zůstává společný pro obě sólo postavy.

- **2026-12-19:** Scarlet se při saltu otáčí dopředu ve směru odrazu.
  Rychlý obrat se skokem spouští salto vzad. Obě animace popisuje
  [SCARLET_ANIMACE.md](SCARLET_ANIMACE.md).

- **2026-12-19:** Menu Multiplayer používá původní grafiku a paletu z PCX.
  Podtržené klávesy L a O otevírají příslušné stránky.

- **2026-12-19:** Multiplayer otevírá Local Coop s původním výběrem úrovní
  a checkpointů a samostatnými pozicemi. Spouštěč `coop-menu.bat` vede
  přímo do Local Coop.

- **2026-12-19:** Scarlet má vlevo stejný styl ukazatelů jako Claw a vlastní
  portrét. Společné skóre a stopky se v co-opu přesunuly doprostřed.

- **2026-12-19:** Scarlet má zvuky kroků a dopadu, stejné jako Claw.

- **2026-12-19:** Scarlet má zvuky útoků a střelby (stejné soubory jako
  Claw). Gamepad ovládá menu: páčka a D-pad pohyb, A potvrzení, B zpět,
  Start otevře menu ve hře. Dřív šlo menu ovládat jen klávesnicí.

- **2026-12-19:** Scarlet mluví, pokud jsou nahrávky v
  `Build_Release/scarlet-voice/`. Viz SCARLET_HLASKY.md.

- **2026-12-19:** Co-op kamera podle nových 2D her Mario: vedoucí Claw
  nevypadne z obrazu, výška se drží podlahy, pohyb je vyhlazený. Scarlet
  mimo obraz, po oživení nebo po stisku Back se vrací v bublině. Původně
  se teleportovala, když byla 500 ms dál než 78 % obrazovky. Back dřív
  teleportoval, teď spouští bublinu.

- **2026-12-19:** Lokální co-op kampaň, Scarlet jako druhý hráč, PvP se
  Scarlet. Doplněno: `test-coop.ps1` po sobě ukončí `MidiProc.exe` spuštěný
  z testovací složky. Dřív ji zamykal a dočasné složky zůstávaly na disku.
