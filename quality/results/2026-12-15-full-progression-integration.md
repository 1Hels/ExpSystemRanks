# Full progression/admission integration and pre-game closure crosswalk — 2026-12-15

Stage 4/7 (3 completed, 43% milestone fraction). Last fully green regression SHA f4a10e838c45547d1338973fc0c21a60329bcfc1. Additional screen SHA 166a7b9b6f38f6f2225c9f182085a2a0aa1740ea; runtime source unchanged. No battle package.


## 2026-12-15 full progression/admission integration and additional security screening
- ESR-016/024/033/039/047: 5b4205b942d40ca3c857615b316c9184aa4d7274 (test-only), CI 49554776794/job 152578274676 SUCCESS. Replace injected XP commit in worker/dispatch/MCM replay with actual progression, reward functions, xp_gate and actual player commit; deterministic artifact source fixture 6000→10000 immediate increase, 6000→1000 four-frame decrease; pending/ready writer failure and equal-frame retry; threshold-only rank target and UI snapshot. Synthetic source, time, writer and engine callback boundaries; no game balance change.
- 8d17aaf855ee8d7f3bf8044f37e5053a03f50752 (test-only), CI 49555102690/job 152579427915 SUCCESS. Actual second MCM completion after three rebase samples with equal numeric XP; exact historical test_progress_continuity_baseline.inc confirms too early; current restarts four-frame series and next rank job uses generation 2 only.
- f4a10e838c45547d1338973fc0c21a60329bcfc1 (test-only), CI 49555354889/job 152580333647 full SUCCESS. Replace simplified admission with actual dispatch_start and ui_prepare_job; native signature/slot validation fixture and UI discovery remain mocked; actual progression, pending retry, MCM, rank gate, install/poll and UI snapshot pass both historical negative and healthy/recovery controls. 99 reviewed legacy invocations, 382/0/0 independent, 80 historical Lua, MCM, strict save corpus sanitizers, ownership, zero Clang findings in four units, Windows x64 cross-build and four reproducible binaries. Same core 08ea36a10e00dc7150caf229ff9659667df7ac2383d33eb93adc8011b5c59884; no runtime source changes in this session's progression batch. All three Vortex workflows skipped.
- ESR-037: 166a7b9b6f38f6f2225c9f182085a2a0aa1740ea adds separate cppcheck source screen and ClamAV signature scan, no runtime source changes or package. CI 49556106485/job 152582974890 binary-screen SUCCESS. Freshclam downloaded daily 28212/main 63/bytecode 339; ClamAV 1.5.5/28212 (2026-12-15), harmless EICAR positive control detected. Scanned exact four binaries matching f4a10e838c45 clean-rebuild SHA256, 4 scanned, 0 infected. Does not certify absence of malware or expert security review, assets and third-party executables not scanned. Source-screen job 152582973945 is in progress at this checkpoint, no result claimed. Prior local check: git/clang available, cppcheck/semgrep/clamscan/flawfinder absent, GitHub DNS inaccessible in local container; CI provides separate tools. Daybreak launcher/native scan context unavailable and no explicit Daybreak task; no claim of expert scan.


