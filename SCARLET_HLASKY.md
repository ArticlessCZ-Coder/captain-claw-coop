# Hlášky Scarlet

Repliky Scarlet. Je chytrá, jízlivá a odvážná. Hlášky jsou
anglicky, protože ve hře mluví anglicky i Claw a všichni nepřátelé. Český
význam je v závorce, slouží jen jako vodítko pro překlad nebo nahrávání.

Všech 49 hlášek je nahraných a hra je přehrává (oddíl „Ve hře“ na
konci). Zdrojové MP3 jsou v `assets-src/scarlet-voice/`, herní WAV
v `Build_Release/scarlet-voice/`.

**Původ hlasu:** nahrávky vytvořil majitel projektu syntézou řeči
v ElevenLabs (2026-12-19) na placeném tarifu Creator. Placené tarify
ElevenLabs zahrnují komerční licenci k vygenerovanému zvuku, takže hlášky
jde zveřejnit i použít komerčně. Texty jsou z tohoto dokumentu.

## Odkud to vychází

Každá skupina odpovídá jedné situaci, ve které mluví Claw. U každé je
uvedený zvuk z `CLAW.REZ` (`/CLAW/SOUNDS/...`), konstanta ze
`SoundStrings.h` a co Claw říká. Clawovy repliky byly přepsané z původních
WAV souborů nástrojem Whisper (model `small.en`), ne z paměti. Přepis
označený (?) je nejistý.

Kdy Claw mluví (`ControllableComponent.cpp`):

- **zabití na blízko:** po zabití nepřítele mečem se náhodně vybere jedna
  z hlášek,
- **výstřel:** při výstřelu z pistole, s pravděpodobností 33 %,
- **dynamit:** při hodu dynamitem, s pravděpodobností asi 11 %,
- **power-up:** při sebrání meče,
- **zranění:** při zásahu,
- **nečinnost:** když hráč delší dobu nic nedělá.

Nad Clawem se při tom ukáže vykřičník (`m_pExclamationMark`), dokud hláška
hraje.

Scarletina povaha v praxi:

- **Chytrá:** komentuje, co vidí, a ví věci dřív než ostatní.
- **Jízlivá:** Clawa si dobírá jako rovnocenného parťáka, nepřátele jako
  amatéry. Nikdy není zlá, jen ostrá.
- **Odvážná:** do boje jde s chutí, nebezpečí ji baví, nestěžuje si.

Je to liška (podle kreseb v `scarlet-frames/`), Claw je kocour. Na tom
staví pár hlášek.

---

## Zabití na blízko

Claw (`SOUND_CLAW_KILL_MELEE1–6`, `LAND_LOVER1/2`): 1001 „Haha! Take
that!“, 1004A „Scallywag!“, 1004B „Scatterag!“ (?), 1010 „Chew on that!“,
1110058 „Touché!“, 1110059 nesrozumitelné (?), 1007A/B „Landlubber!“

| Scarlet | Význam |
|---|---|
| Was that your best? Pity. | To bylo tvoje maximum? Škoda. |
| Lesson's over. | Lekce skončila. |
| Too slow, too loud, too bad. | Moc pomalý, moc hlučný, smůla. |
| Next time, bring a sharper friend. | Příště si přiveď ostřejšího kamaráda. |
| Down you go, sweetheart. | A k zemi, zlato. |
| Bilge rat! | Krysa z podpalubí! |
| Touché — and goodbye. | Touché — a sbohem. |

## Výstřel z pistole

Claw (`SOUND_CLAW_KILL_PISTOL1`, 1003): „Eat lead!“

| Scarlet | Význam |
|---|---|
| Should've ducked. | Měl ses sehnout. |
| Faster than your sword, darling. | Rychlejší než tvůj meč, drahoušku. |
| Bang. Class dismissed. | Prásk. Hodina skončila. |

## Hod dynamitem

Claw (`SOUND_CLAW_SCREW_ALL_THIS`, 1009): přepis „Who owned this?!“ (?),
podle názvu konstanty spíš „Screw all this!“.

| Scarlet | Význam |
|---|---|
| Subtlety is overrated. | Jemnost je přeceňovaná. |
| Stand back. Or don't. | Ustupte. Nebo ne. |
| Fine — the loud way! | Tak jo — po hlučnějším! |

## Magie

Claw (`SOUND_CLAW_MAGIC_CLAW`, 1002): „Magic Claw!“ (přepis „Magic Floor!“)

| Scarlet | Význam |
|---|---|
| A little sorcery! | Trocha čarování! |
| Abracadabra — you're done. | Abrakadabra — konec s tebou. |

## Meče (power-upy)

