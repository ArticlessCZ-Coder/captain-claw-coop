# Online co-op pro dva hráče

## Předání mezi Codexem a Claudem

**Aktualizováno 2026-12-19 · Codex · fáze 2 rozpracovaná**

- **Hotovo** — V Multiplayer → Online Coop jsou neaktivní Host Game a Join Game.
  Klávesa O otevře stránku, Back, Escape a B vracejí do Multiplayer.
  `AddCampaignPages` je v `OpenClaw/Engine/UserInterface/UserInterface.cpp`.
- **Hotovo** — Fáze 1. Skutečná hra přijímá vstupy z testovacího procesu a vrací očíslovaný stav.
- **Rozpracováno** — Fáze 2. Druhá instance hry jako klient na stejném PC.
- **Další krok** — Přenést číslo mapy v Draw, po úplném snímku načíst odpovídající mapu a otestovat přechod 1 → 2 bez zápisu klienta.
- **Kdo pracuje** — Nikdo. Prototyp je připravený k převzetí.
- **Blokátory** — Pro další lokální test žádné. Účet provozovatele bude potřeba až pro
  nasazení internetové služby. Žádné tajné údaje do dokumentace.
- **Poslední ověření** — `test-online.ps1` prošel (49,8 ms do potvrzeného snímku), `test-viewer.ps1` přijal 20 snímků na první mapě. `test-coop.ps1` prošel lokálně na mapách 1–11.

### Jak navázat s malým rozpočtem tokenů

1. Přečti tuto sekci, řádek aktivní fáze a `git status --short`. Zkontroluj
   změny v dotčených souborech. Pokud na stejné části pracuje druhý agent,
   domluv předání nebo pokračuj v nezávislé práci.
2. **Po každém funkčním kroku, testu, změně rozhodnutí či blokátoru a před
   přerušením práce** přepiš stav nahoře a aktualizuj řádek fáze. Uvolni
   převzatou práci při předání. Nečekej na konec dlouhé relace.
3. Do historie přidej stručný záznam. U rozpracované práce uveď i neuložené
   změny v pracovním stromu, poslední chybu a přesný další krok. Stav hotovo
   použij až po ověření kritéria. Každý dokončený a ověřený krok ulož do samostatného commitu.

Šablona záznamu do historie:

`Datum · agent · fáze | výsledek | soubory / commit | test a výsledek | zbývá / blokátor`

## Co uvidí hráči

1. Hostitel vybere **Host Game**. Hra ukáže jednorázový kód, například
   `K7M4-9X2P`, tlačítko **Copy Code** a stav čekání.
2. Spoluhráč zvolí **Join Game**, vloží kód přes Ctrl+V nebo jej opíše
   a potvrdí **Connect**. Přijímat malá i velká písmena, ignorovat mezeru
   a pomlčku. Hráči si předají jen jeden kód.
3. Oba vidí stav spojení a výběr úrovně. Pro první verzi hostitel ovládá
   Clawa a vybírá ze své co-op kampaně, host ovládá Scarlet. Později
   nabídnout výměnu rolí a volbu klávesnice nebo gamepadu.
4. Při výpadku krátce pozastavit hru a automaticky zkusit návrat.
   Při neúspěchu nabídnout opakování nebo návrat do menu. Rozlišit
   neplatný kód, obsazenou místnost, jinou verzi hry a nedostupnou službu.

Hráči nepotřebují účty, další program, veřejnou IP, ruční výměnu adres,
přesměrování portů ani změnu routeru. Každý potřebuje svou instalaci
se souborem `CLAW.REZ` a kompatibilní verzi hry. Ani relay nezaručí spojení
v síti, která blokuje veškerou potřebnou komunikaci.

## Schválený směr a technické volby

- **Místnost** — Cloudflare Worker propojí dva klienty přes krátký kód
  a předá jim údaje potřebné ke spojení. Pro každou místnost potřebujeme
  dočasný stav a atomické přijetí právě jednoho hosta. Kandidátem je
  Durable Object. Přes Worker nemá proudit běžný herní provoz.
- **Přenos** — ICE se STUN zkusí přímou cestu přes IPv4 nebo IPv6.
  Pokud se klienti nespojí přímo, automaticky použít TURN relay.
  Hráč nic nepřepíná. Původní návrh s UPnP, veřejnou schránkou ntfy.sh
  a ruční výměnou IP nebo dlouhých kódů je tímto nahrazen.
- **Ochrana místnosti** — Náhodný kód s krátkou platností a omezením počtu
  pokusů. Po připojení kód zneplatnit. Pro návrat použít samostatné dočasné
  oprávnění. Připojení ke službě přes HTTPS, herní přenos šifrovaný
  i přes relay. Neukládat kódy, přístupové údaje ani adresy hráčů do logu.
