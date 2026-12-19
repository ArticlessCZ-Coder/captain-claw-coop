# Online co-op přes P2P: návrh (zatím neimplementováno)

V nabídce **Multiplayer → Online Coop** jsou vidět **Host Game** a
**Join Game**. Obě položky jsou zašedlé a nelze je aktivovat. Back,
Escape a tlačítko B vracejí do Multiplayer. Stránku přidává
`AddCampaignPages` v `UserInterface/UserInterface.cpp`.

Síťová hra je zatím v návrhu. Tento dokument
popisuje, na čem se majitel domluvil, aby na to mohl navázat kdokoli
(Claude Code, Codex nebo člověk) bez dalšího vyjednávání. Při implementaci
ho přepiš na popis skutečného stavu a doplň Historii změn.

## Požadavky majitele

- **Zdarma.** Žádný placený server ani služba.
- **Bez složitých registrací.** Hráč si nezakládá žádný účet.
- **Bez dalšího softwaru.** Žádný Tailscale, Hamachi, ZeroTier, Steam
  klient. Vše je přímo ve hře.

Z toho vyplývá, co **nepoužijeme**:

| Možnost | Proč ne |
|---|---|
| Tailscale, ZeroTier, Hamachi | Další software a účet |
| Steamworks (Steam Networking) | Poplatek 100 $, nutný běžící Steam |
| Epic Online Services | Uzavřená knihovna, nejde slučitelně s GPLv3 OpenClawu |
| Vlastní dedikovaný server | Hostování něco stojí a někdo ho musí udržovat |
| TURN relay | Zdarma a bez registrace žádný spolehlivý není; přihlašovací údaje v open-source klientovi by někdo zneužil |

## Model hry: hostitel rozhoduje (host-authoritative)

- **Hostitel** spouští celou hru jako dnes v lokálním co-opu: Claw,
  Scarlet, nepřátelé, fyzika, sbírání pokladů, ukládání.
- **Klient** posílá jen stav svého gamepadu (tlačítka a osy) a hraje za
  Scarlet. Od hostitele dostává snímky stavu asi **20× za sekundu**
  (pozice, animace, směr, životy actorů, HUD, zvukové události)
  a mezi nimi interpoluje.
- **Každý hráč má vlastní `CLAW.REZ`.** Grafika a zvuky se po síti
  neposílají, jen ID a čísla. `CLAW.REZ` se nikdy nedává do gitu.
- **Lockstep nejde.** Při něm by oba počítače počítaly hru souběžně
  a posílaly si jen vstupy. Engine ale má proměnný krok fyziky (Box2D
  s proměnným dt) a náhodu přes `rand()` (útoky, regroup, šance hlášek).
  Obě kopie hry by se rychle rozjely.
- Veškerý síťově důležitý stav co-opu je v `CoopSession`
  (`Engine/GameApp/Coop.h`), viz AGENTS.md. Rozhodnutí s náhodou
  (`rand()`) se smí dělat jen na hostiteli.

## Jak se hráči spojí

### Cesta 1: přímá IP a UPnP
Hostitel otevře UDP port na routeru přes UPnP (knihovna **miniupnpc**,
licence BSD). Klient zadá IP adresu hostitele.
- Plus: bez jakéhokoli serveru, nejmenší zpoždění.
- Minus: nefunguje, když je hostitel za CGNAT nebo má UPnP vypnuté.
  Zadávání IP je nepohodlné.

### Cesta 2: prorážení NAT (ICE/STUN)
Stejná technika jako u videohovorů. Knihovna **libjuice** (MPL-2.0, malá,
v C) zjistí přes veřejný STUN server (např. `stun.l.google.com:19302`,
zdarma, bez registrace) veřejnou adresu a oba počítače si prorazí přímé
spojení. Data pak tečou napřímo.