Claw (`SOUND_CLAW_PICKUP_FIRE/FROST/LIGHTNING_SWORD`, 1110001/012/022):
„Yes, Fire Sword!“, „Haha! Frost Sword!“, „Ha ha! Lightning Sword!“

| Meč | Scarlet | Význam |
|---|---|---|
| ohnivý | Now we're cooking! | Teď to začne hořet! |
| ledový | Chill out, boys — frost blade! | Klid, hoši — ledová čepel! |
| bleskový | A storm in my hand. Lovely. | Bouře v ruce. Nádhera. |

## Radost a úspěch

Claw (`SOUND_CLAW_WOOHOO` 1021 „Whoa!“, `SOUND_CLAW_HAHA` 1110033 „Haha!“,
`SOUND_CLAW_YES_LONG/SHORT` 1110063/064 „Yes!“)

| Scarlet | Význam |
|---|---|
| Ha! Easy. | Ha! Hračka. |
| Oh, I'm good. | Jsem fakt dobrá. |
| Mine! | Moje! |
| Yes! | Ano! |

## Zranění

Claw (`SOUND_CLAW_TAKE_DAMAGE1–4`, 1110048–051): krátké zaúpění („Oh!“,
„Go!“)

| Scarlet | Význam |
|---|---|
| Ow! | Au! |
| Rude! | Neslušné! |
| Lucky shot! | Náhoda! |
| Hey! | Hej! |

## Odmítnutí

Claw (`SOUND_CLAW_NOT_THIS_CAT_JACK`, 1062): „Not this cat, Jack.“ V kódu
OpenClaw se zatím nepoužívá.

| Scarlet | Význam |
|---|---|
| Not this fox, pal. | Na tuhle lišku ne, kámo. |
| Nice try. Really. No. | Pěkný pokus. Fakt. Ne. |

## Nečinnost

Claw (`SOUND_CLAW_IDLE1–12`):

- 1054 „Don't waste my time!“
- 1055 „Mirror, mirror on the wall, who's the handsomest cat of all?“
- 1056 „Hello! I'm in the middle of an adventure here!“
- 1057 „I don't have all day.“
- 1058 „Excuse me, I have someplace to go.“
- 1110035 „Hello!“
- 1110037 „I'm not getting any younger!“
- 1110038 „At least bring me something back from the kitchen.“
- 1110043 „I'm growing impatient!“
- 1110045 „I'm waiting.“
- 1110056 „The gems won't find themselves!“
- 1110057 „The amulet awaits.“

| Scarlet | Význam |
|---|---|
| Mirror, mirror... never mind. I already know. | Zrcadlo, zrcadlo... to nic, já to vím. |
| Are we sightseeing or plundering? | Jsme na výletě, nebo na loupeži? |
| Tick-tock, Captain. | Tik-tak, kapitáne. |
| Treasure doesn't steal itself. | Poklad se sám neukradne. |
| If you're making tea, mine's with rum. | Jestli děláš čaj, můj s rumem. |
| I've had sword fights shorter than this pause. | Měla jsem kratší souboje než tahle pauza. |
| Hello? Still breathing over there? | Haló? Ještě tam dýcháš? |
| Wake me when the adventure starts. | Vzbuď mě, až začne dobrodružství. |
| That amulet won't wait for your nap. | Ten amulet na tvůj šlofík čekat nebude. |

## Jen pro co-op

Situace, které Claw nemá, protože vznikly až s druhým hráčem (viz
[COOP.md](COOP.md)).

| Situace | Scarlet | Význam |
|---|---|---|
| bublina, zůstala pozadu | Wait for me, you overgrown kitten! | Počkej na mě, ty přerostlý kotě! |
| bublina, zůstala pozadu | Fine, I'll float. Don't you dare laugh. | Dobře, poletím. Opovaž se smát. |
| bublina tlačítkem Back | Taxi! | Taxi! |
| oživení po smrti | Did you miss me? Of course you did. | Chyběla jsem ti? Jasně že jo. |
| prasknutí bubliny | And I'm back. Try to keep up. | A jsem zpátky. Zkus stačit. |
| Claw zemře | Captain! Get up, you're embarrassing us. | Kapitáne! Vstávej, děláš nám ostudu. |
| Claw sebere velký poklad | Half of that is mine, by the way. | Mimochodem, polovina je moje. |
| Claw sebere poklad před ní | Rude. I saw it first. | Neslušné. Viděla jsem ho první. |
| intro bosse | Big, ugly and slow. My favourite. | Velký, ošklivý a pomalý. Můj oblíbený typ. |
| checkpoint | Progress. How novel. | Pokrok. Jak nečekané. |
| začátek levelu | Let's go break something valuable. | Jdeme rozbít něco cenného. |
| konec levelu | Same time tomorrow, Captain? | Zítra ve stejnou dobu, kapitáne? |

