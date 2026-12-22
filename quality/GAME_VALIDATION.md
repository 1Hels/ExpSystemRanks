# ESR 2.6.1 — practical game validation protocol (NOT RUN)

This guide translates the existing T01–T12 matrix into an executable game session; it does not add requirements or declare game acceptance. Do not distribute or install the withdrawn Battle Test 1. Use an explicitly admitted, exact candidate ZIP only after pre-game gates and applicable permissions. Prefer GOG first, then Steam for material compatibility and final matrix. Preserve existing saves via separate copies, do not run cleanup on the only copy. Do not publish raw player saves, logs, addresses, account information or private paths.

## Record once per session
- Exact mod version/SHA and hashes, game edition/build, adapter (only one installed), original failure configuration vs clean baseline, other mods and PDA Ready state, GPU/driver, graphics settings, save/campaign alias, date and measured wall time.
- Capture complete ExpSystemRanks.log, UE4SS log if applicable, state export and screenshots before/after each key event; store raw files locally, use redacted evidence in public results. Use copies from the same original save for baseline and candidate.
- One row per test: ID, candidate SHA, edition/adapter, scenario, expected, actual, PASS/FAIL/BLOCKED/SKIP, evidence filename/event, correction and rerun ID. No PASS from a different SHA.

## Owner directives 2026-12-22 (scope update)
- T11 / ESR-004 / ESR-079–081 are excluded from pre-requisite release gating: original Steam build 27328483 is unavailable and foreign-user reports cannot be reproduced without their logs/saves/systems; they remain recorded externally and are revisited after public distribution. No waiver is needed for them under the updated scope.
- D04 independent security review is **SKIPPED until further owner notice**; the D04 prompt and prior report remain in `quality/` and are not deleted. Every report must state that D04 is skipped per owner directive.
- Experimental `PDA-Shadow` and ESR-076 are excluded from the supported profile and checks (owner develops `PDA-Shadow` separately later).
- T10/P02 default is **10 reloads/deaths and 30 min soak** (equal-condition comparison with 2.4/2.6 retained; prior 100/2h evidence is historical only).
- Hidden/small-window execution without screen capture is supported; concurrent rendering by another game copy invalidates frametime/CPU performance measurements but functional checks may run in isolation. Details: [2026-12-22-owner-release-scope-BT24.md](results/2026-12-22-owner-release-scope-BT24.md).

## Practical sequence (repeat in four platform/adapter combinations)
| ID | Action / observable success | Evidence |
|---|---|---|
| T01 | Clean start with correct single loader; separately test missing dependency and duplicate-loader rejection using isolated test copy. Native failure must not claim readiness. | Stable log, adapter/version, lifecycle and error markers |
| T02 | Load copied known save, wait for world, do not open PDA initially; then open and record UI. No phantom zero or endless pending. Four stable rebase samples when needed. | XP_HOLD_AT_MS, XP_SAMPLE_AT_MS, XP_COMMIT_AT_MS, UI_ROW_MOUNT_AT_MS, UI_LAYOUT_READY_AT_MS |
| T03 | Fresh campaign, verify actual zero stats and first 1/2/6/10 kills in controlled known species. Check each delta using configured reward, not fixed fixture XP. | Actual game stats and XP_COMBINED, state export; no frozen XP |
| T04 | Exercise every 18 mutant and six NPC reward bands, special/named/unclassified types, head/stealth/knife/grenade, main/side quests, artifact/anomaly, location/hub/region, blueprint, repair, coupons and time. Isolate one contribution at a time or record all simultaneous changes. | Before/after counts, active 47 rates, expected/actual delta; opened and closed PDA |
| T05 | Export/record all 47 MCM values; use controlled custom values, valid and invalid thresholds, restart, change while PDA open, late/absent subsystem with isolated profile. Preserve legacy custom values; no destructive cleanup until migration verified. | MCM_SETTINGS_READY, MCM_CHANGED, MCM_SETTINGS_APPLIED; rejected/incomplete conditions; compare values before/after |
| T06 | Exercise all eight displayed tiers and four actual game ranks up/down through controlled settings or normal test progress. Observe target vs actual, no stale update. | target_game_rank, actual_game_rank, rank_command_sent, RANK_SYNC_OK or explicit reject |
| T07 | Test penalty off/on, death, reload earlier save, switch copied campaigns, return to old campaign. Compare correct death counts and XP; do not save over only copy. CRC/unsupported samples remain offline unless safely prepared. | Campaign alias, in-game death count, XP_REBASE_CONFIRMED; no false zero or cross-campaign penalty |
| T08 | Open/close PDA before/after XP ready, change money/blueprints while open/closed, locale, sizes, repeated reload, PDA Ready on/off, other PDA mods. No duplicate rows, disappearance or accumulating height. | UI_DATA_PENDING/READY, UI_ROW_MOUNT_DATA_READY, UI_LAYOUT_READY_ON_MOUNT, UI_TEXT_REBOUND, screenshots |
| T09 | Normal recovery from observable missing subsystem/late data and safe real fault scenarios. Host-only artificial pointer or memory faults stay in harness. Record runtime rejection and continuing raw XP separately. | XP_PENDING, XP_SOURCE_MASK, RANK_PROBE_REJECT, XP_CALLBACK_OVERRUN_READ_ONLY/RECOVERED; no unsafe manual memory modification |
| T10 | Focus/minimize, menu/back, **10 reloads/deaths, 30 min+ soak** (owner directive 2026-12-22; earlier 100 reloads/deaths and 2h+ superseded for new runs, historical evidence retained), long UI updates; compare 2.4/2.6 and candidate with same save/settings/route. Track failures instead of continuing destructive tests. | Process private bytes samples, CPU and frametime p50/p95/p99, log size, object counts if trustworthy, PERF_WINDOW markers |
| T11 | Reproduce original Steam XP 551/frozen and Tick reject, missing MCM and PDA regression; capture exact original failure setup, not just any working installation. | Original full private log, build/adapter/mod list, repeat same scenario on candidate; distinguish raw XP from native rank/UI/MCM |
| T12 | Verify exact downloadable ZIP root and required files/hashes, no duplicate loader/source/logs, license/source and independent security requirements. | Archive manifest, hashes, clean installation, approval; no public release by CI alone |

