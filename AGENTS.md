# Captain Claw Coop: pravidla pro každého, kdo do repa přispívá

Platí pro lidi i pro AI agenty. Codex čte tento soubor (`AGENTS.md`) přímo,
Claude Code přes `CLAUDE.md`, který ho jen importuje. Pravidla se mění jen
tady. Majitel projektu
vyžaduje **pečlivou dokumentaci každé změny**. Práce, která ji nemá, není
hotová.

Cíl projektu: OpenClaw (C++ port Captain Claw) → PvP aréna → lokální co-op →
online co-op přes P2P (hostitel řídí hru, záloha přes TURN). Majitel komunikuje česky,
dokumentace pro hráče a majitele je česky. Komentáře v kódu a commit
zprávy jsou anglicky, jako ve zbytku repa.

**Co je vidět na GitHubu, je anglicky** (rozhodnutí majitele,
2026-12-19): `README.md`, popis repozitáře, `README.md` ve složkách,
názvy a popisy vydání, commit zprávy. Podrobné `.md` dokumenty v kořeni
zůstávají česky a README na ně odkazuje s poznámkou, že jsou česky. Když
přidáš funkci, kterou hráč uvidí, doplň ji i do anglického README
(oddíl Features).

## Kde je co popsané

| Soubor | Obsah |
|---|---|
| [COOP.md](COOP.md) | Lokální co-op Claw + Scarlet: spuštění, ovládání, pravidla, kamera a bublina, architektura, testy |
| [PVP.md](PVP.md) | PvP aréna (Le Rauxe / Scarlet), sestavení na Windows |
| [SCARLET_ANIMACE.md](SCARLET_ANIMACE.md) | Časování Clawových animací a jak na ně Scarlet navazuje |
| [SCARLET_HLASKY.md](SCARLET_HLASKY.md) | Hlášky Scarlet: texty, názvy souborů, převod, kdy je hra pouští |
| [ONLINE.md](ONLINE.md) | Online co-op, aktuální stav předání mezi agenty, další krok, testy a provoz |
| [DIALOGY.md](DIALOGY.md) | Rozhovory Clawa a Scarlet: anglické texty a názvy souborů k nahrání |
| [DIALOGY_PRAVIDLA.md](DIALOGY_PRAVIDLA.md) | Kdy a v jakém pořadí hra rozhovory pouští |
| [MIYOO_PORT.md](MIYOO_PORT.md) | Změny zděděné z forku pro Miyoo Mini |
| `build_win.sh` | Sestavení na Windows (VS Build Tools 2026, 32 bit) |
| `test-coop.ps1` | Smoke test co-opu přes levely 1–11 |
| `tools/convert_scarlet_voice.py` | Převod nahrávek hlášek Scarlet do herního formátu (viz SCARLET_HLASKY.md) |
| `assets-src/` | Zdrojové soubory podkladů (MP3 hlášek), ze kterých se dělají herní data |
| `artwork/` | Ilustrace projektu (README, náhled na GitHubu). Vytvořil Codex, viz `artwork/README.md` |

## Povinné u každé změny

1. **Dokumentace pro lidi.** Každá změna chování, ovládání, spouštěcích
   parametrů nebo formátu uložených her se zapíše do příslušného `.md`
   (česky). Nová funkce bez vlastního dokumentu dostane nový `.md` a odkaz
   v tabulce výše. Popisuj, *co* to dělá a *proč*, včetně čísel (poškození,
   časy, vzdálenosti) a toho, kde v kódu žijí.
2. **Historie změn.** Na konec dotčeného dokumentu (sekce „Historie změn“)
   přidej datum a jednu až dvě věty o změně.
3. **Komentáře v kódu.** Každá nová třída, struktura, pole a netriviální
   funkce má komentář, který vysvětlí účel a důvod, ne jen přepis kódu.
   Magická čísla dostanou pojmenovanou konstantu nebo komentář s původem
   (např. „z CLAW/ANIS“, „změřeno ve hře“). Když měníš kód, oprav
   i komentář, který přestal platit.
4. **Logování.** Důležité herní události loguj s prefixem (`[COOP]`,
   `[PVP]`, …), aby šly ověřit z `Build_Release/log.txt` i testem.
5. **Ověření před commitem.**
   - `sh build_win.sh` projde bez chyb.
   - Co-op: `& .\test-coop.ps1` projde všemi levely (spouštět přes `&`,
     ne `powershell -File`, jinak se `-Levels 1,2` načte jako 12).
   - Co se nedá ověřit skriptem (ovládání gamepadem, pocit ze souboje),
     napiš v předávací zprávě jako **neověřeno**. Netvrď, že to funguje.
6. **Commity.** Malé a tematické, anglická zpráva ve stylu repa: první
   řádek říká, co se změnilo pro hráče nebo vývojáře, tělo vysvětluje proč.
   Po každém ověřeném kroku commitni vlastní změny včetně dokumentace.
   Ve sdílených souborech vybírej jen vlastní úpravy. Nic nepushuj
   a nezakládej vzdálený repozitář bez souhlasu majitele.
7. **Předání.** Na konci práce shrň majiteli (česky): co se změnilo, kde je
   to zdokumentované, co bylo otestováno a jak, co zůstává otevřené.

## Předávání online co-opu

Při práci na online co-opu začni sekcí „Předání“ v [ONLINE.md](ONLINE.md).
Zapiš převzetí fáze a soubory. Po každém funkčním kroku, testu, změně
rozhodnutí, zjištění blokátoru a před přerušením práce aktualizuj stav
nahoře, řádek fáze a stručnou historii. Uveď přesný další krok, aby mohl
Codex nebo Claude navázat bez čtení předchozí konverzace.

## Technické zásady

- Stav co-opu patří do `CoopSession` (`Engine/GameApp/Coop.h`). Jen ID
  a hodnoty, žádné ukazatele na actory. Je to budoucí síťový stav, takže
  se v něm nesmí nic schovávat jinde.
- Odbočky pro co-op a PvP drž za `Coop().enabled` / `IsPvP()`, aby sólo hra
  zůstala beze změny.
- Některé soubory mají konce řádků CRLF (např. `ActorFactory.cpp`,
  `AreaDamageComponent.cpp`). `sed -i` v Git Bash je převede na LF a celý
  diff pak změní každý řádek. Uprav je editorem nebo Pythonem a zkontroluj
  `git diff --stat`.
- Při testech hra spouští `MidiProc.exe`, který po zabití hry zůstává
  běžet. Ukončuj jen procesy, které jsi sám spustil (podle PID nebo cesty).
- `CLAW.REZ` (114 MB, autorská data původní hry) se do gitu nikdy nedává.
- U nových grafických a zvukových podkladů zapiš do dokumentace jejich
  původ a licenci.