## Soubory

Postup od nahrávky po hru:

1. MP3 (nebo WAV, OGG, FLAC) ulož do `assets-src/scarlet-voice/`.
2. Z kořene repozitáře spusť:

   ```
   uv run --with av --with numpy python tools/convert_scarlet_voice.py
   ```

3. Skript zapíše WAV do `Build_Release/scarlet-voice/` ve formátu
   Clawových hlášek z `CLAW.REZ`: 8 bit unsigned PCM, mono, 22 050 Hz.
   Cestou ořízne ticho na začátku a konci a srovná hlasitost (špička
   −1 dBFS).
4. Na neznámé názvy upozorní `?`.

Název souboru je `název.mp3` (jedna verze) nebo `název_01.mp3` až
`název_20.mp3` (více verzí, hra náhodně vybírá a neopakuje stejnou dvakrát
za sebou). Čísla odpovídají pořadí řádků v tabulkách výše.

| Název | Skupina |
|---|---|
| `kill_01` … `kill_07` | Zabití na blízko |
| `pistol_01` … `pistol_03` | Výstřel z pistole |
| `dynamite_01` … `dynamite_03` | Hod dynamitem |
| `magic_01`, `magic_02` | Magie |
| `sword_fire`, `sword_frost`, `sword_lightning` | Meče |
| `joy_01` … `joy_04` | Radost a úspěch |
| `hurt_01` … `hurt_04` | Zranění |
| `refuse_01`, `refuse_02` | Odmítnutí |
| `idle_01` … `idle_09` | Nečinnost |
| `coop_bubble_01`, `coop_bubble_02` | bublina, zůstala pozadu |
| `coop_taxi` | bublina tlačítkem Back |
| `coop_revive` | oživení po smrti |
| `coop_pop` | prasknutí bubliny |
| `coop_claw_down` | Claw zemře |
| `coop_treasure` | Claw sebere poklad |
| `coop_snatched` | Claw sebere poklad těsně u ní |
| `coop_boss` | intro bosse |
| `coop_checkpoint` | checkpoint |
| `coop_level_start` | začátek levelu |
| `coop_level_end` | konec levelu |

## Ve hře

Hlášky přehrává `ScarletVoice` (`Engine/GameApp/ScarletVoice.*`). Jak to
funguje:

- Soubory se hledají při první hlášce. Do logu se zapíše
  `[VOICE] Scarlet has N recorded lines`.
- Každá zahraná hláška se zapíše jako `[VOICE] Scarlet: <soubor>`.
- Dokud jedna hláška hraje, další se nespustí. Nepřekřikuje se.
- Odložit jde jen jednu hlášku najednou. Používá se, aby nemluvila přes
  Clawa.
- Hlasitost je 220. Claw má 200 až 260.
- Soubory se čtou z disku, ne z `CLAW.REZ`: `WavResourceLoader` bere
  cestu bez úvodního `/` jako soubor vedle hry.
- Le Rauxe v PvP aréně nemluví, hlášky má jen Scarlet.

| Hláška | Kdy | Šance | Zpoždění | Kde v kódu |
|---|---|---|---|---|
| kill | zabije nepřítele útokem na blízko | 36 % (jako Claw) | — | `EnemyAIComponent::VOnHealthBelowZero` |
| pistol | výstřel z pistole vestoje | 33 % (jako Claw) | — | `UpdateRanged` |
| magic | magický výstřel vestoje | 33 % | — | `UpdateRanged` |
| dynamite | hod dynamitem vestoje | 11 % (jako Claw) | — | `UpdateRanged` |
| refuse | střelba bez munice | 50 % | — | `UpdateRanged` |
| sword_* | Claw sebere meč | 100 % | 1,3 s, po Clawově hlášce | `ClawGameLogic` (zrcadlení power-upu) |
| joy | sama něco sebere, kromě zdraví | 25 % u pokladu, jinak 15 % | — | `PickupComponent::SayPickupLine` |
| hurt | zásah | 60 % | — | `VOnHealthChanged` |
| idle | gamepad připojený, 15 s bez vstupu, stojí | 100 % | — | `ReadInput` |
| coop_bubble | bublina, zůstala mimo obraz | 100 % | — | `StartBubble` |
| coop_taxi | bublina tlačítkem Back | 100 % | — | `StartBubble` |
| coop_revive | návrat po smrti | 100 % | — | `StartBubble` |
| coop_pop | prasknutí bubliny | 50 % | — | `EndBubble` |
| coop_claw_down | Claw zemře | 100 % | 0,9 s | `ClawDiedDelegate` |
| coop_treasure | Claw sebere poklad daleko od ní | 5 % | 0,4 s | `PickupComponent::SayPickupLine` |
| coop_snatched | Claw sebere poklad do 160 px od ní | 30 % | 0,4 s | `PickupComponent::SayPickupLine` |
| coop_boss | intro bosse | 100 % | 1,5 s | `BossStagerTriggerComponent` |
| coop_checkpoint | checkpoint | 50 % | 0,7 s | `ClawGameLogic` (uložení checkpointu) |
| coop_level_start | začátek levelu, Claw poprvé stojí | 100 % | 0,8 s | `UpdateCoop` |
| coop_level_end | konec levelu | 100 % | 0,5 s | `EndLevelPickupComponent` |

