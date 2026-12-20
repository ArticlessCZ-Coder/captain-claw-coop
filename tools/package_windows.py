"""Build a Windows beta ZIP from the checked-out project. Never publish or copy game saves."""
import argparse
import hashlib
import io
import os
from pathlib import Path
import re
import subprocess
import tarfile
import tempfile
import urllib.request
import zipfile

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "Build_Release"
GFX = ROOT / "build-win" / "online-release"
GFX_SHA = "63e0e01addedc9df2f85b93a248f06e8a04affa014a835c2ea34bfe34e576262"
GFX_FILES = ("SDL2_gfxPrimitives.c", "SDL2_rotozoom.c", "SDL2_gfxPrimitives.h",
             "SDL2_gfxPrimitives_font.h", "SDL2_rotozoom.h")
ASSET = "Captain-Claw-Coop-Windows.zip"


def run(*args, cwd=ROOT):
    subprocess.run(args, cwd=cwd, check=True)


def build_gfx(tools):
    """Use a release CRT for the five graphics imports. Keep the legacy DLL untouched."""
    GFX.mkdir(parents=True, exist_ok=True)
    package = GFX / "gfx104.tgz"
    if not package.exists():
        url = "https://www.ferzkopp.net/Software/SDL2_gfx/SDL2_gfx-1.0.4.tar.gz"
        with urllib.request.urlopen(url, timeout=60) as response:
            data = response.read()
        if hashlib.sha256(data).hexdigest() != GFX_SHA:
            raise ValueError("Unexpected SDL2_gfx source")
        package.write_bytes(data)
    if hashlib.sha256(package.read_bytes()).hexdigest() != GFX_SHA:
        raise ValueError("Check the cached SDL2_gfx source")
    with tarfile.open(package) as source:
        for name in GFX_FILES:
            data = source.extractfile("SDL2_gfx-1.0.4/" + name).read()
            if name == "SDL2_gfxPrimitives.c":
                data = data.replace(b"/* Windows targets do not have lrint, so provide a local inline version */\r\n#if defined(_MSC_VER)",
                                    b"#if 0 /* Local change: use modern MSVC lrint. */")
            (GFX / name).write_bytes(data)
    vcvars = tools / "VC/Auxiliary/Build/vcvars32.bat"
    # The script uses fixed arguments and relative paths from build-win/online-release.
    (GFX / "build.cmd").write_text(
        '@echo off\ncall "' + str(vcvars) + '" || exit /b 1\n'
        r'cl /nologo /LD /O2 /MT /DDLL_EXPORT /I..\..\ThirdParty\SDL2 SDL2_gfxPrimitives.c SDL2_rotozoom.c ..\..\ThirdParty\SDL2\lib\x86\SDL2.lib /link /OUT:SDL2_gfx.dll' + '\n')
    # Full path: cmd.exe skips the current folder when NoDefaultCurrentDirectoryInExePath is set.
    run("cmd.exe", "/d", "/c", str(GFX / "build.cmd"), cwd=GFX)


