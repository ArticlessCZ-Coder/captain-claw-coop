"""Convert Scarlet's recorded voice lines for the game.

Reads MP3 (or WAV, OGG, FLAC...) files from assets-src/scarlet-voice/ and
writes WAV files to Build_Release/scarlet-voice/ in the format of Claw's own
lines in CLAW.REZ: 8-bit unsigned PCM, mono, 22 050 Hz.

Along the way it:
  * trims the silence a recording tool leaves at the start and end,
  * normalises the loudest peak to -1 dBFS, so all lines sit at one level,
  * warns about file names the game does not know (see SCARLET_HLASKY.md).

Run from the repository root (uv fetches the two libraries it needs):

    uv run --with av --with numpy python tools/convert_scarlet_voice.py

Options: --keep-silence, --no-normalize, --src DIR, --dst DIR.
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
    ap.add_argument("--src", default=str(root / "assets-src" / "scarlet-voice"))
    ap.add_argument("--dst", default=str(root / "Build_Release" / "scarlet-voice"))
    ap.add_argument("--keep-silence", action="store_true")
    ap.add_argument("--no-normalize", action="store_true")
    args = ap.parse_args()

    src, dst = pathlib.Path(args.src), pathlib.Path(args.dst)
    dst.mkdir(parents=True, exist_ok=True)
    files = sorted(p for p in src.rglob("*") if p.suffix.lower() in AUDIO)
    if not files:
        print(f"No audio files in {src}")
        return 1

    unknown = 0
    for path in files:
        stem = path.stem.lower()
        if not check_name(stem):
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
    return 0


if __name__ == "__main__":
    sys.exit(main())