Počítače si musí jednou vyměnit své adresy (SDP/ICE kandidáty):
- **2a, ručně:** hostitel dostane dlouhý kód a pošle ho třeba přes Discord.
  Klient ho vloží a pošle zpátky svůj. Nulová závislost na čemkoli.
- **2b, krátkým kódem `CLAW-7K3Q`:** výměnu udělá bezplatná veřejná služba
  bez účtu, např. **ntfy.sh** (jednoduchá schránka na zprávy přes HTTP).
  Téma zprávy i šifrovací klíč se odvodí z kódu, takže cizí nepřečte
  IP adresy. Kód musí mít dost entropie, aby se nedal uhodnout.

### Cesta 3: kombinace (doporučeno)
Menu „Hrát online“:
1. **Hostitel** dostane krátký kód (2b) a na pozadí zkusí UPnP (1).
2. **Klient** zadá kód. Hra zkusí prorazit spojení. Když selže, nabídne
   zadání přímé IP (1).
3. Když ntfy.sh nefunguje, zbývá ruční výměna kódu (2a). Hra tak není
   závislá na žádné cizí službě.

## Potřebují hráči veřejnou IP?

Ne. Klient ji nepotřebuje nikdy.

| Cesta | Hostitel | Klient |
|---|---|---|
| Přímá IP na místní síti | ne | ne |
| Přímá IP a UPnP přes internet | **ano**: veřejná IPv4 bez CGNAT, nebo IPv6 | ne |
| Prorážení NAT (STUN) | ne | ne |

Prorážení selže hlavně, když mají **oba** hráči tvrdý (symetrický) NAT:
někteří mobilní operátoři, firemní sítě, CGNAT. Když ho má jen jeden,
většinou to projde. **IPv6** pomáhá: s ní má každé zařízení veřejnou
adresu a spojení skoro vždy projde, proto ji podporovat od začátku.

Jak si hráč ověří svou situaci: porovná adresu z webu typu
whatismyip.com s WAN adresou v administraci routeru. Shodné znamená
veřejnou IP. Rozdílné nebo WAN v rozsahu `100.64.0.0` až
`100.127.255.255` znamená CGNAT. Návrh: hra by tohle při hostování
zjistila sama (STUN vs. UPnP adresa) a ukázala hráči, jestli je
dosažitelný přímo.

## Postup implementace

Každý krok má být samostatně hratelný a otestovatelný.

1. **Síťová vrstva a přímá IP na místní síti.** Spojení (návrh: ENet
   nad UDP, MIT licence), protokol vstupů a snímků, hostitel a klient,
   interpolace na klientovi, odpojení a opětovné připojení. Testovatelné
   na jednom PC se dvěma okny hry (`127.0.0.1`). Tohle je nejtěžší část.
2. **UPnP** (miniupnpc) pro hru přes internet, když to router dovolí.
3. **Prorážení NAT** (libjuice + STUN) s ruční výměnou kódu.
4. **Krátký kód** přes ntfy.sh se šifrovaným obsahem.

Otevřené otázky pro krok 1:
- Které actory a jaký jejich stav posílat (pozice, frame animace, zrcadlení,
  životy, alfa), a jak je na klientovi vytvářet bez vlastní logiky.
- Zvuky: posílat ID zvukových událostí, ne přehrávat je z lokální simulace.
- Ukládání hry jen u hostitele.
- Pauza a menu: co se stane, když jeden hráč otevře menu.

## Historie změn

- **2026-12-19:** Klávesa O v Multiplayer otevírá Online Coop. Neaktivní
  položky používají původní hnědou paletu popsanou v [COOP.md](COOP.md).

- **2026-12-19:** Do hlavního menu přibyla stránka Online Coop s neaktivními
  volbami Host Game a Join Game. Neotevírá žádné síťové spojení.

- **2026-12-19:** Sepsán návrh online co-opu podle požadavků majitele
  (zdarma, bez registrací, bez dalšího softwaru). Zatím bez kódu.
