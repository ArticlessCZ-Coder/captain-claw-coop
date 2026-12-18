#!/bin/sh
# Build the 32-bit Windows version with Visual Studio Build Tools and put the
# exe next to the DLLs and game data in Build_Release/.
# Run from Git Bash. CLAW.REZ must be copied into Build_Release/ by hand once.
set -e
cd "$(dirname "$0")"

CMAKE="/c/Program Files (x86)/Microsoft Visual Studio/18/BuildTools/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe"
CONFIG="${1:-Release}"

"$CMAKE" -S . -B build-win -A Win32 "-DCMAKE_POLICY_VERSION_MINIMUM=3.5" > /dev/null
"$CMAKE" --build build-win --config "$CONFIG" -- -m -v:m

# Build_Release/OpenClaw.exe is the old upstream binary kept in git; the
# filesystem is case-insensitive, so ours gets its own name.
cp "Build_Release/$CONFIG/openclaw.exe" Build_Release/openclaw-coop.exe
# MidiProc.exe only changes when MidiProc/ does; a running copy (it outlives
# a killed game) would otherwise fail the whole script.
cmp -s "Build_Release/$CONFIG/MidiProc.exe" Build_Release/MidiProc.exe || cp "Build_Release/$CONFIG/MidiProc.exe" Build_Release/MidiProc.exe
# The crash handler looks for the PDB under the exe's own name.
[ -f "Build_Release/$CONFIG/openclaw.pdb" ] && cp "Build_Release/$CONFIG/openclaw.pdb" Build_Release/openclaw-coop.pdb
echo "Built Build_Release/openclaw-coop.exe"