## Measurement method
Use same copied save, hardware/driver, graphics, mod composition, route and duration per version. Record warm/cold start separately. Use wall-clock session/video times and existing logged monotonic timestamps for latency, not absolute FPS estimates. Pair XP_HOLD/XP_COMMIT, row mount and layout readiness events with the same load sequence; separately record first input/open-PDA time. PERF_WINDOW_MS, PERF_TICK_FULL_SCANS, PERF_DISPATCH_QUEUED and PERF_DISPATCH_NO_WORK provide internal counts, not standalone game frametime. Collect process private bytes and CPU at fixed intervals and compare slope; record game-wide frametime percentiles using the same capture tool for all versions. Thresholds require baseline measurements and owner agreement. Stop on crash, persistent freeze, wrong XP/penalty/rank, destructive migration or repeatable UI loss; retain evidence before restarting. Any failed scenario remains FAIL until exact corrected SHA retest.

## Missing evidence before the private candidate can be admitted
Original failing Steam configuration (complete existing local logs and exact game build/adapter/mod list); trusted live local-player/campaign evidence rather than guessed engine layout; owner decision for absent/unverified MCM and legacy mapping if unavailable; independent security/license/permission prerequisites per acceptance. No implication that game-only tests must already pass before private test packaging. Current test-only revision 06c5952, CI 49575192334; no playable package or game execution in this environment.

## Local log comparison helper
Run `python quality/summarize_game_log.py --self-test` from a source checkout. Then `python quality/summarize_game_log.py "old.log" "candidate.log"` on local copies. Input indices follow argument order; output does not include raw lines or file paths. Profile blocks are not independent launches; no automatic PASS inference. Pair with actual observed game stats, version/hash and configuration. Keep original logs private. See [historical comparison](results/2026-12-15-platform-incident-evidence.md).

## Internal performance-window comparison
Run `python quality/summarize_perf_log.py "baseline.log" "candidate.log"` against local copies. Run `--self-test` to validate the helper. Compare reported duration, per-operation count/weighted mean/max and counters per reporting minute only for matched test conditions. Missing counters are not zero, partial windows are counted separately. These are elapsed internal timings, not CPU usage, FPS, frametime percentiles or memory slope; retain the external captures required by T10. See [historical performance evidence](results/2026-12-15-performance-evidence.md).

