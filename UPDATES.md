# Windows playtest updates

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

- **2026-12-20** — Added an explicit updater for Windows GitHub Releases.
  The live public endpoint returned no releases. The complete download and
  replacement flow was tested against local release metadata and fixtures.

- **2026-12-20** — Added a repeatable Windows ZIP builder with a disposable installation test.
