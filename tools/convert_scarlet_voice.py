"""Convert Scarlet's voice lines and the Claw/Scarlet conversations for the game.

Reads MP3 (or WAV, OGG, FLAC...) files from assets-src/scarlet-voice/ and
assets-src/duo-voice/ and writes WAV files to the folders of the same name in
Build_Release/, in the format of Claw's own lines in CLAW.REZ: 8-bit unsigned
PCM, mono, 22 050 Hz. A source folder that does not exist yet is skipped.

Along the way it:
  * trims the silence a recording tool leaves at the start and end,
  * normalises the loudest peak to -1 dBFS, so all lines sit at one level,
  * warns about file names the game does not know (SCARLET_VOICE.md for
    scarlet-voice, DIALOGUES.md for duo-voice).

Run from the repository root (uv fetches the two libraries it needs):

    uv run --with av --with numpy python tools/convert_scarlet_voice.py

Options: --keep-silence, --no-normalize, --src DIR --dst DIR (one folder
only; the names are then checked against both lists).
"""
import argparse
import pathlib
import re
import sys
import wave

import av
import numpy as np

RATE = 22050

# Line names the game looks for (ScarletVoice.cpp, LINE_NAMES). A file is
# <name>.mp3 or <name>_NN.mp3 with NN from 01 to 20.
LINES = [
    "kill", "pistol", "dynamite", "magic",
    "sword_fire", "sword_frost", "sword_lightning",
    "joy", "hurt", "refuse", "idle",
    "coop_bubble", "coop_taxi", "coop_revive", "coop_pop", "coop_claw_down",
    "coop_treasure", "coop_snatched", "coop_boss", "coop_checkpoint",
    "coop_level_start", "coop_level_end",
]
NAME = re.compile(r"^(?P<line>[a-z_]+?)(?:_(?P<take>\d\d))?$")

# Conversation scenarios (ScarletVoice.cpp, DUO_NAMES). A file is
# <scenario>_<NN>_<claw|scarlet>.mp3; which NN exist is listed in DIALOGUES.md.
DUOS = [
    "idle_reply", "idle_banter", "level_start", "level_end", "claw_fell",
    "boss_down", "saved", "kill_steal", "combo", "partner_low", "personal_space",
]
DUO_NAME = re.compile(r"^(?P<duo>[a-z_]+)_(?P<nn>\d\d)_(?P<who>claw|scarlet)$")
AUDIO = {".mp3", ".wav", ".ogg", ".flac", ".m4a", ".opus"}

# Quieter than this (share of full scale) counts as silence when trimming.
SILENCE = 0.02
# Kept before and after the voice once trimmed, so no word is clipped.
PAD_S = 0.03


def decode(path):
    """Whole file as mono float samples in -1..1 at RATE."""
    resampler = av.AudioResampler(format="flt", layout="mono", rate=RATE)
    chunks = []
    with av.open(str(path)) as container:
        for frame in container.decode(audio=0):
            for out in resampler.resample(frame):
                chunks.append(out.to_ndarray().reshape(-1))
        for out in resampler.resample(None):
            chunks.append(out.to_ndarray().reshape(-1))
    return np.concatenate(chunks) if chunks else np.zeros(0, dtype=np.float32)


def trim(samples):
    loud = np.nonzero(np.abs(samples) > SILENCE)[0]
    if loud.size == 0:
        return samples
    pad = int(PAD_S * RATE)
    return samples[max(0, loud[0] - pad):min(samples.size, loud[-1] + pad + 1)]


def check_duo_name(stem):
    m = DUO_NAME.match(stem)
    return bool(m) and m.group("duo") in DUOS


def check_name(stem):
    m = NAME.match(stem)
    if not m:
        return False
    line, take = m.group("line"), m.group("take")
    if line not in LINES:
        return False
    return take is None or 1 <= int(take) <= 20


def main():
    root = pathlib.Path(__file__).resolve().parent.parent
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--src")
    ap.add_argument("--dst")
    ap.add_argument("--keep-silence", action="store_true")
    ap.add_argument("--no-normalize", action="store_true")
    args = ap.parse_args()

    if args.src or args.dst:
        if not (args.src and args.dst):
            ap.error("--src and --dst go together")
        jobs = [(pathlib.Path(args.src), pathlib.Path(args.dst),
                 lambda stem: check_name(stem) or check_duo_name(stem))]
    else:
        jobs = [(root / "assets-src" / folder, root / "Build_Release" / folder, check)
                for folder, check in (("scarlet-voice", check_name), ("duo-voice", check_duo_name))]

    total = 0
    for src, dst, known in jobs:
        if not src.is_dir():
            print(f"Skipping {src}: no such folder")
            continue
        total += convert_folder(src, dst, known, args)
    if total == 0:
        print("No audio files found")
        return 1
    return 0


def convert_folder(src, dst, known, args):
    """Converts every audio file in src to dst; returns how many."""
    files = sorted(p for p in src.rglob("*") if p.suffix.lower() in AUDIO)
    if not files:
        print(f"No audio files in {src}")
        return 0
    dst.mkdir(parents=True, exist_ok=True)

    unknown = 0
    for path in files:
        stem = path.stem.lower()
        if not known(stem):
            print(f"  ? {path.name}: the game does not know this name, converted anyway")
            unknown += 1
        samples = decode(path)
        if not args.keep_silence:
            samples = trim(samples)
        peak = float(np.max(np.abs(samples))) if samples.size else 0.0
        if not args.no_normalize and peak > 0:
            samples = samples * (10 ** (-1 / 20) / peak)
        pcm = np.clip(np.round(samples * 127 + 128), 0, 255).astype(np.uint8)

        out = dst / (stem + ".wav")
        with wave.open(str(out), "wb") as w:
            w.setnchannels(1)
            w.setsampwidth(1)
            w.setframerate(RATE)
            w.writeframes(pcm.tobytes())
        print(f"  {path.name} -> {out.name} ({pcm.size / RATE:.2f} s)")

    print(f"{len(files)} files converted to {dst}" + (f", {unknown} with unknown names" if unknown else ""))
    return len(files)


if __name__ == "__main__":
    sys.exit(main())
