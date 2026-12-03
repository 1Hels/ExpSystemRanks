# ExpSystemRanks v1.0.15 — native component review

S.T.A.L.K.E.R. 2 mod by 1hels. This repository provides the native reader source and Lua integration from the final internal test build (1.0.20), intended for public version 1.0.15. It is not a complete installable mod or Zone Kit project.

## What the native component does

- Opens `%LOCALAPPDATA%\Stalker2\Saved\GOG\SaveGames\CampaignsSave.sav` for reading. This source is specific to the GOG save path.
- Validates the save CRC and Kraken header; uses the adjacent standalone `ooz.exe` to decompress a temporary copy. It does not modify the original save.
- Starts the decoder via CreateProcessW with CREATE_NO_WINDOW to avoid console flashes, and waits up to 10 seconds before terminating a timed-out child.
- Writes temporary packed/raw files and a local status report in the mod directory; temporary files are cleaned up during normal operation. A worker polls once per second while enabled and caches unchanged save content.
- Extracts campaign IDs and death counts from analytics records. The selected slot is a candidate, not independently guaranteed to be the active campaign. Lua handles campaign binding and applies the configurable penalty.
- Exports `luaopen_dcr_native` and `luaopen_dcr_stop`, called by UE4SS Lua via package.loadlib. The worker is disabled by the stop export; the pinned library and sleeping thread remain until process exit.

The native source has no network operations. The imported Windows API library is KERNEL32.dll. The external decoder is a separate third-party executable; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Review files

- `Native_source.c`: unchanged native source from the release candidate.
- `main.lua`: unchanged Lua integration from that candidate.
- `BUILD.md`, `build.bat`, `kernel32.def`: instructions and files for rebuilding the native DLL.
- `SHA256SUMS.txt`: hashes of the files in the local final candidate.

No game saves, personal logs, compiled binaries or game assets are included in this source package.