## External process counters (Windows)
Use the read-only collector `quality/Measure-ESRProcess.ps1` from the source checkout. Obtain the running game's PID from Task Manager. For each version use a new local CSV, the same sampling interval and scenario. Example (replace 12345 with actual PID and provide the actual existing log path):
```powershell
.\quality\Measure-ESRProcess.ps1 -GameProcessId 12345 -DurationSeconds 1800 -IntervalSeconds 5 -OutputCsv ".\esr-test.csv" -LogPath ".\ExpSystemRanks.log"
```
The script records cumulative process CPU seconds, interval CPU as one-core percent and percent of sampler-visible logical processors, private bytes, working set and optional log length. Initial interval CPU is blank; absent log length is blank, not zero. Each row is flushed locally, an existing CSV is not overwritten, and the sample ends if the selected process disappears or its identity changes. Store output and completion status together. An incomplete capture is not a two-hour PASS. Use identical hardware and capture settings; the normalized CPU denominator is not necessarily machine capacity. Compute memory slope and CPU comparison from the recorded interval data, retain separate frametime capture and actual game observations. No game memory inspection, save modification or network activity is required.

## Downloaded runtime archive verification (T12 preparation)
After candidate admission and download of the actual Vortex artifact, use the audit inventory from the exact tested commit (not a different build):

```text
python quality/verify_vortex_archive.py --archive candidate.zip --edition asi --inventory distribution-inventory.json --commit FULL_COMMIT_SHA
```
Use `ue4ss` for the other edition. This validates the exact expected archive members, loader separation, manifest hashes and independently inventoried binary, asset, support and notice hashes. It does not create, install or execute an archive. The independent audit inventory establishes PE x64 and version checks for the exact matching binaries. The separate source archive, real candidate installation, provenance permissions, expert review and admission remain separately mandatory. The fixture self-test uses inert text files, not a playable package. Do not use the test tool's success as release permission.

## Separate source ZIP verification (T12 preparation)
After approved candidate/source artifact download, use a checkout containing the exact audited commit:

```text
python quality/verify_source_archive.py --commit FULL_COMMIT_SHA --archive source.zip
```
Without `--archive` this checks the expected Git file inventory only. The tool maps the existing source staging recipe and verifies exact member set, size and Git blob identity without extracting files. Inert fixture test uses `--self-test`. Do not infer source completeness, license clearance, or real final source archive acceptance from inventory PASS. Update the recipe/inventory if the admitted candidate changes source staging inputs.

## MCM rank policy (A09, owner decision)
Test installed-but-late MCM, missing MCM, valid settings, lost/expired verification, and restored settings in isolation. XP and computed ESR display tiers use defaults before first read, last verified settings after loss, and current user values after complete verification. Do not equate ready XP with approved game-rank synchronization. While MCM unverified, no new rank sync job; when complete settings and current XP generation are confirmed, rank synchronization may resume. Verify no temporary game-rank changes from fallback values and no UI/MCM starvation. Without MCM, test base XP and display; actual game-rank sync is deferred under strict policy. Existing prerequisites not silently waived. Preserve old settings. Actual game test remains NOT RUN.

## T11 alternate baseline evidence when original log is unavailable
Use the existing release only (not the withdrawn or unapproved candidate) following [D01 experiment](results/2026-12-15-a09-followup-and-d01-reproduction.md). The starting XP need not be exactly 551. Compare qualifying in-game statistics and XP after each of six kills, capture full private journal and configuration, and classify the outcome. A successful baseline run does not demonstrate equivalence or resolve the original failure. No new game candidate is authorized by this experiment.

### T07 — additional ESR-058 scenario
On disposable backed-up test campaigns, verify the penalty with one campaign, then create another campaign and return to the original. If the count of stored campaigns changes, observe a renewed confirmation before multi-campaign penalty application. Test return to one campaign only with disposable test data; never delete the user's actual saves. Confirm penalty-off behavior and normal death increments on an unchanged campaign configuration. Record the exact configuration, XP and observed death count. Host results do not prove live campaign identity.

### T05/T06 — settings evidence in local journal summaries
The summary helper now counts exact `SETTINGS_SOURCE` observations and reports first/last observed source, changes and the last valid applied generation within each profile block. Missing provenance remains unknown (null), not proof that MCM is absent or defaults were used. Repeated verified observations and elapsed freshness cannot be inferred from a transition log. Compare with the actual game state, XP and rank observations. Malformed generation lines are not counted as applied settings. No automatic PASS verdict.