def package(tag):
    tools = Path(os.environ["ProgramFiles(x86)"]) / "Microsoft Visual Studio/18/BuildTools"
    build_gfx(tools)
    crt = sorted((tools / "VC/Redist/MSVC").glob("*/x86/Microsoft.VC*.CRT"))[-1]
    src = subprocess.check_output([
        "git", "archive", "--format=zip", "HEAD", "OpenClaw", "Box2D", "ThirdParty",
        "libwap", "MidiProc", "CMakeLists.txt", "build_win.sh", "online", "updater",
        "Build_Release/online-service.txt", "LICENSE.txt", "README.md", "ONLINE.md",
        "COOP.md", "test-viewer.ps1", "test-online.ps1", "test-coop.ps1",
        ":(exclude)Box2D/Win32/**", ":(exclude)*.tlog", ":(exclude)*.log", ":(exclude)*.user"
    ], cwd=ROOT)
    # Include the exact packaging recipe and instructions used for this ZIP.
    source = io.BytesIO(src)
    with zipfile.ZipFile(source, "a", zipfile.ZIP_DEFLATED) as files:
        files.write(ROOT / "tools/package_windows.py", "tools/package_windows.py")
        files.write(ROOT / "UPDATES.md", "UPDATES.md")
        files.write(ROOT / "tools/build_playtest.ps1", "tools/build_playtest.ps1")
    src = source.getvalue()
    output = OUT / "Release" / tag / ASSET
    output.parent.mkdir(exist_ok=True, parents=True)
    if output.exists():
        raise FileExistsError("Use a fresh tag for every published build: " + tag)
    with tempfile.TemporaryDirectory(dir=output.parent) as tmp:
        archive = Path(tmp) / ASSET
        with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as z:
            files = ("ASSETS.ZIP clacon.ttf console02.tga config.xml MENU.xml MidiProc.exe "
                     "SDL2.dll SDL2_image.dll SDL2_mixer.dll SDL2_ttf.dll libfreetype-6.dll "
                     "libpng16-16.dll libwap.dll zlib1.dll openclaw-coop.exe claw-link.exe "
                     "claw-link-notices.txt online-service.txt Update.exe")
            for name in files.split():
                if name == "config.xml":
                    # Ship clean defaults even if a playtest changed local options.
                    z.writestr(name, subprocess.check_output(
                        ["git", "show", "HEAD:Build_Release/config.xml"], cwd=ROOT))
                else:
                    z.write(OUT / name, name)
            for name in ("msvcp140.dll", "vcruntime140.dll"):
                z.write(crt / name, name)
            z.write(GFX / "SDL2_gfx.dll", "SDL2_gfx.dll")
            # Exclude untracked media, including personal experiments.
            media = subprocess.check_output([
                "git", "ls-files", "-z", "Build_Release/scarlet-frames/*.png",
                "Build_Release/duo-voice/*.wav", "Build_Release/scarlet-voice/*.wav"
            ], cwd=ROOT).decode().split(chr(0))
            for path in filter(None, media):
                z.write(ROOT / path, (ROOT / path).relative_to(OUT))
            for name in ("LICENSE.txt", "ONLINE.md", "COOP.md", "UPDATES.md"):
                z.write(ROOT / name, name)
            z.writestr("Source/source.zip", src)
            for name in GFX_FILES:
                z.write(GFX / name, "Source/gfx/" + name)
            z.writestr("version.txt", tag + "\n")
            z.writestr("START-HERE.txt", f"""Captain Claw Co-op | Windows x64 | {tag}
Extract the ZIP to a new folder. Add your own CLAW.REZ beside openclaw-coop.exe.
Run openclaw-coop.exe. Choose Multiplayer > Online Coop.
Host Game: A or Enter copies the code. Share it privately within three minutes.
Join Game: paste with Ctrl+V and press Enter. The host chooses the level.
Direct connections only. See ONLINE.md for limitations.
F3 or right stick click shows your role, build and round-trip time.
Close the game and run Update.exe for newer test versions. See UPDATES.md.
Source/source.zip includes the build scripts. SDL2_gfx 1.0.4 by Andreas Schiffler
has the old lrint fallback disabled for modern MSVC. See Source/gfx/.
""")
        for path in (archive, io.BytesIO(src)):
            with zipfile.ZipFile(path) as check:
                if check.testzip() or any(n.lower().endswith((".rez", "saves.xml", ".pdb", ".log")) for n in check.namelist()):
                    raise ValueError("Archive failed integrity or privacy checks")
        env = dict(os.environ, CLAW_PACKAGE=str(archive), CLAW_TAG=tag)
        subprocess.run(["go", "test", "-count=1", "-run", "TestRealPackage", "-v", "."],
                       check=True, cwd=ROOT / "updater", env=env)
        archive.rename(output)
    print(output, hashlib.sha256(output.read_bytes()).hexdigest())


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("tag")
    args = parser.parse_args()
    if not re.fullmatch(r"v[0-9]{4}\.[0-9]{2}\.[0-9]{2}\.[0-9]{3}", args.tag):
        parser.error("Use a date and serial such as v2026.12.20.001")
    package(args.tag)
