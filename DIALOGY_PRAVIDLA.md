# Rozhovory Clawa a Scarlet: kdy je hra pouští

Stav: **napojeno a nahráno** (všech 31 rozhovorů). Texty a názvy
souborů jsou v [DIALOGY.md](DIALOGY.md). Rozhovor, ke kterému chybí
nahrávka, hra přeskočí. Rozhovory běží jen v co-opu.

Majitel vybral dvě skupiny: situace, které hra už pozná, a malé nové
detekce. Pravidla hry se nemění. Zásah parťáka dál nic nedělá
a nemá ani žádnou hlášku.

## Soubory a formát

- Zdrojové MP3 v `assets-src/duo-voice/`, herní WAV v
  `Build_Release/duo-voice/`. Formát jako ostatní hlášky: WAV, 8 bit
  unsigned, mono, 22 050 Hz. Převod obou složek najednou:
  `uv run --with av --with numpy python tools/convert_scarlet_voice.py`.
  Neznámé názvy souborů převodník ohlásí.
- Název: `<scénář>_<NN>_<kdo>`. Repliky se stejným `NN` patří k sobě.
- Kde Claw odpovídá původní hláškou, je v tabulce její číslo
  z `/CLAW/SOUNDS/`.

## Situace, které hra už pozná

| Scénář | Kdy | Pořadí |
|---|---|---|
| `idle_reply` | Claw při nečinnosti řekne původní hlášku: 01 = 1055, 02 = 1110038, 03 = 1057, 04 = 1110037, 05 = 1110057, 06 = 1056. Šance 60 %. | Claw (původní), Scarlet |
| `idle_banter` | místo běžné hlášky Scarlet při nečinnosti, šance 50 % | Scarlet, Claw |
| `level_start` | začátek levelu, místo `coop_level_start` (800 ms po dopadu Clawa) | 01, 03: Scarlet, Claw. 02: Claw, Scarlet |
| `level_end` | konec levelu, místo `coop_level_end` (po 500 ms) | Scarlet, Claw |
| `claw_fell` | Claw zemře na smrtící ploše (propast, dehet, voda), 700 ms po smrti | Scarlet hned, Claw až stojí na checkpointu (čeká nejvýš 15 s) |
| `boss_down` | poražený boss, po 1200 ms | Scarlet, Claw. U 01 Claw původní 1110033 „Haha!“ |

Hláška 1055 („Mirror, mirror…“) byla v původním kódu vypnutá. V co-opu
ji Claw zase říká, aby na ni Scarlet mohla odpovědět. V sólu zůstává
vypnutá.

## Malé nové detekce

| Scénář | Kdy | Pořadí |
|---|---|---|
| `saved` | jeden zabije nepřítele, který byl ve stavu útoku a jeho nejbližším cílem byl ten druhý. Po 300 ms. | 01, 02: zachránila Scarlet (Scarlet, Claw). 03, 04: zachránil Claw (Claw, Scarlet) |
| `kill_steal` | nepřítele zasáhl jeden a do 3 s ho dorazil druhý. Šance 50 %, po 300 ms. | 01, 02: ukradl Claw (Scarlet, Claw; u 01 Claw původní 1110058 „Touché!“). 03: ukradla Scarlet (Claw, Scarlet) |
| `combo` | oba zasáhnou stejného nepřítele do 500 ms, u jednoho nepřítele jen jednou. Bez bonusu k bodům. | Scarlet, Claw. U 01 Claw původní 1110033 „Haha!“ |
| `partner_low` | zdraví klesne z 25 a víc pod 25 (ne smrt) | 01, 02: zraněný Claw (Scarlet, Claw). 03: zraněná Scarlet (Claw, Scarlet) |
| `personal_space` | oba vteřinu na laně nebo žebříku, nejvýš 64 px vodorovně a 160 px svisle od sebe. Znovu až poté, co se rozdělí. | Scarlet, Claw |

Když rozhovor o zabití začne, hlášky při zabití (Clawova i Scarletina)
se nepustí, aby do rozhovoru nemluvily.

## Pravidla přehrávání