### Vykřičník a střídání

Když Scarlet mluví, svítí jí nad hlavou stejný vykřičník jako Clawovi
(`/GAME/IMAGES/EXCLAMATION`, `FollowableComponent` v
`CreatePlayerRauxActor`). Svítí po celou délku hlášky.

Claw a Scarlet se nepřekřikují. Hlídá to `ScarletVoice`:

- Každý zvuk projde přes `ScarletVoice::NoteSoundPlayed` (`HumanView`).
  Clawovy hlášky se poznají tak, že jsou to číslované soubory v
  `/CLAW/SOUNDS/`. Na dobu Clawovy hlášky Scarlet mlčí.
- Clawovy hlášky s náhodou (zabití, výstřel, dynamit, nečinnost) se před
  spuštěním ptají `ScarletVoice::IsSpeaking()`. Hláška z nečinnosti
  počká, až Scarlet domluví.
- Ostatní Clawovy hlášky, třeba při sebrání meče, se během Scarletiny
  hlášky nespustí. V logu je pak `Claw held back while Scarlet speaks`.
- Odložená hláška Scarlet čeká na ticho nejvýš 4 s, pak se zahodí. Chvíle,
  ke které patřila, už minula.
- Mezi koncem jedné hlášky a začátkem další je pauza 250 ms
  (`TURN_GAP_MS`), aby to znělo jako rozhovor, ne jako srážka.
- Výjimka: Clawovo zaúpění při zásahu (`SOUND_CLAW_TAKE_DAMAGE1–4`) zazní
  vždy, je to odezva na ránu. Na chvíli může překrýt Scarletinu hlášku.

V logu má každá hláška čas a délku, například
`[VOICE] 16091 ms Scarlet: scarlet-voice/idle_04.wav (2311 ms)`.

### Ověřeno

2026-12-19 se skutečnými nahrávkami:

- Převod všech 49 MP3 dal formát 8 bit, mono, 22 050 Hz.
- Zpětný přepis výsledných WAV Whisperem sedí na texty v tabulkách a
  odpovídá i pořadí čísel.
- Ve hře zazněla hláška na začátku levelu, hlášky z nečinnosti a hláška
  bubliny. Vykřičník nad Scarlet je vidět na snímku obrazovky.
- Střídání: oba nechaní 15 s v klidu. Scarlet řekla svou hlášku, Claw
  začal 254 ms po jejím konci. Podruhé stejně (253 ms).
- Smoke test prošel všemi 11 levely.

Neověřeno poslechem: jak hlášky znějí a jestli sedí hlasitost (220).
Neověřené jsou i situace, které chtějí gamepad nebo souboj: zabití,
střelba, meče, zranění, Back.

## Single Player

Při výběru Scarlet ji `ClawControllableComponent` zaregistruje jako mluvčí
a aktualizuje přehrávání i bez druhého hráče. `ScarletVoice::NoteSoundPlayed`
zachytí číslované hlasové repliky Clawa a podle události vybere existující
nahrávku Scarlet pro zásah, zbraň, meč, zabití, radost, odmítnutí či čekání.
Chybějící nahrávka zůstane tichá. Zvuky prostředí a zbraní se přehrávají
jako v původní kampani.

## Historie změn

- **2026-12-19:** Volba Scarlet v Single Player používá její existující
  hlasové nahrávky místo číslovaných hlášek Clawa.

- **2026-12-19:** Nahrávky všech 49 hlášek (ElevenLabs) převedené do hry. Scarlet má
  nad hlavou vykřičník, když mluví. Claw a Scarlet se střídají a
  nepřekřikují se.

- **2026-12-19:** Hra umí hlášky Scarlet přehrávat (`ScarletVoice`,
  načítání WAV z disku). Přibyl převodní skript
  `tools/convert_scarlet_voice.py` a pravidla pojmenování souborů.

- **2026-12-19:** První návrh hlášek. Clawovy repliky jsou přepsané
  Whisperem z `CLAW/SOUNDS`.
