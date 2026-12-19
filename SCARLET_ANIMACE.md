# Claw a Scarlet • animace

[Přehrávač Scarlet](Build_Release/scarlet-animations.html) používá místní obrázky ze složky `scarlet-frames`. Po otevření HTML lze přepínat klipy, rychlost a jednotlivé snímky.

## Jak číst tabulku

- Časy vycházejí z 54 souborů v `CLAW/ANIS` v místním CLAW.REZ. Engine přidává topclimb, topclimbdown, freeze a highfall v ControllableComponent.cpp. U jumpdynamite přepisuje Animation.cpp původních 300 ms na 60 ms.
- FPS je počet pozic v sekvenci dělený dobou v sekundách. Neudává obnovovací frekvenci monitoru. Sloupec ms uvádí jeden průchod včetně posledního snímku. Nuly jsou původní hodnoty. U držených póz, skoku, pádu a nabíjení ovlivňuje skutečnou délku vstup nebo fyzika.
- Výchozí klávesy odpovídají ActorController.cpp. Ctrl a Alt znamenají levé klávesy. Pravý Ctrl přepíná munici. Alternativní ovládání používá A/D, W/S, skok W nebo mezerníkem, pravé tlačítko myši pro boj, levé pro střelbu a E nebo pravý Ctrl pro změnu munice.
- **Aréna** zahrnuje i automatické reakce. **Terén** potřebuje žebřík nebo lano. Střelba je v PvP vypnutá. **Varianta z archivu** nemá vlastní nalezenou vazbu v aktuálním řadiči Clawa. S magickým mečem Claw ve stoje vybere swipe. Na žebříku při zastavení pozastavuje poslední pózu.
- Náhledy mapují pozice Clawa na původní kresby Scarlet. Některé fáze opakují stejný sprite. Alternativní útoky, přenášení předmětů, prázdné zbraně a efekty jsou ilustrativní. Náhled nespouští herní mechaniky ani zvuky.