- **Knihovna je otevřená volba.** Ověřit např. WebRTC DataChannels
  přes libdatachannel, podporu Windows Win32, licence a sestavení.
  ENet z původního plánu je kandidát, pokud se prokáže použitelná integrace
  s ICE, TURN a šifrováním. Neudržovat dva různé herní protokoly.
  [Proč TURN](https://webrtc.org/getting-started/turn-server).

## Model hry

Hostitel simuluje celý svět včetně obou hráčů, bossů, fyziky, náhody,
dialogů a checkpointů. Ukládá do svého `COOP-SAVES.XML`. Klient posílá
vstupy a vykresluje stav hry z vlastních dat. Nepřenášet grafiku ani zvuky.
Kvůli proměnnému kroku Box2D a náhodě nespoléhat na identickou simulaci
na obou počítačích.

Výchozí návrh je 20 snímků stavu za sekundu s interpolací na klientovi.
Změřit odezvu skoku a útoku a podle výsledku upravit frekvenci či přidat
lokální předvídání. Rozlišit průběžný stav od spolehlivě doručovaných
událostí. Nepřehrávat stejnou hlášku či zásah dvakrát.

Začít u `OpenClaw/Engine/GameApp/Coop.h`, `RauxControllableComponent.cpp`
a `BaseGameLogic.cpp`. `CoopSession` obsahuje stav dvojice. Pro síť
bude také potřeba synchronizovat identitu, vznik a zánik objektů, pohyb,
animace, životy, střely, předměty, HUD a události zvuků. Přenášet hodnoty
a ID, nikdy ukazatele. Zachovat lokální režimy bez závislosti na internetu.

## Plán a kritéria dokončení

| Fáze | Stav | Ověřit před označením za hotové |
|---|---|---|
| 0 · Nabídka | Hotová kostra | Host Game a Join Game jsou viditelné a neaktivní. |
| 1 · Lokální přenos | Hotovo | Dva procesy na jednom PC si bez účtu a bez cloudu vymění vstup a očíslovaný stav. Změřit odezvu a odmítnout jinou verzi protokolu. |
| 2 · Hratelná LAN | Dvě instance na jednom PC, mapa 1 | Na dvou instancích funguje pohyb, skok, boj, sběr, smrt, checkpoint a přechod úrovně. Ukládá jen hostitel. |
| 3 · Místnosti | Čeká | Host vytvoří kód, druhý hráč se připojí, třetí je odmítnut. Ověřit vypršení kódu a zrušení místnosti. Nejprve lokálně. |
| 4 · Internet | Čeká | Na různých sítích ověřit přímé spojení i vynucený relay přes TURN. Změřit přenos dat v obou režimech. |
| 5 · Výpadky a pohodlí | Čeká | Ověřit znovupřipojení, synchronizaci po návratu, pauzu, ping, chybové zprávy a volbu postav. |

U každé změny hry sestavit `sh build_win.sh`, spustit `& .\test-coop.ps1`
pro lokální regresi a uvést zvlášť síťový test se dvěma procesy, jeho
příkaz a výsledek. Dvě instance testovat s oddělenými pozicemi a logy.

## Lokální prototyp ve Windows

Sestav `sh build_win.sh` a v PowerShellu v kořeni spusť `& .\test-online.ps1`.
Test používá vlastní dočasný adresář a kopii hry. Druhý proces (PowerShell)
se připojí k hostiteli `openclaw-coop.exe --online-loopback`. Winsock UDP
poslouchá jen na 127.0.0.1 na portu zvoleném Windows. Jde o vývojový
transport bez nové knihovny pro Win32, bez šifrování a bez přístupu z LAN.
Nenahrazuje budoucí zabezpečený transport pro internet.

Verze 1 používá 32bitová čísla v síťovém pořadí bajtů. Hlavička obsahuje
značku CLAW, verzi, typ a ID relace. Typy 1 až 6 jsou pozdrav, přijetí,
neshoda verze, vstup, stav a odchod. Vstupy mají pořadí, dvě osy a šest
tlačítek. Hostitel ignoruje staré či neplatné pakety. Po 250 ms bez vstupu
uvolní ovládání, po 3 s uvolní místo. Nejvýše 20× za sekundu posílá číslo
snímku, potvrzený vstup, čas, pozice a zdraví obou postav, zbraň, munici
a bublinu Scarlet. Implementace je v `GameApp/Online.cpp`.

### Druhá instance

`test-viewer.ps1` spouští dvě kopie hry v oddělených dočasných adresářích.
Hostitel hlásí port v logu, klient se spustí s `--online-view PORT`.
Obě okna musí běžet na stejném PC. Klient posílá šipky, mezerník, levý Ctrl
a Alt, levý Shift, pravý Ctrl a Backspace nebo vstup z gamepadu. Escape ukončí klienta.

V `GameApp/Online.cpp` žádá ViewHello (7) navíc o Draw (8). Klient skládá
jen úplné snímky, interpoluje kameru a objekty a kreslí je v pořadí hostitele
nad lokální mapou. PidLoader a RauxControllableComponent přiřazují obrázkům ID.
BaseGameApp u klienta vynechá simulaci při hraní. GameHUD čte hodnoty hostitele.
Zatím pouze první mapa, chybí synchronizace zvuku a přechodů mezi úrovněmi.

## Co bude potřeba od majitele

- **Teď nic.** Fáze 1 a 2 a lokální prototyp místností nevyžadují účet,
  doménu, přístup k routeru ani platební metodu.
- **Před veřejným nasazením** založit nebo použít vlastní účet Cloudflare
  a přihlásit se lokálně k nasazení Workeru. Ověřit dostupnost služeb,
  aktuální tarify a případný požadavek na fakturaci. Vlastní doménu
  pro prototyp neplánujeme.
- **Před zapnutím TURN** potvrdit rozpočet. Výchozí požadavek je 0 USD.
  Bez souhlasu majitele nezapínat placený provoz. Pokud nelze garantovat
  nulové výdaje, ponechat veřejný relay vypnutý a sdělit omezení.
  Upozornění na spotřebu samo o sobě nezastavuje účtování.
- **Pro závěrečný test** dva počítače na různých sítích, ideálně jeden
  přes mobilní hotspot. Účty pro samotné hráče nevznikají.

### Provoz a přístupové údaje

Podle [ceníku TURN](https://developers.cloudflare.com/realtime/turn/faq/)
při kontrole 19. 12. 2026 nabízí Cloudflare bezplatný STUN, pro TURN
1 000 GB před účtováním a pak 0,05 USD/GB. Před zapnutím ověřit i
[limity Workers](https://developers.cloudflare.com/workers/platform/pricing/).
Bezplatná kvóta není pevný strop nákladů. Počítat se skutečně naměřeným
objemem provozu přes relay.

Dlouhodobý klíč TURN patří pouze do tajných proměnných backendu. Herní
klient dostane jen [dočasné přihlašovací údaje](https://developers.cloudflare.com/realtime/turn/generate-credentials/).
Hesla ani tokeny nevkládat do chatu, dokumentace, repozitáře ani EXE.

## Historie změn

- **2026-12-19 · Codex · 2** — V test-online.ps1 se Scarlet při výpadku vrací po prošlém úseku. Prošlo pět běhů za sebou, příčinu původního selhání se nepodařilo potvrdit. Čistý build, test-viewer.ps1 nyní čeká na 20 úplných snímků z Online.cpp a kontroluje absenci COOP-SAVES.XML. Náhledy v Build_Release/online-{host,viewer}-preview.png. Následuje přechod mapy.

- **2026-12-19 · Codex · 2** — test-viewer.ps1 prošel, 10 029 PID a 31 objektů v prvním snímku. Dočasný test skoku, pohybu a výstřelu ukázal změnu munice 10 → 9 a shodu 99,94 % pixelů u jedné dvojice snímků. Při opakování test-online.ps1 selhala kontrola zastavení.

- **2026-12-19 · Codex · 2** — Sestaven první klient `--online-view PORT`.
  Přenáší ID obrázků, HUD a kameru. Ověřit `& .\test-viewer.ps1` ve dvou
  procesech s oddělenými adresáři.

- **2026-12-19 · Codex · 1** — `test-online.ps1` prošel, 16 vstupů,
  Scarlet x=623 → 745, žádný posun Clawa, změna zbraně, kontrola verze,
  pořadí a zastavení po výpadku. Průměr 53,8 ms, maximum 109 ms.

- **2026-12-19 · Codex · 1** — Odklad nepomohl. `PumpMenuKeys` bez připojeného
  fyzického ovladače spotřeboval vzdálený stisk před Scarlet. Odděleno čtení
  fyzického gamepadu od vzdáleného, obnoveno původní časování testu.

- **2026-12-19 · Codex · 1** — Windows build prošel. První `test-online.ps1`
  pohnul Scarlet z x=623 na 747, Claw zůstal na 689. Přepnutí zbraně
  těsně po startu se neprojevilo, opakuji test po úvodní sekvenci.

- **2026-12-19 · Codex · 1** — Přidán prototyp `Online.cpp` a vstup pro
  Scarlet přes `--online-loopback`. První konfigurace CMake odmítla linkování
  z podadresáře. Winsock přesunut do kořenového seznamu knihoven. Následuje sestavení a test.

- **2026-12-19 · Codex · návrh** — Dohodnut krátký kód, automatické P2P
  a záložní TURN. Doplněn stav předání a plán testů v `ONLINE.md`,
  pravidlo aktualizací v `AGENTS.md`. Bez změn hry. Následuje fáze 1.

- **2026-12-19:** Klávesa O v Multiplayer otevírá Online Coop. Neaktivní
  položky používají původní hnědou paletu popsanou v [COOP.md](COOP.md).

- **2026-12-19:** Do hlavního menu přibyla stránka Online Coop s neaktivními
  volbami Host Game a Join Game. Neotevírá žádné síťové spojení.

- **2026-12-19:** Sepsán návrh online co-opu podle požadavků majitele
  (zdarma, bez registrací, bez dalšího softwaru). Zatím bez kódu.
