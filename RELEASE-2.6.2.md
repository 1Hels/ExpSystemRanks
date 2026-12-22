# ExpSystemRanks 2.6.2 — release build (dynamic-only ABI)

**Owner decision (2026-12-22):** full stable release **without waiver** under the owner-approved updated scope (see [2026-12-22-owner-release-scope-BT24.md](quality/results/2026-12-22-owner-release-scope-BT24.md) in the development repository):
- T11 / ESR-004 / ESR-079–081 are excluded from pre-release gating because the original Steam build 27328483 is unavailable and foreign-user reports cannot be reproduced without their logs/saves/systems; they remain recorded as external/unverifiable until public distribution.
- D04 independent security review is **SKIPPED until further owner notice**; the D04 prompt and prior report remain in `quality/` and are not deleted.
- Experimental `PDA-Shadow` and ESR-076 are out of the supported profile/checks (supported profile: 100/101 mods without `PDA-Shadow`).
- T10/P02 default for this cycle: **10 reloads/deaths and 30 min soak** (equal-condition comparison with 2.4/2.6 retained; earlier 100/2h evidence is historical).
- `v2.6.1` and previous pre-releases are not overwritten.

## Runtime provenance and build

- Version: **2.6.2**; stage marker: `ESR Native Core 2.6.2 Release`; common log: `Stalker2/Binaries/Win64/ExpSystemRanks.log`.
- Runtime source is the 2.6.1 dynamic-only line validated as Battle Test 24 (`a14dfffacacd4618a951701dae9067ba550aabee`) plus the release version/stage label change (`adapter_provenance.h`). No XP, rank, death-penalty, MCM, UI or localization balance logic was changed for the release build.
- **Dynamic-only ABI:** the compiled core contains no known executable profiles, PE fingerprints, platform mapping or archived FText reference bodies; those vectors/bodies live only in Source test fixtures (`game_profiles.h`, `test_known_text_profiles.h`). Known-layout mode is compiled out as constant 0; FText lifecycle is derived from live FProperty/vtable objects. `ESR_DISABLE_DYNAMIC_LAYOUT=1` remains a fail-closed kill switch.
- **ESR-072:** fresh-campaign empty quest map is validated structurally (unique map candidate + reference-validated zero-completed quest array, two stable confirmations) without requiring a known executable profile; otherwise fail-closed.
- **ESR-082:** read-only ABI preflight retries up to 10 × 100 ms to tolerate transient UE4SS hook installation, then remains fail-closed.
- **Platform hint:** `esr_death_set_platform(0)` (AUTO). If both GOG and STEAM `CampaignsSave.sav` exist and Death Penalty > 0, set `DCR_platform.txt` to `GOG` or `STEAM`; AUTO stays fail-closed (`multiple_platforms_set_DCR_platform_txt_and_restart`) rather than guessing.
- **Steam 2.1.5 + UE4SS:** UE4SS 3.0.1 requires compatible third-party signatures (Nexus mod 3405) for `ProcessLocalScriptFunction`; the fix is external, is not bundled, and ASI needs no such fix.

## Verified evidence carried into 2.6.2

- **CI / packaging:** final `release/2.6.2` build, independent acceptance audit (672/0/0 cases, 100 legacy test invocations, ownership/static/clean rebuild/binary provenance checks), security screening, Vortex ASI/UE4SS staging and corresponding-source archive checks are run for the exact release SHA; exact run IDs, asset sizes and SHA256 are published in the GitHub Release `v2.6.2`.
- **BT24 pre-release real game (same runtime logic, exact candidate SHA `a14dfff`):**
  - GOG 2.1.0 ASI and UE4SS visible UI (100/101 without `PDA-Shadow`): READY 88/88 s, dynamic-only activation, all probes, XP 27107/tier 8, full PDA chain to `UI_NATIVE_OK`, 0 errors; UE4SS.log 1585 lines/0 Lua errors/`Native bootstrap invoked`.
  - Steam 2.1.5 (27465765) ASI and UE4SS with temporary external Nexus 3405 signature fix: dynamic-only, XP 534/tier 1, `TICK_RESOLVED_RVA=0x6A7BCA`, full PDA chain, 0 errors; UE4SS.log 1589 lines/0 fatal AOB/0 Lua errors; signatures restored after test.
  - ESR-082 series: GOG hidden UE4SS 6/6 + Steam UE4SS (external sigfix) 4/4 PASS, all `LAYOUT_ABI_PREFLIGHT_OK`, 0 `UNVERIFIED`, 0 ESR/UE4SS errors; plus BT24 visible UE4SS runs.
  - ESR-078 reload (exit to main menu → 60 s → Continue → PDA): GOG 2.1.0 UE4SS ≈14.3 s after Continue and ASI ≈14.2 s, metadata expedited, `XP_COMBINED=2`, full PDA chain to `UI_NATIVE_OK`, 0 errors.
  - T06: 21 MCM threshold/level changes, all 8 tiers/4 ranks up/down, 6 `RANK_SYNC_OK`, 0 errors. T07: Death Penalty=10, death count 234→235, penalty 2340→2350, XP rebase confirmed, explicit `DCR_platform.txt=GOG` restored to AUTO, 0 errors.
  - T10 death/reload: 10/10 cycles PASS (`XP_LOAD_CONTEXT_LOST_AT_MS=10`, `XP_LOAD_CONTEXT_READY_AT_MS=11`, `XP_COMBINED=21`, `UI_NATIVE_OK=20`, 0 errors).
  - ESR-077 (frame proxy/internal PERF, GOG ASI, 8 PDA/pause cycles): 15256 frames, mean 17.0386 ms, p50/p95/p99=17/17/17 ms; 8 frames >100 ms (startup/pause spikes) vs 44 on BT17; `mcm_job` max 1.9–3.3 ms vs ~380 ms on BT17; no recurring ~4 s hitch pattern. Elevated PresentMon and 30-min soak are recorded for the final Release SHA.
  - GOG/Steam runtime, saves and initial UE4SS signatures restored after every run (GOG 61 saves; Steam 107 saves; no backups/processes left).
- **Final Release SHA checks:** full CI (build, audit, security), downloaded Vortex/source archive verification, four-combination smoke/visible runs, reload, death/soak and PresentMon/frame measurements on the exact `v2.6.2` SHA are recorded in the GitHub Release notes and the development `quality/results/` report; no PASS is transferred from a different binary without that explicit final-SHA run.

## Installation and limitations

- Install only one edition (ASI or UE4SS) from Vortex; compatible x64 ASI loader (ASI) or UE4SS (UE4SS) and MCM are separate requirements; back up saves.
- Supported profile: GOG 2.1.0 and Steam 2.1.5 (and dynamic-compatible layouts that pass runtime validation), active 100/101 mods **without experimental `PDA-Shadow`**.
- Steam 2.1.5 UE4SS requires the external Nexus 3405 signature fix (not bundled).
- External/unverifiable legacy reports (T11, ESR-004 original build 27328483, ESR-079–081) remain tracked; new bug reports are expected after public distribution.
- D04 independent security review is skipped until further owner notice; prior D04 report/prompt are preserved.
- Residual time native reference/empty-data fallback constants remain runtime-validated (ESR-072); Steam 2.1.5 fresh-campaign real run and elevated PresentMon/30-min soak are recorded separately for the final SHA.
- License notices (`OOZ_COPYING.txt`, `THIRD_PARTY_NOTICES.md`) are preserved; corresponding sources are supplied separately.
