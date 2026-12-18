# ExpSystemRanks 2.6.1 — release build

**Owner decision (2026-12-18):** after reviewing the BT18 evidence and the remaining open acceptance gaps, the repository owner explicitly directed publishing a stable 2.6.1 release with bilingual patch notes. This is an **owner-approved release with a documented waiver of remaining formal gates and known limitations**. It does not silently close defects and does not claim full GAME-PASS. Open defects, quality scores and the acceptance matrix remain recorded in the repository and GitHub Issues.

## Runtime provenance and build

- Version: **2.6.1**; build stage marker: `ESR Native Core 2.6.1 Release`.
- Runtime source is the 2.6.1 code validated as Battle Test 18 (`f652315b7bd826873299cbbe3196af2210c2d511`) plus the release build-label change (`adapter_provenance.h` stage `"Release"`). No XP, rank, death-penalty, MCM, UI or localization logic was changed for the release build.
- Built from the `release/2.6.1` branch/tag `v2.6.1` by GitHub Actions (compilation, regression/acceptance tests, security screening, provenance and staged-archive verification). Exact CI run IDs, archive hashes and public links are published in the GitHub Release `v2.6.1`.

## Validated evidence carried into 2.6.1

- **GOG 2.1.0 ASI 100/101, external elevated PresentMon 2.6.1, equal 165 s route:** 9855 rows, mean 16.742 / p50 16.658 / p95 18.457 / p99 20.187 / max 325.048 ms; >50/>100 ms = 3/3 (startup and first UI load) versus 44 >100 ms frames with recurring ~4-second hitches on BT17. No recurring >100 ms transition hitches after the ESR-077 MCM layout cache fix.
- **Steam 2.1.1 ASI and UE4SS, 100/101, visible known T10 route, 165 s PresentMon + 170 s process capture:** ASI 9857 rows, mean 16.735 / p95 18.350 / p99 23.154 ms, >50/>100 = 2/1; UE4SS 9852 rows, mean 16.744 / p95 17.804 / p99 19.834 ms, >50/>100 = 3/3. Both confirmed `PROFILE STEAM 2.1.1 layout`, `MCM_SETTINGS_READY`, XP 534, full PDA chain, no Lua errors or game-thread lock; isolated startup/UI spikes only, no recurring ~4-second pattern.
- **GOG 2.1.0 ASI 100/101, 100 death/reload cycles:** 100/100 PASS, 4354.028 s (~72.6 min), 0 failed cycles, 0 new CrashContext, 0 Lua errors, 0 game-thread lock; 100 `XP_LOAD_CONTEXT_LOST_AT_MS`, 101 `XP_LOAD_CONTEXT_READY_AT_MS`, 108 `XP_COMBINED`. CPU mean 283.45%; segment mean private bytes 13,633.5 → 13,638.2 → 13,764.8 MiB (+~1%, with 12.3–16.4 GiB reload-phase swings and no sustained linear growth); mean working set 17.6 → 12.5 GiB. Original 38 GOG saves were restored.
- **T05 persistence (BT18 ASI, GOG 100/101):** `Trainee=200` persisted across F5 save, restart and auto-load; 47-setting snapshot, `MCM_CHANGED Trainee=200`, `SETTINGS_SOURCE verified_mcm`, XP 236, `preview_tier=2`, `next_threshold=3000` confirmed.
- **Functional checks (BT18, GOG ASI/UE4SS):** T05 valid/invalid/recovery, T06 all 8 tiers and 4 game ranks up/down (16 recalcs, 6 `RANK_SYNC_OK`), partial T08 full PDA chain, T07 key death-penalty/reload scenario on BT17, preserved XP/rank/MCM/UI behavior.

## Known limitations and accepted risks (owner waiver, 2026-12-18)

1. **ESR-076 (OPEN, P1), experimental `PDA-Shadow`:** a single full 101/101 2-hour active soak with `PDALifecycleProbe` passed (7200.026 s, 0 crashes/Lua errors), but the next full101 launch crashed with `EXCEPTION_ACCESS_VIOLATION` in a 26-frame `UE4SS` stack with `UE4SS.dll`/`PDAWarm.dll` in the crash context. The supported release profile is **100/101 without experimental `PDA-Shadow`**; full 101/101 with `PDA-Shadow` is unstable and not recommended.
2. **ESR-077 (OPEN, P2) / formal T10/P02 closure:** the regression is fixed and repeatedly verified, but the full closure matrix is not complete: Steam 2-hour+ soak, Steam 100 reload/death cycles, forced-dynamic BT18, GOG UE4SS equal PresentMon/100-cycle/2h soak, 101-profile stability, some T10 sub-scenarios (focus/minimize, main menu/back, 10k text updates, live object counts) and explicit owner-approved performance thresholds remain open.
3. **Formal GAME-PASS T01–T09 is not complete:** T03/T04 real gameplay reward coverage (first kills, all 18 mutants/6 NPC bands, special/named/unclassified, quests, artifacts/anomalies, locations/hubs/regions, blueprint, repair, coupons, time) was not executed; full T05 absent/late MCM and live legacy migration were not executed; full T07 campaign switching/earlier saves/additional penalty cases, full T08 money/blueprint/locale/PDA Ready/other PDA mod scenarios, and real T09 subsystem fault/recovery scenarios remain open. Formal four-combination GOG/Steam × ASI/UE4SS evidence is not complete; BT17/BT18 partial evidence is not a substitute.
4. **Previously owner-waived items:** T11/A07/D01 and A08/D02 remain owner-directed skips/waivers with residual risk recorded in the repository; they are not closed by this release.
5. **Distribution and licensing notices:** `OOZ_COPYING.txt` and `THIRD_PARTY_NOTICES.md` are preserved. This release is not a malware-free guarantee or independent antivirus certification. No Nexus publication is performed. Back up saves and use a supported 100/101 mod profile (no experimental `PDA-Shadow`).

## Distribution

- ASI edition: `Stalker2/` at archive root, `ExpSystemRanksASI.asi`, `DCRNativeMultiASI.dll`, `ESRNativeCore.dll`, icons and MCM assets; requires Ultimate ASI Loader x64 and MCM separately.
- UE4SS edition: `Stalker2/` at archive root, UE4SS mod files and shared core/reader DLLs; requires UE4SS and MCM separately.
- Choose **one** edition, install through Vortex; disable old editions and remove undeployed legacy files. Common log: `Stalker2/Binaries/Win64/ExpSystemRanks.log`.
- Corresponding sources are supplied in the separate Source ZIP; exact hashes, asset links and CI run IDs are published in the GitHub Release `v2.6.1`.
