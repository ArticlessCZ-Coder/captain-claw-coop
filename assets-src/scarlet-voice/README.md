# Zdrojové nahrávky hlášek Scarlet

Sem patří MP3 (nebo WAV, OGG, FLAC) s hláškami Scarlet. Hra je nečte
přímo. Převede je skript:

```
uv run --with av --with numpy python tools/convert_scarlet_voice.py
```

Výsledek jde do `Build_Release/scarlet-voice/` jako WAV 8 bit, mono,
22 050 Hz, stejně jako Clawovy hlášky.

Názvy souborů jsou v [SCARLET_HLASKY.md](../../SCARLET_HLASKY.md), oddíl
„Soubory“. Na velikosti písmen nezáleží. Podsložky jsou povolené.

Původ: hlas vytvořený v ElevenLabs na tarifu Creator (2026-12-19),
komerční licence. Viz SCARLET_HLASKY.md.
