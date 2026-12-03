# ExpSystemRanks 2.2 — GitHub release bundle

Two mutually exclusive editions, packaged from the user-approved release archives. No gameplay code, binaries, assets, or original release documentation was modified. The public ASI release is 2.2; its internal diagnostic/build version is 2.2.1 (ExpSystemRanksASI_221.log). This replaces the original monolithic ASI 2.2 with the tested modular build, with Death Reader and OOZ in DCRNativeMultiASI.dll. The author reported that the modular build works in-game. Nexus review status is not established.

## Contents

- `ExpSystemRanks_ASI_2.2/`: exact ASI release, C/C++ source, OOZ, build/test scripts, SVG/PNG assets, cooked MCM resources and license notices.
- `ExpSystemRanks_UE4SS_2.2/`: exact UE4SS release, updated Lua source, unchanged native DLLs, cooked MCM, nine icons, expanded original Death Reader baseline sources, and exact references to unchanged UE4SS 2.1 source files already published in this repository.

The `native.c` for ESRLive and accompanying 2.1 catalogs/build/tests are **not physically included** in this ZIP: the original repository is accessible via the GitHub connector, but its bytes could not be transferred into the packaging container. No substitute source was fabricated. To restore those exact files inside `ExpSystemRanks_UE4SS_2.2/Source/`, after extracting to the existing repository run:

```sh
python ExpSystemRanks_2.2_GitHub/ExpSystemRanks_UE4SS_2.2/Source/restore_unchanged_sources.py --repo .
```

If running from another directory, use the actual path to the script and local checkout. The `--online` option allows fallback to the GitHub public blob API. Every restored file is verified against its exact Git blob SHA-1. Existing 2.1 tests are historical baseline tests, not newly executed 2.2 tests; paths in them may need adaptation. The expanded Death Reader baseline includes historical assets, not current installation files. Do not copy its `baseline_assets` into the game.

## Distribution

Install only one edition; ASI requires a compatible x64 ASI loader, UE4SS edition requires compatible UE4SS, and MCM is a separate dependency. Owner reports 2.2 works on GOG; Steam/EGS compatibility has not been independently established. The ASI build retains FText buffers until process exit. Older test documentation remains unchanged for traceability. The original OOZ GPLv3-or-later license and notices are preserved; confirm permission and compatible licensing for the combined native work and provide complete corresponding source before public distribution. This bundle grants no new license. The editable Zone Kit project is not included in the supplied release archives; cooked MCM resources and existing blueprint references are provided, not a reconstruction of the project.

## Verification

Both current release ZIP archives passed CRC checks; runtime files match the corresponding source bundles byte for byte. Both unchanged UE4SS DLLs matched their existing GitHub 2.1 blob IDs. All nine PNG files and six MCM resource files matched across editions. `RELEASE_SHA256SUMS.txt` identifies the exact supplied release archives (including the internal ASI filename), and `BUNDLE_SHA256SUMS.txt` covers files in this bundle before restoring historical source blobs. No changes were pushed to GitHub.
