# Scarlet's voice lines: source recordings

MP3 (or WAV, OGG, FLAC) recordings of Scarlet's voice lines. The game does
not read them directly. The converter does:

```
uv run --with av --with numpy python tools/convert_scarlet_voice.py
```

It writes 8-bit mono 22,050 Hz WAV files, the format of Claw's own lines, to
`Build_Release/scarlet-voice/`. The same run converts the conversations in
`assets-src/duo-voice/` to `Build_Release/duo-voice/`.

File names are listed in [SCARLET_HLASKY.md](../../SCARLET_HLASKY.md),
section "Soubory" (Czech). Case does not matter, subfolders are allowed.

Origin: voice generated with ElevenLabs on the Creator plan by the project
owner (2026-12-19), which includes a commercial licence.