| Klip | Spouštěč Clawa | Skupina | Snímků | ms | Ø FPS | Jednotlivé snímky v ms |
|---|---|---|---:|---:|---:|---|
| swipe | Ctrl • na zemi 60 % | Aréna | 7 | 285 | 24.56 | 25 25 25 125 35 25 25 |
| duckswipe | ↓ + Ctrl | Aréna | 5 | 365 | 13.70 | 50 50 200 25 40 |
| jumpswipe | Ctrl ve vzduchu | Aréna | 4 | 325 | 12.31 | 50 125 75 75 |
| uppercut | Ctrl • na zemi 20 % | Aréna | 4 | 275 | 14.55 | 35 25 150 65 |
| kick | Ctrl • na zemi 20 % | Aréna | 6 | 225 | 26.67 | 25 25 25 50 50 50 |
| stand | Bez pohybu | Aréna | 8 | 880 | 9.09 | 110 110 110 110 110 110 110 110 |
| walk | ← / → | Aréna | 10 | 800 | 12.50 | 80 80 80 80 80 80 80 80 80 80 |
| jump | Mezerník | Aréna | 27 | 1935 | 13.95 | 55 55 55 55 55 55 55 55 55 80 80 80 80 80 80 80 80 80 80 80 80 80 80 80 80 80 80 |
| fall | Pád | Aréna | 4 | 305 | 13.11 | 65 80 80 80 |
| duck | ↓ | Aréna | 1 | 250 | 4.00 | 250 |
| lookup | Podržet ↑ | Aréna | 2 | 125 | 16.00 | 100 25 |
| land | Dopad z výšky | Aréna | 2 | 400 | 5.00 | 100 300 |
| teeter | Na kraji plošiny | Aréna | 8 | 520 | 15.38 | 65 65 65 65 65 65 65 65 |
| idle | Dlouhá nečinnost | Aréna | 25 | 8420 | 2.97 | 500 200 1000 200 0 0 1000 350 300 250 270 200 250 150 200 150 200 150 200 150 1800 100 200 100 500 |
| damage1 | Zásah | Aréna | 2 | 350 | 5.71 | 150 200 |
| damage2 | Zásah | Aréna | 2 | 350 | 5.71 | 150 200 |
| highfall | Dlouhý pád | Aréna | 1 | 2000 | 0.50 | 2000 |
| spikedeath | Smrt | Aréna | 3 | 3000 | 1.00 | 1000 1000 1000 |
| climb | ↑ u žebříku | Terén | 12 | 420 | 28.57 | 35 35 35 35 35 35 35 35 35 35 35 35 |
| climbdown | ↓ u žebříku | Terén | 12 | 420 | 28.57 | 35 35 35 35 35 35 35 35 35 35 35 35 |
| topclimb | ↑ horní okraj | Terén | 7 | 385 | 18.18 | 55 55 55 55 55 55 55 |
| topclimbdown | ↓ horní okraj | Terén | 7 | 385 | 18.18 | 55 55 55 55 55 55 55 |
| swing | Kontakt s lanem | Terén | 4 | 300 | 13.33 | 75 75 75 75 |
| pistol | Alt • pistole | Mimo PvP | 9 | 700 | 12.86 | 50 50 50 50 50 150 200 50 50 |
| duckpistol | ↓ + Alt • pistole | Mimo PvP | 11 | 850 | 12.94 | 75 50 125 25 50 75 100 50 200 50 50 |
| jumppistol | Ve skoku + Alt • pistole | Mimo PvP | 4 | 275 | 14.55 | 50 75 75 75 |
| magic | Alt • kouzlo | Mimo PvP | 3 | 425 | 7.06 | 75 100 250 |
| jumpmagic | Ve skoku + Alt • kouzlo | Mimo PvP | 4 | 350 | 11.43 | 50 200 50 50 |
| duckmagic | ↓ + Alt • kouzlo | Mimo PvP | 2 | 400 | 5.00 | 200 200 |
| predynamite | držet Alt • dynamit | Mimo PvP | 7 | 33025 | 0.21 | 75 75 75 400 300 100 32000 |
| postdynamite | pustit Alt • dynamit | Mimo PvP | 2 | 275 | 7.27 | 75 200 |
| duckpredynamite | ↓ + držet Alt • dynamit | Mimo PvP | 1 | 4000 | 0.25 | 4000 |
| duckpostdynamite | ↓ + pustit Alt • dynamit | Mimo PvP | 1 | 200 | 5.00 | 200 |
| jumpdynamite | Ve skoku + Alt • dynamit | Mimo PvP | 1 | 300 | 3.33 | 300 |
| emptypistol | Bez munice • Alt • pistole | Mimo PvP | 6 | 550 | 10.91 | 50 50 75 250 75 50 |
| duckemptypistol | Bez munice • ↓ + Alt • pistole | Mimo PvP | 7 | 625 | 11.20 | 75 50 125 75 200 50 50 |
| emptyjumppistol | Bez munice • Ve skoku + Alt • pistole | Mimo PvP | 2 | 250 | 8.00 | 50 200 |
| emptymagic | Bez munice • Alt • kouzlo | Mimo PvP | 2 | 400 | 5.00 | 150 250 |
| emptyjumpmagic | Bez munice • Ve skoku + Alt • kouzlo | Mimo PvP | 5 | 350 | 14.29 | 50 50 150 50 50 |
| duckemptymagic | Bez munice • ↓ + Alt • kouzlo | Mimo PvP | 1 | 400 | 2.50 | 400 |
| emptydynamite | Bez munice • Alt • dynamit | Mimo PvP | 4 | 625 | 6.40 | 75 75 75 400 |
| duckemptydynamite | Bez munice • ↓ + Alt • dynamit | Mimo PvP | 1 | 400 | 2.50 | 400 |
| emptyjumpdynamite | Bez munice • Ve skoku + Alt • dynamit | Mimo PvP | 1 | 300 | 3.33 | 300 |
| freeze | Zmrazení | Mimo PvP | 1 | 500 | 2.00 | 500 |
| falldeath | Bez samostatné vazby | Varianta z archivu | 2 | 150 | 13.33 | 150 0 |
| lift | Bez samostatné vazby | Varianta z archivu | 2 | 500 | 4.00 | 250 250 |
| lift2 | Bez samostatné vazby | Varianta z archivu | 1 | 50 | 20.00 | 50 |
| liftwalk | Bez samostatné vazby | Varianta z archivu | 4 | 700 | 5.71 | 150 150 250 150 |
| ducklift | Bez samostatné vazby | Varianta z archivu | 2 | 500 | 4.00 | 250 250 |
| throw | Bez samostatné vazby | Varianta z archivu | 2 | 350 | 5.71 | 150 200 |
| climbidle | Bez samostatné vazby | Varianta z archivu | 2 | 1458 | 1.37 | 560 898 |
| powerupswipe | Bez samostatné vazby | Varianta z archivu | 8 | 286 | 27.97 | 25 25 25 1 125 35 25 25 |
| duckpowerupswipe | Bez samostatné vazby | Varianta z archivu | 6 | 366 | 16.39 | 50 50 1 200 25 40 |
| jumppowerupswipe | Bez samostatné vazby | Varianta z archivu | 5 | 326 | 15.34 | 50 1 125 75 75 |
| ninjakick | Bez samostatné vazby | Varianta z archivu | 6 | 225 | 26.67 | 25 25 25 50 50 50 |
| quickland | Bez samostatné vazby | Varianta z archivu | 1 | 25 | 40.00 | 25 |
| punch | Bez samostatné vazby | Varianta z archivu | 3 | 135 | 22.22 | 35 50 50 |
| duckattack | Bez samostatné vazby | Varianta z archivu | 4 | 340 | 11.76 | 40 225 50 25 |