- Rozhovor běží přes `ScarletVoice` (střídání hlasů, vykřičník nad tím,
  kdo mluví). Druhá replika začne 250 ms po konci první (`TURN_GAP_MS`)
  a stejná pauza je i po konci rozhovoru.
- Po dobu rozhovoru `ScarletVoice::IsSpeaking()` vrací true. Ostatní
  hlášky Scarlet ani Clawovy hlášky do něj nevstoupí. Výjimkou jsou
  Clawovy krátké zaúpění při zásahu.
- **Události** (`level_start`, `level_end`, `claw_fell`, `boss_down`)
  přeruší, co se právě říká, nemají odstup a nepočítají se do
  společného limitu.
- **Ostatní scénáře** začnou jen v tichu, mají vlastní odstup (30 s
  pro `saved`, `kill_steal`, `combo`, 60 s pro zbytek) a mezi začátky
  dvou takových rozhovorů musí být aspoň 20 s.
- Stejné `NN` se nepustí dvakrát po sobě, když je na výběr.
- Smrt kteréhokoli hráče rozhovor zruší, stejně jako načtení levelu.
- Replika, která nemůže začít do 4 s od svého času (u `claw_fell` do
  15 s), shodí celý rozhovor.
- Chybí-li nahrávka některé repliky, rozhovor se nevybere vůbec.
- Log: `[VOICE] conversation <scénář>_<NN>`, pak každá replika
  s časem a délkou, případně `cancelled` nebo `dropped`.

## Kde to je v kódu

| Kde | Co |
|---|---|
| `GameApp/ScarletVoice.*` | `Converse`, `InConversation`, `CancelConversation`, `NoteClawDeath`. Tabulka `EXCHANGES` (každý rozhovor, kdo začíná, která Clawova původní hláška), odstupy a časy jako pojmenované konstanty. Odpověď na Clawovu hlášku startuje v `NoteSoundPlayed`. |
| `Actor/Components/RauxControllableComponent.cpp` | `level_start`, `idle_banter`, `boss_down` (`BossFightEndedDelegate`), `UpdateConversations` (`partner_low`, `personal_space`), zrušení při smrti Scarlet. |
| `Actor/Components/ControllableComponent.cpp` | Hláška 1055 v co-opu, `NoteClawDeath` při smrti Clawa. |
| `Actor/Components/EnemyAI/EnemyAIComponent.cpp` | `NoteCoopHit` (`combo`), `NoteCoopKill` (`saved`, `kill_steal`). |
| `Actor/Components/PickupComponents/PickupComponent.cpp` | `level_end`. |
| `tools/convert_scarlet_voice.py` | Převod `assets-src/duo-voice/` a kontrola názvů (`DUOS`). |

## Na později (zatím se nedělá)

Mění hratelnost, každá potřebuje samostatné rozhodnutí majitele:

- **Závod o poklad:** hra počítá poklady každého hráče, na konci levelu
  rozhovor o vítězi.
- **Výskok z hlavy parťáka:** Scarlet se odrazí od Clawovy hlavy jako
  u Maria.
- **Oživení Clawa:** Scarlet má pár sekund na to, aby k padlému Clawovi
  doběhla a zachránila mu život.

## Historie změn

- **2026-12-19:** Nahrávky od majitele převedené do `Build_Release/duo-voice/`
  (53 souborů). Se skutečnými nahrávkami ověřeno `level_start`,
  `idle_banter` a `idle_reply` (Scarlet odpověděla na „Mirror, mirror…“
  254 ms po Clawovi). Scénáře ze soubojů, `claw_fell`, `boss_down`,
  `partner_low`, `personal_space` a `level_end` zatím neověřené, potřebují
  hru s gamepadem.

- **2026-12-19:** Rozhovory napojené do hry (obě vybrané skupiny).
  Ověřeno se zástupnými nahrávkami z hlasové syntézy Windows, které se
  po testu smazaly: `level_start` a `idle_banter` proběhly s pauzou
  250 ms mezi replikami. Zbytek scénářů zatím neověřený.

- **2026-12-19:** Pravidla oddělena od textů k nahrání (DIALOGY.md).
  Majitel vybral situace, které hra už pozná, a malé nové detekce.
  `combo` je bez bonusu k bodům, aby neměnil pravidla.