## Exact regression evidence
[CI 49555354889](https://github.com/1Hels/ExpSystemRanks/actions/runs/49555354889), job 152580333647:
```
2026-12-15T13:50:32.3336362Z BASELINE NEGATIVE REPRO: integrated rebase confirms across second MCM generation at equal XP
2026-12-15T13:50:33.0204153Z PASS actual integrated rebase restarts four-frame confirmation after second MCM generation
2026-12-15T13:50:33.0205220Z PASS actual worker/dispatch/MCM/progression integration: immediate increase, four-frame decrease, pending and ready writer retry, rank and UI generation handoff
2026-12-15T13:51:11.5937901Z PASS legacy execution inventory: 99 reviewed top-level test invocations; omitted, replaced, duplicated and empty streams rejected
2026-12-15T13:51:20.6359319Z AUDIT SUMMARY {'PASS': 382, 'FAIL': 0, 'ERROR': 0}
2026-12-15T13:51:20.6748295Z PASS historical Lua case inventory: 80 cases; omission/replacement/duplicate/empty rejected
2026-12-15T13:51:33.9957104Z OWNERSHIP GATE PASS: no unreviewed mutable/escaped intersection, no indirect worker calls
2026-12-15T13:51:46.5938852Z STATIC_ANALYSIS probe.c: exit=0 findings=0
2026-12-15T13:51:47.8575791Z STATIC_ANALYSIS death_reader.c: exit=0 findings=0
2026-12-15T13:51:47.9120690Z STATIC_ANALYSIS asi_loader.c: exit=0 findings=0
2026-12-15T13:51:47.9302582Z STATIC_ANALYSIS ue4ss_loader.c: exit=0 findings=0
2026-12-15T13:52:04.1360669Z PASS same-toolchain clean rebuild byte identity (no runtime package)
```
Regression and signature scan binary SHA256:
- ExpSystemRanksASI.asi 9164c6b1e4e27fdc693b75dd85bfbf129e6cbb1eff0c7dbd04005cd7b1e25989
- ESRNativeCore.dll 08ea36a10e00dc7150caf229ff9659667df7ac2383d33eb93adc8011b5c59884
- DCRNativeMultiASI.dll 43dfe2ea34a2fec191d5b0d8503d43cc5779cfe2b3ea00e68af05667d539441c
- ESRBootstrap.dll ae2cf3e9fc365778b6fed3caecebaa222eb8462d707d9fe732368d8615a44586

[Additional screening CI 49556106485](https://github.com/1Hels/ExpSystemRanks/actions/runs/49556106485), binary job 152582974890:
```
2026-12-15T13:54:29.7322215Z ClamAV 1.5.5/28212/Tue Dec 15 06:27:45 2026
2026-12-15T13:54:36.7732548Z PASS harmless EICAR positive control
2026-12-15T13:54:44.8314653Z Scanned files: 4
2026-12-15T13:54:44.8314947Z Infected files: 0
2026-12-15T13:54:44.8335662Z PASS signature screening of four exact binaries; not a malware-free guarantee or license approval
```

## Closure crosswalk — all 49 persistent IDs
This incorporates the earlier 48-ID crosswalk and later actual source integration. HOST-PASS remains bounded, not CLOSED or GAME-PASS. Every ID still retains its original defect-register history and closure gate.

| ID | Evidence and current decision | Remaining gate |
|---|---|---|
| ESR-001 | Host evidence: delayed startup, recovery pacing, staged manager discovery | T01/T02/T11: real world/manager initialization and original configuration |
| ESR-002 | Host evidence: known layout, checked maps and actual progression; historical ambiguous sources not reproduced in target game | T03/T11: both actual platform layouts, new campaign 0–10 kills, original Steam case |
| ESR-003 | Host evidence: source rejection, missing source mask and recovery | T04/T09/T11: complete original user log, every live source delta and recovery |
| ESR-004 | OPEN: source refuses unverifiable dispatch; old Steam signature rejection not resolved by mock | T01/T06/T11: exact original executable/runtime chain and failing config; no speculative dispatch bypass |
| ESR-005 | Host evidence: complete MCM data, absence of optional cleaner actors, staged discovery | T05/T11: actual cooked Blueprint/manager and delayed MCM both adapters/platforms |
| ESR-006 | Host evidence: whole-batch thresholds, invalid/duplicate/missing fields, min/max | T05: actual user threshold values and old settings migration |
| ESR-007 | Host evidence: historical MCM authoring/cooked asset inventory and graph; does not execute shipped BP | T05/T11: actual legacy command behavior, no unsupported Lua compatibility assumption |
| ESR-008 | Host evidence: failed restore quarantine and XP worker continuation; integrated restore-conflict and protection quarantine preserves worker XP | T09/T10: real dispatcher conflict/recovery |
| ESR-009 | Host evidence: prior/current publish ordering, cancellation, late callbacks; actual admission and completion in worker loop, actual rank_tick boundary replay | T09/T10: actual concurrent engine callbacks |
| ESR-010 | Host evidence: raw overrun worker continues with frozen bindings/rates; completion and source checks, ownership and SPSC queue; this report adds post-death source check; actual worker/overrun/dispatch integration, running owner and late completion checked | OPEN: live concurrent engine, hung worker-native call, no recovery of a genuinely hung engine; T09/T10 |
| ESR-011 | Host evidence: recovery pacing, sliced scans, bounded fast mode | T02/T10/T11: comparative save-reload latency |
| ESR-012 | Host evidence: actual UI update plus MCM→analytics→PDA replay; actual worker progression to ui_prepare_job snapshot, threshold-only update | T04/T08/T11: every live source with PDA open/closed, original disappeared-card cases |
| ESR-013 | Host evidence: pending-to-ready UI, early owner and page selection | T02/T08: real PDA Ready on/off, early mount/commit timing |
| ESR-014 | Host evidence: reversible geometry, retained claims, bounded retry and page replacement | T08/T10: actual size metadata, appearance and external layout changes; +90 may be skipped when unverified |
| ESR-015 | Host evidence: read-only parser, selected death campaign discontinuity, CRC/invalid/stale results | OPEN: authoritative live campaign vs selected save identity; T07 both platforms and multi-campaign |
| ESR-016 | Host evidence: four-frame continuity, final context admission, rollback and pending provenance; actual integrated MCM decrease and second-generation restart vs historical function | T02/T03/T07: actual same-pawn new/earlier save and true live campaign identity |
| ESR-017 | Host evidence: exact MCM transaction/rollback targets, scratch release and menu visibility | T05/T09: actual migration/rollback and native lifetimes |
| ESR-018 | Host evidence: name entry/allocator admission, failed-call quarantine, language ownership | OPEN: no justified retry after uncertain native failure, live ABI/allocator and late recovery T01/T09 |
| ESR-019 | REPORT: shader reset association not causal evidence | BLOCKED original crash dump, GPU/driver A/B and exact mod configuration T11 |
| ESR-020 | Host evidence: text update beyond prior cap, 8192 actual mock lifecycle cycles and 10k synthetic updates | T08/T10: actual lifetime and memory slope beyond 10k changes |
| ESR-021 | Host evidence: repeat relevant fields, source frame recheck, checked reads and source ownership | T04/T09/T10: engine-wide snapshot coherence and overhead; equal-valued ABA not excluded |
| ESR-022 | Host evidence: duplicate set key rejection and healthy sets | T04/T09: live set semantics and transitions |
| ESR-023 | Host evidence: fresh registry identity, extent checks, new overrun second observation | T09/T10: GC/object recycling and actual identity semantics |
| ESR-024 | Host evidence: ready write/rename fault, unchanged retry, pending retry idle and overrun; failed pending and ready writes in actual progression/worker loop, equal-frame retry | T09/T10: real filesystem failure and consumer behavior |
| ESR-025 | Host evidence: archived 18-name fixture, relocation, pair swaps and missing SIDs | T04: exact live names for both editions, special rewards |
| ESR-026 | Host evidence: 12s burst plus bounded 3s grace, no cadence renewal on flaps; real load/recalc cadence in full worker replay | T02/T10: live load cadence/perf |
| ESR-027 | Host evidence: verified temporary lifecycle, bounded quarantine, init/conversion/set/release gates | T08/T10: UE ownership/SEH, memory slope and throughput |
| ESR-028 | Host evidence: startup state, terminal error, single worker, adapter admission | T01/T11: actual loader lifecycle and late engine init |
| ESR-029 | Host evidence: entry and reflected parameter checks, native call refusal, known profiles | OPEN: actual live ABI, existing Steam/UE4SS detours and compatibility; T01/T06/T08 |
| ESR-030 | Host evidence: staged manager/metadata/anchor traversal, F7 and combined budget admission | T02/T08/T10: actual worst-case wall/frame time, single native call cannot be preempted |
| ESR-031 | Host evidence: actual mount stages, owner/parent/row cleanup, tree completeness, text/geometry lifetime | T08/T10/T11: actual rendering, widget lifecycle and other PDA mods |
| ESR-032 | Host evidence: preservation-only cleaner and verified scratch release; old rows not erased just because new IDs exist | T05: prove migration of customized legacy values, owner decision if mapping unavailable |
| ESR-033 | Host evidence: settings provenance, stale results and same-job rank-query-only ordering; actual MCM→progression→rank admission and UI snapshot; same-generation positive/negative controls | OPEN: owner-approved behavior for missing/unverified MCM, actual defaults/last verified values T05/T06 |
| ESR-034 | Host evidence: adapter/version/export provenance, same format version | T01/T12: actual consumers and exact delivered candidate metadata |
| ESR-035 | BLOCKED: no exact new real-game candidate/matrix in this host environment | T01–T12: real Windows GOG/Steam × ASI/UE4SS |
| ESR-036 | Host evidence: raw mutation/truncation and pinned compressed vectors under configured sanitizers | T07/T09: real supported saves; not arbitrary decoder safety certification |
| ESR-037 | Host evidence: binary/asset/notice inventory and same-toolchain reproducibility; separate ClamAV signature screen of matching four binaries 0/4 detections; Cppcheck source screen running | BLOCKED independent security verification and combined-work license review; T12 |
| ESR-038 | Host evidence: escalating failure backoff, queued lease and late completion rejection; actual integrated cancellation/requeue and late completion backoff | T09/T10: live XP cadence under failures |
| ESR-039 | Host evidence: actual sparse-map/progression/export, historical ASI differential, 80 historical Lua and cross-component integration; worker_body, overrun, dispatch_start/poll/install, MCM poll/prepare/report/cancel, actual progression, commit and UI snapshot now integrated; rank_tick separately exercised | T03–T08: real full worker/engine path and historic-equivalent runs |
| ESR-040 | Host evidence: x64/imports/exports/markers/assets and reproducible binaries | T12: actual final ZIP/root/loader uniqueness and source/archive hash; Vortex intentionally skipped |
| ESR-041 | Host evidence: missing/invalid core and terminal adapter diagnostics | T01: actual loader errors including failure before DLL entry; Lua require not readiness |
| ESR-042 | Host evidence: unanimous hints, uncertain/retired distinction, controller/serial/pawn and completion checks; seven injected worker boundary failures and actual callback checks | OPEN: no proof selected controller is authoritative LocalPlayer; actual live simultaneous old/new controllers T02/T06/T08 |
| ESR-043 | Host evidence: generation tickets, 12000 actual-thread contention rounds and prior untagged repro; integrated actual admission and real callback phase replay | T09/T10: actual engine callback concurrency |
| ESR-044 | Host evidence: pending state before discovery failure and export retry | T01/T09: startup without worker/path and actual external consumers; no guaranteed write if inaccessible |
| ESR-045 | Host evidence: cooperative follow-up lease checks and expiry requeue; actual rank_tick and followup lease gates | T09/T10: actual long native calls; no forced cancellation |
| ESR-046 | Host evidence: isolated worker state writer/diagnostics ownership | T09/T10: actual concurrent logging and I/O |
| ESR-047 | Host evidence: frozen UI job snapshot and actual update cases; actual ui_prepare_job snapshot after increase/decrease/threshold-only MCM and correct generation | T08/T09: actual queued XP/UI state under worker progress |
| ESR-048 | Host evidence: bounded SPSC actual-thread test, drop accounting and single disk writer | T09/T10: actual callback logging and wall time |
| ESR-049 | Host evidence: actual old/new CAS and VirtualProtect restoration failure; explicit quarantine, idle ticket and continuing raw XP in integrated worker; no actual Windows memory-protection proof | T09/T10/T12: independent security review and actual Windows protection/restore behavior; quarantine does not restore protection |

## Distinct blockers and next action
- Architecture host integration requested in preceding checkpoint has passed for the defined mocks. It now executes actual progression/confirm_xp/commit, MCM, ordinary and overrun worker, admission/completion, UI job snapshot and separately real rank_tick with native-boundary mocks. This is not a full native UE lifetime test. Do not endlessly extend unrelated mock scenarios; do address actual findings from separate source scanner and repeat full CI on any runtime fix.
- ESR-004/029: obtain full original Steam report and exact loaded edition/executable profile, original configuration and verified live Tick entry/chain. Existing old partial logs and known static executable profiles do not establish live detour. Keep refusal of unknown chains; no guessed addresses.
- ESR-042: require exact supported game metadata for authoritative GameInstance/LocalPlayer/controller/pawn association and live simultaneous old/new controllers. Existing load_select_context/load_player_ready compare verified hints and backlinks but explicitly do not establish LocalPlayer authority. No arbitrary offset or native call.
- ESR-015/016: require reliable live campaign identity to compare to the selected death sample. Validate same-pawn load/rollback/new campaign, multi-campaign and CRC conditions. Current selected save is not proof of live campaign.
- ESR-032/033: owner decision on legacy customized rates mapping if unavailable, and explicit policy for missing/unverified MCM (current fallback calculates with defaults/last verified and may mutate rank). Options include keeping current behavior or allowing XP/UI with fallback while withholding native rank mutation until verified. No policy change without owner approval. Need actual cooked Blueprint behavior and 47 setting changes.
- ESR-010/018/027/049: engine lifetime, native failure/allocator/protection, real concurrency and timing require actual engine/Windows evidence. No forced cancellation or unsafe retry. A page left in uncertain protection is not certified safe.
- ESR-019: original crash dump, GPU/driver and mod A/B. Do not attribute hardware or shader reset to ESR without controlled evidence.
- ESR-037: separate signature screening now PASS for four exact binaries, source-screen pending. Expert independent security review remains distinct. Original reader authorization and compatible license of combined native work not established; source notice expressly warns not to infer public distribution permission from separate DLL or supplied GPL text. Do not treat source availability as license grant.
- ESR-035/040: genuine GOG/Steam × ASI/UE4SS Windows matrix, original failing configuration, 100 reloads/deaths, 2h+ soak and comparative CPU/frame p95/p99/private-byte/log/object counts remain NOT RUN; exact final Vortex ZIP not built. Distinguish prerequisites to private testing from evidence produced by actual testing; no circular claim of game PASS before a test build, but no build until available offline defects/coverage and applicable security/permission prerequisites are resolved. Main remains a64bac90461d985611da8c98804426ce4a45ca04.
- Immediate next step: retrieve source-screen result and triage every finding; any reproducible offline defect requires old/new replay, correction and full regression. If a tool limitation prevents meaningful evidence, mark BLOCKED rather than weaken controls. High reasoning. No package, no publication.
