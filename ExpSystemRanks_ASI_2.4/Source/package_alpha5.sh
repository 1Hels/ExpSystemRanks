#!/bin/bash
set -euo pipefail
: "${RUNNER_TEMP:?RUNNER_TEMP must be set}"
cd "$(dirname "$0")/.."
for edition in asi ue4ss; do
 stage="$RUNNER_TEMP/esr-$edition"
 rm -rf "$stage"
 mkdir -p "$stage"
 cp -a Stalker2 "$stage/"
 cp OOZ_COPYING.txt THIRD_PARTY_NOTICES.md "$stage/"
 win="$stage/Stalker2/Binaries/Win64"
 rm -f "$win/dsound.dll"
 if [[ "$edition" == asi ]]; then
   rm -rf "$win/ue4ss"
   test -s "$win/ExpSystemRanksASI.asi"
 else
   rm "$win/ExpSystemRanksASI.asi"
   test -s "$win/ue4ss/Mods/ExpSystemRanks/Scripts/ESRBootstrap.dll"
   test -s "$win/ue4ss/Mods/ExpSystemRanks/Scripts/main.lua"
   test -f "$win/ue4ss/Mods/ExpSystemRanks/enabled.txt"
 fi
 for f in "$win/ESRNativeCore.dll" "$win/DCRNativeMultiASI.dll"; do test -s "$f"; done
 while IFS= read -r -d '' f; do file "$f" | grep -E 'PE32\+.*x86-64'; done < <(find "$win" -type f \( -iname '*.dll' -o -iname '*.asi' \) -print0)
 test -z "$(find "$stage" -type f \( -iname '*.zip' -o -iname '*.log' -o -iname '*.obj' \) -print)"
 (cd "$stage"; find Stalker2 -type f -print0 | sort -z | xargs -0 sha256sum > SHA256SUMS_RUNTIME.txt; sha256sum -c SHA256SUMS_RUNTIME.txt)
 (cd "$stage"; zip -q -r "$RUNNER_TEMP/esr-$edition-check.zip" .)
 unzip -t "$RUNNER_TEMP/esr-$edition-check.zip"
done
for f in ESRNativeCore.dll DCRNativeMultiASI.dll; do
 cmp "$RUNNER_TEMP/esr-asi/Stalker2/Binaries/Win64/$f" "$RUNNER_TEMP/esr-ue4ss/Stalker2/Binaries/Win64/$f"
done
llvm-readobj --coff-exports "$RUNNER_TEMP/esr-asi/Stalker2/Binaries/Win64/ESRNativeCore.dll" | grep ESR_Start
llvm-readobj --coff-imports "$RUNNER_TEMP/esr-asi/Stalker2/Binaries/Win64/ExpSystemRanksASI.asi" | grep ESRNativeCore.dll
llvm-readobj --coff-exports "$RUNNER_TEMP/esr-ue4ss/Stalker2/Binaries/Win64/ue4ss/Mods/ExpSystemRanks/Scripts/ESRBootstrap.dll" | grep luaopen_ESRBootstrap
