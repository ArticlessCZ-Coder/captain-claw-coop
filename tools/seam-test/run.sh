#!/bin/sh
# Builds and runs the seam test with the project's own Box2D sources.
# Git Bash on Windows with Visual Studio 2026 Build Tools, like build_win.sh.
# Exit code 0 = PASS. Output goes to build-win/seam-test/.
set -e
cd "$(dirname "$0")/../.."
OUT=build-win/seam-test
mkdir -p "$OUT"
VCVARS="C:\\Program Files (x86)\\Microsoft Visual Studio\\18\\BuildTools\\VC\\Auxiliary\\Build\\vcvars32.bat"
SOURCES=$(find Box2D/Box2D -name '*.cpp' | sed 's|/|\\|g' | tr '\n' ' ')
# Full path for the .cmd: cmd.exe skips the current folder when
# NoDefaultCurrentDirectoryInExePath is set.
cat > "$OUT/build.cmd" <<EOF
@echo off
call "$VCVARS" >nul || exit /b 1
cl /nologo /O2 /EHsc /MT /w /IBox2D tools\\seam-test\\seam_test.cpp $SOURCES /Fo$(echo "$OUT" | sed 's|/|\\|g')\\ /Fe$(echo "$OUT" | sed 's|/|\\|g')\\seam_test.exe >$(echo "$OUT" | sed 's|/|\\|g')\\build.log || exit /b 1
EOF
cmd.exe //d //c "$(cygpath -w "$PWD/$OUT/build.cmd")" || { cat "$OUT/build.log"; exit 1; }
"$OUT/seam_test.exe"