## Scarlet v Single Player

`SoloScarlet` v `ControllableComponent.cpp` mapuje 58 klipů podle
`scarlet-animations.html` na existující kresby Scarlet. Snímek určuje
index v běžící animaci hráče 1. Délku útoků, okamžik zásahu, munici i kolize
nadále řídí původní sólo ovladač. `RenderComponent.h` odděluje zobrazenou
kresbu od obrázku používaného herní logikou. Obrácená orientace kreseb
Scarlet tak nemění směr odhození po zásahu. `ScarletFlip.h` sdílí fáze otočky
mezi sólo hráčem a druhým hráčem v co-opu a PvP.

## Směr salta Scarlet

V sólu, co-opu i PvP spouští každý čtvrtý skok salto dopředu. Pokud Scarlet
běžela po zemi a do 150 ms se odrazí opačným směrem, provede salto vzad
bez ohledu na pořadí skoku. Takový skok se také započítá do čtveřice.
Při svislém odrazu se použije směr, kterým se Scarlet dívá.

V `RauxControllableComponent.cpp` sleduje `ReadInput` poslední pohyb po
zemi v obou směrech. `VOnStartJumping` zvolí směr otočky a uloží natočení
spritu při odrazu. `UpdateScarlet` používá kresby 30–37 a 24 fází po 15 ms
(celkem 360 ms). Pro salto dopředu prochází úhly od 360° k 0°, pro salto
vzad od 0° k 360°. Řízení ve vzduchu mění dráhu bez přetočení kresby během
salta. Útok nebo zásah animaci přeruší. V logu se objeví `[SCARLET]`
s druhem salta a směrem.

## Rozdíly u Scarlet

X na zemi vybírá sek (40 %), bodnutí (25 %), úder (15 %) nebo kop (20 %). Bodnutí Scarlet trvá 375 ms (50, 50, 175, 50, 50 ms). Výpad zasáhne ve 100 ms. Úder pěstí má časování Clawova zvedáku. ↓ + X vynutí nízký sek, X ve vzduchu sek ve skoku. Vlastními pohyby Scarlet zůstávají bloky a salto. Kameru řídí první hráč. Sekvence smrti v PvP končí resetem kola po třech sekundách. Přehrávač ukazuje mapování podle délky klipů Clawa, takže načasování přechodů daných fyzikou a resetem kola se může lišit.

## Historie změn

- **2026-12-19:** Sólo Scarlet má mapování kreseb na 58 klipů hráče 1
  a stejné směrové salto jako druhý hráč.

- **2026-12-19:** Přidáno salto dopředu ve směru skoku a salto vzad po rychlé změně směru.
