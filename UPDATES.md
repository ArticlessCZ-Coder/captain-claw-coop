# Windows playtest updates

## Published v2026.12.20.008

[GitHub prerelease](https://github.com/ArticlessCZ-Coder/captain-claw-coop/releases/tag/v2026.12.20.008)
from 81a8707, approved by the owner. Both assets matched their local digests.
Windows ZIP SHA-256 `89bba68306a149995e22d449e63dcc2563346f0de5dead700bff7833e1590a25`.

For an older standalone install, close the game and replace the old
[Update.exe](https://github.com/ArticlessCZ-Coder/captain-claw-coop/releases/download/v2026.12.20.008/Update.exe)
once, then run it. The game update itself preserves Update.exe. Use the
full ZIP in a separate folder if running from a development checkout.
Check both online menus show the release number and create a fresh code.


## Claude handover for v2026.12.20.006

Codex, 2026-12-20. **Published** by Claude on 2026-12-20 with the owner's
approval as
[v2026.12.20.006](https://github.com/ArticlessCZ-Coder/captain-claw-coop/releases/tag/v2026.12.20.006).
The asset digest matches the SHA-256 below. Update.exe from .004 was later verified with .008. The intermediate .005 build was never published.

- Target commit `418f8c6e86f74a231a7acb500c8f3c4ecf97ca65` on main.
  This handover follows the build in a documentation-only commit.
- Asset `Build_Release/Release/v2026.12.20.006/Captain-Claw-Coop-Windows.zip`
- SHA-256 `e4e0a7397a4fd8b714f2850707dea60c2f87c24662758f71cf01937ce1d5a4ed`
- Verified version.txt matches the tag. No REZ or save XML in the ZIP.

### Release notes since .004

- Scarlet runs and jumps 15% further with 75 maximum HP in co-op and
  PvP (`4a31e5a`). Solo retains Claw's movement and health.
- `75c0bc4` and `418f8c6` supersede the knife hold in `fd67f00`.
  Dodge and parry remain on hold. Scarlet replaces the pistol with three
  knives in solo, local and online co-op. Y or Left Alt throws one.
  Recover one every four seconds during play, even with another weapon
  selected. Magic and dynamite remain available. Claw keeps his bullets.
- Restored the gold background under the knife and count on both HUDs.
  See [Scarlet mechanics](SCARLET_MECHANICS.md) for implementation details.

### Verification and publishing

Windows build, solo Scarlet menu and keyboard throws (3 to 0 to 3),
Claw selection, visual checks of both HUDs, all 11 co-op map smoke tests,
test-online.ps1, test-viewer.ps1 and TestRealPackage passed on .006.
Physical controllers and two PCs on different networks remain unverified.

Before publishing, check live tags and releases for collisions. Push the
reviewed commits and publish the exact ZIP above as a GitHub prerelease
targeting the build commit. Keep the asset name unchanged for Update.exe.
Leave the owner's modified Build_Release/SAVES.XML untouched. If game
code changes or the tag is taken, build a fresh tag with the script below.
After publication, verify the release asset digest and test Update.exe
from .004. Record the result here and in ONLINE.md.


## When Windows locks a game file

Older Update.exe versions check all three executables before contacting
GitHub. If they report a generic permissions error, close the game and
the link helper. Restart Windows if the MIDI process remains. Replace
Update.exe once with the fixed standalone updater. Updates preserve the
running updater itself. The fix checks the installed version first and
skips byte-identical MIDI and DLL files. For changed files the error
identifies the path Windows blocked. Keep saves and CLAW.REZ in place.

## For players

Extract the full Windows ZIP to a writable folder once. Add your own
`CLAW.REZ`. Close the game and double-click **Update.exe** whenever a new
test build is announced. Press Enter to dismiss the result. Both players
should use the same version, shown in `version.txt`. No Git or GitHub account
is needed. The game never checks for updates by itself.

The updater checks the 30 most recent public [GitHub releases](https://github.com/ArticlessCZ-Coder/captain-claw-coop/releases)
including **prereleases**. Commits and source snapshots are not updates.
Until a compatible ZIP is published it reports that no release exists.
It downloads the entire ZIP only for a newer version and does not launch
the game. Keep Update.exe if you are upgrading an older standalone install.
It does not replace itself, so a future updater change may need a new copy.

## What stays on disk

- The updater leaves `CLAW.REZ`, `SAVES.XML`, `COOP-SAVES.XML`, `config.xml`,
  startup commands and unrelated files alone. Custom edits to managed game
  files (including matching voice takes and sprites) may be replaced.
  Files retired by a new release remain on disk.
- Because `config.xml` is kept, a new setting can never rely on it. The game
  enforces minimums itself instead: it always mixes at least 64 sound
  channels (`Audio.cpp`), since 16 are reserved for ambient loops and a low
  `MixingChannels` left too few for effects and voices. log.txt shows
  `[AUDIO] Mixing channels N (config M)`.
- `updater/update.go` accepts only known filenames, numbered frames and
  voice paths in the two game folders. It checks GitHub's SHA-256 digest,
  file sizes, tag and required contents before replacing anything.
  This relies on the repository and GitHub release metadata being trusted.
- New files are staged on the same volume. A failed rename triggers
  rollback. If the process is interrupted, rerun Update.exe before playing
  so it can recover the pending transaction. Keep `.claw-pending` intact.
  The previous managed files are in `.claw-backup/old` until the next install.
  These directories are reserved for the updater. Do not store saves there.
- The package limit is 192 MiB compressed, 512 MiB extracted for managed
  files, 4096 entries. A lock prevents simultaneous installations. Use a
  separate extracted folder for playtesting, outside the development checkout.

## For the maintainer

The fixed asset name is `Captain-Claw-Coop-Windows.zip` and the GitHub tag
must match `version.txt` exactly, in the form `vYYYY.MM.DD.NNN`. Increase the
three-digit serial for each build that day. Never replace a ZIP under an old
tag. Publish the ZIP as a release asset after local testing and approval.
The code does not upload, push, tag or create releases.

Build the Windows x64 updater with Go 1.27.5 in the updater directory:

```powershell
go vet ./...
go test -count=1 -v .
go build -trimpath -ldflags '-s -w' -o ..\Build_Release\Update.exe .
```

The test suite uses disposable fixtures for install, repeated check, digest
mismatch, file preservation, simulated interruption and rollback. To test a
real ZIP set CLAW_PACKAGE to its absolute path and CLAW_TAG to the release tag.

## Prepare a playtest with one command

Use Windows x64, Visual Studio 2026 Build Tools, Git for Windows, Python 3,
Node.js and Go 1.27.5 on PATH. Run `npm ci` once from online/ and put
your own CLAW.REZ in Build_Release/. Commit the sources and playable media.
From the root in PowerShell run:

```powershell
& .\tools\build_playtest.ps1 -Tag v2026.12.20.002
```

Omit -Tag for the first unused serial for today's date among local tags and
output directories. Check against published releases before distributing.
This command builds the game, bridge and updater. It runs all 11 maps, the
input and dropout tests, local Worker, bridge and window tests, then packages
and tests installation. It never deploys the Worker or creates a GitHub release.
Game settings come from the committed config.xml. Only tracked game media
is included. The SDL2_gfx source is cached after its first download.

Do not redirect the script's output with `*>` in Windows PowerShell 5.1:
the redirection turns CMake warnings on stderr into terminating errors. To
keep a log, start it from Git Bash instead:
`powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/build_playtest.ps1 > playtest.log 2>&1`.

## Package a Windows build

From a clean source revision run `sh build_win.sh` in Git Bash, then
`& .\online\build.ps1` in PowerShell, and build the updater as above.
Run `python tools/package_windows.py v2026.12.20.001` from the repository root
with a new tag. This uses the same Visual Studio 2026 tools as the game.
The packager downloads the pinned SDL2_gfx 1.0.4 source on first use,
verifies its checksum, and builds the release graphics DLL without a debug
runtime. It includes the source revision, voice packs, companion and updater.
The package test installs the ZIP into a disposable older game directory
and checks preservation before moving it to Build_Release/Release/TAG/.
It never uploads anything. Keep the release ZIP name unchanged.

## Changelog

- **2026-12-20** Published .008. Original .004 and .007 updaters both
  installed it from GitHub and preserved both test saves. The replacement
  updater installed .008 with MidiProc.exe locked. The original error
  did not identify which file was locked on the reporting PC.

- **2026-12-20** Reproduced the .007 generic error with a simulated MIDI
  file lock. The fixed updater checked .007 and downloaded and installed
  the verified live ZIP under that same lock using a .006 marker.

- **2026-12-20** A playtester heard no voices or effects: log.txt filled with "No free channels available" from level start. With MixingChannels 16 the same build reproduced it; the game now mixes at least 64 channels whatever config.xml says (verified: 0 errors with config 16, test-coop.ps1 levels 1–11, test-online.ps1). The tester's actual config value is unknown.

- **2026-12-20** Claude built and published v2026.12.20.007 (online connection diagnostics) with build_playtest.ps1; every test passed and the release digest matches `d2019bb746cd140cce8860d0336ebfe91231ecc3b9f77c0654efe3f3f9d23f2b`.

- **2026-12-20** Claude published v2026.12.20.006 from Codex's verified ZIP; the digest matches.

- **2026-12-20** Codex verified the .006 package and recorded the release handover for Claude.

- **2026-12-20** — Claude ran tools/build_playtest.ps1 for
  v2026.12.20.003. The build, all 11 maps, online, dropout, Worker, bridge
  and window tests passed. Packaging called `build.cmd` by bare name, which
  cmd.exe does not find when `NoDefaultCurrentDirectoryInExePath` is set;
  it now uses the full path. The rerun package passed TestRealPackage.
  The ZIP is local only, not published.

- **2026-12-20** — Added tools/build_playtest.ps1 for the complete local release process.

- **2026-12-20** — Added an explicit updater for Windows GitHub Releases.
  The live public endpoint returned no releases. The complete download and
  replacement flow was tested against local release metadata and fixtures.

- **2026-12-20** — Added a repeatable Windows ZIP builder with a disposable installation test.
