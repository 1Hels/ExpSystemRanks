#!/bin/bash
set -euo pipefail
: "${RUNNER_TEMP:?RUNNER_TEMP must be set}"
repo_root="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$repo_root"
stage="$RUNNER_TEMP/esr-source"
rm -rf "$stage"
mkdir -p "$stage"
cp -a ExpSystemRanks_ASI_2.4/Source ExpSystemRanks_ASI_2.4/OOZ_COPYING.txt ExpSystemRanks_ASI_2.4/THIRD_PARTY_NOTICES.md ExpSystemRanks_ASI_2.4/README_RELEASE.txt "$stage/"
cp -a RELEASE-2.5.md CHANGELOG-2.5.md RELEASE-2.6.md CHANGELOG-2.6.md RELEASE-2.6.1.md CHANGELOG-2.6.1.md RELEASE-2.6.2.md CHANGELOG-2.6.2.md AGENTS.md "$stage/"
mkdir -p "$stage/Stalker2/Binaries/Win64" "$stage/Stalker2/Content"
cp -a ExpSystemRanks_ASI_2.4/Stalker2/Binaries/Win64/ESRIcons ExpSystemRanks_ASI_2.4/Stalker2/Binaries/Win64/DCR_platform.txt "$stage/Stalker2/Binaries/Win64/"
cp -a ExpSystemRanks_ASI_2.4/Stalker2/Content/Paks "$stage/Stalker2/Content/"
test -z "$(find "$stage" -type f \( -iname '*.dll' -o -iname '*.asi' -o -iname '*.obj' -o -iname '*.log' \) -print)"
