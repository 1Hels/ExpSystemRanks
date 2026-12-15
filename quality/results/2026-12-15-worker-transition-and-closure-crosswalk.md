# Worker transition and remaining closure crosswalk — 2026-12-15

Audit branch only. Runtime SHA: 628473f9682b6aba5795c5283e7e66a5bfef98a6. Stage 4 of 7, three completed milestones (43%, not effort estimate). No new game candidate.

## Exact execution evidence
Parent 98cbc520e15b9ea51e44e4ba3afe4e534d67b9b4. The actual overrun sampling function checks source identity before the death reader and only player context afterwards. The correction validates the same analytics binding again before stats, clears the death sample and holds XP if the source disappears. The idle worker's post-death source check is unchanged. Frozen rates, ticket ownership, game callback admission, UI and gameplay arithmetic remain unchanged. The retained baseline is an exact slice of the parent function; the injected boundary is synthetic, not an observed engine crash.

Local manually transferred function slice, existing load policy and mock under clang ASan/UBSan: baseline entered stats after binding loss; corrected function did not, and healthy retry entered stats. This is a local focused replay, not a local full checkout build.

[CI 49543602904](https://github.com/1Hels/ExpSystemRanks/actions/runs/49543602904), job 152538967011, SUCCESS:
```
2026-12-15T12:49:07.9507473Z BASELINE NEGATIVE REPRO: overrun enters stats after analytics binding disappears during death read
2026-12-15T12:49:08.0808701Z PASS actual overrun analytics binding recheck after death read, healthy retry
2026-12-15T12:49:33.1655541Z PASS legacy execution inventory: 99 reviewed top-level test invocations; omitted, replaced, duplicated and empty streams rejected
2026-12-15T12:49:39.2682959Z AUDIT SUMMARY {'PASS': 382, 'FAIL': 0, 'ERROR': 0}
2026-12-15T12:49:39.3184900Z PASS historical Lua case inventory: 80 cases; omission/replacement/duplicate/empty rejected
2026-12-15T12:49:48.3998170Z OWNERSHIP GATE PASS: no unreviewed mutable/escaped intersection, no indirect worker calls
2026-12-15T12:49:57.4146702Z STATIC_ANALYSIS probe.c: exit=0 findings=0
2026-12-15T12:49:58.2937080Z STATIC_ANALYSIS death_reader.c: exit=0 findings=0
2026-12-15T12:49:58.3128546Z STATIC_ANALYSIS asi_loader.c: exit=0 findings=0
2026-12-15T12:49:58.3325392Z STATIC_ANALYSIS ue4ss_loader.c: exit=0 findings=0
2026-12-15T12:50:10.3768192Z PASS same-toolchain clean rebuild byte identity (no runtime package)
```

All workflow steps completed successfully, including read-only save parser, pinned compressed corpus, MCM asset inventory, x64 compilation and reproducibility. Exact same-toolchain SHA256 pairs:
- ExpSystemRanksASI.asi: 9164c6b1e4e27fdc693b75dd85bfbf129e6cbb1eff0c7dbd04005cd7b1e25989
- ESRNativeCore.dll: 04cd92c9908f51ae0dadbb1ffded4625690430c43735c5b81fba4efd6e911304
- DCRNativeMultiASI.dll: 43dfe2ea34a2fec191d5b0d8503d43cc5779cfe2b3ea00e68af05667d539441c
- ESRBootstrap.dll: ae2cf3e9fc365778b6fed3caecebaa222eb8462d707d9fe732368d8615a44586

Vortex run 49543602877 SKIPPED. No claim of a runtime ZIP. The 99 invocations, 382 independent assertions and 80 Lua cases are distinct inventory dimensions, not a single additive test count.

## Closure decisions — all durable ESR IDs

This is a navigation/closure crosswalk, not replacement for the historical defect register. "Host evidence" refers to bounded scenarios already recorded in DEFECT_REGISTER.md and TEST_MATRIX.md, now rerun by the above complete host CI; it does not imply the complete row or user incident is solved. No ID is CLOSED by this report. For every row needing game proof, use exact candidate SHA and the required four Windows combinations.

| ID | Current evidence / decision | Remaining gate |
|---|---|---|
| ESR-001 | Host evidence: delayed startup, recovery pacing, staged manager discovery | T01/T02/T11: real world/manager initialization and original configuration |
| ESR-002 | Host evidence: known layout, checked maps and actual progression; historical ambiguous sources not reproduced in target game | T03/T11: both actual platform layouts, new campaign 0–10 kills, original Steam case |
| ESR-003 | Host evidence: source rejection, missing source mask and recovery | T04/T09/T11: complete original user log, every live source delta and recovery |
| ESR-004 | OPEN: source refuses unverifiable dispatch; old Steam signature rejection not resolved by mock | T01/T06/T11: exact original executable/runtime chain and failing config; no speculative dispatch bypass |
| ESR-005 | Host evidence: complete MCM data, absence of optional cleaner actors, staged discovery | T05/T11: actual cooked Blueprint/manager and delayed MCM both adapters/platforms |
| ESR-006 | Host evidence: whole-batch thresholds, invalid/duplicate/missing fields, min/max | T05: actual user threshold values and old settings migration |
| ESR-007 | Host evidence: historical MCM authoring/cooked asset inventory and graph; does not execute shipped BP | T05/T11: actual legacy command behavior, no unsupported Lua compatibility assumption |
| ESR-008 | Host evidence: failed restore quarantine and XP worker continuation | T09/T10: real dispatcher conflict/recovery |
| ESR-009 | Host evidence: prior/current publish ordering, cancellation, late callbacks | T09/T10: actual concurrent engine callbacks |
| ESR-010 | Host evidence: raw overrun worker continues with frozen bindings/rates; completion and source checks, ownership and SPSC queue; this report adds post-death source check | OPEN: live concurrent engine, hung worker-native call, no recovery of a genuinely hung engine; T09/T10 |
| ESR-011 | Host evidence: recovery pacing, sliced scans, bounded fast mode | T02/T10/T11: comparative save-reload latency |
| ESR-012 | Host evidence: actual UI update plus MCM→analytics→PDA replay | T04/T08/T11: every live source with PDA open/closed, original disappeared-card cases |
| ESR-013 | Host evidence: pending-to-ready UI, early owner and page selection | T02/T08: real PDA Ready on/off, early mount/commit timing |
| ESR-014 | Host evidence: reversible geometry, retained claims, bounded retry and page replacement | T08/T10: actual size metadata, appearance and external layout changes; +90 may be skipped when unverified |
| ESR-015 | Host evidence: read-only parser, selected death campaign discontinuity, CRC/invalid/stale results | OPEN: authoritative live campaign vs selected save identity; T07 both platforms and multi-campaign |
| ESR-016 | Host evidence: four-frame continuity, final context admission, rollback and pending provenance | T02/T03/T07: actual same-pawn new/earlier save and true live campaign identity |
| ESR-017 | Host evidence: exact MCM transaction/rollback targets, scratch release and menu visibility | T05/T09: actual migration/rollback and native lifetimes |
| ESR-018 | Host evidence: name entry/allocator admission, failed-call quarantine, language ownership | OPEN: no justified retry after uncertain native failure, live ABI/allocator and late recovery T01/T09 |
| ESR-019 | REPORT: shader reset association not causal evidence | BLOCKED original crash dump, GPU/driver A/B and exact mod configuration T11 |
| ESR-020 | Host evidence: text update beyond prior cap, 8192 actual mock lifecycle cycles and 10k synthetic updates | T08/T10: actual lifetime and memory slope beyond 10k changes |
| ESR-021 | Host evidence: repeat relevant fields, source frame recheck, checked reads and source ownership | T04/T09/T10: engine-wide snapshot coherence and overhead; equal-valued ABA not excluded |
| ESR-022 | Host evidence: duplicate set key rejection and healthy sets | T04/T09: live set semantics and transitions |
| ESR-023 | Host evidence: fresh registry identity, extent checks, new overrun second observation | T09/T10: GC/object recycling and actual identity semantics |
| ESR-024 | Host evidence: ready write/rename fault, unchanged retry, pending retry idle and overrun | T09/T10: real filesystem failure and consumer behavior |
| ESR-025 | Host evidence: archived 18-name fixture, relocation, pair swaps and missing SIDs | T04: exact live names for both editions, special rewards |
| ESR-026 | Host evidence: 12s burst plus bounded 3s grace, no cadence renewal on flaps | T02/T10: live load cadence/perf |
| ESR-027 | Host evidence: verified temporary lifecycle, bounded quarantine, init/conversion/set/release gates | T08/T10: UE ownership/SEH, memory slope and throughput |
| ESR-028 | Host evidence: startup state, terminal error, single worker, adapter admission | T01/T11: actual loader lifecycle and late engine init |
| ESR-029 | Host evidence: entry and reflected parameter checks, native call refusal, known profiles | OPEN: actual live ABI, existing Steam/UE4SS detours and compatibility; T01/T06/T08 |
| ESR-030 | Host evidence: staged manager/metadata/anchor traversal, F7 and combined budget admission | T02/T08/T10: actual worst-case wall/frame time, single native call cannot be preempted |
| ESR-031 | Host evidence: actual mount stages, owner/parent/row cleanup, tree completeness, text/geometry lifetime | T08/T10/T11: actual rendering, widget lifecycle and other PDA mods |
| ESR-032 | Host evidence: preservation-only cleaner and verified scratch release; old rows not erased just because new IDs exist | T05: prove migration of customized legacy values, owner decision if mapping unavailable |
| ESR-033 | Host evidence: settings provenance, stale results and same-job rank-query-only ordering | OPEN: owner-approved behavior for missing/unverified MCM, actual defaults/last verified values T05/T06 |
| ESR-034 | Host evidence: adapter/version/export provenance, same format version | T01/T12: actual consumers and exact delivered candidate metadata |
| ESR-035 | BLOCKED: no exact new real-game candidate/matrix in this host environment | T01–T12: real Windows GOG/Steam × ASI/UE4SS |
| ESR-036 | Host evidence: raw mutation/truncation and pinned compressed vectors under configured sanitizers | T07/T09: real supported saves; not arbitrary decoder safety certification |
| ESR-037 | Host evidence: binary/asset/notice inventory and same-toolchain reproducibility | BLOCKED independent security verification and combined-work license review; T12 |
| ESR-038 | Host evidence: escalating failure backoff, queued lease and late completion rejection | T09/T10: live XP cadence under failures |
| ESR-039 | Host evidence: actual sparse-map/progression/export, historical ASI differential, 80 historical Lua and cross-component integration | T03–T08: real full worker/engine path and historic-equivalent runs |
| ESR-040 | Host evidence: x64/imports/exports/markers/assets and reproducible binaries | T12: actual final ZIP/root/loader uniqueness and source/archive hash; Vortex intentionally skipped |
| ESR-041 | Host evidence: missing/invalid core and terminal adapter diagnostics | T01: actual loader errors including failure before DLL entry; Lua require not readiness |
| ESR-042 | Host evidence: unanimous hints, uncertain/retired distinction, controller/serial/pawn and completion checks | OPEN: no proof selected controller is authoritative LocalPlayer; actual live simultaneous old/new controllers T02/T06/T08 |
| ESR-043 | Host evidence: generation tickets, 12000 actual-thread contention rounds and prior untagged repro | T09/T10: actual engine callback concurrency |
| ESR-044 | Host evidence: pending state before discovery failure and export retry | T01/T09: startup without worker/path and actual external consumers; no guaranteed write if inaccessible |
| ESR-045 | Host evidence: cooperative follow-up lease checks and expiry requeue | T09/T10: actual long native calls; no forced cancellation |
| ESR-046 | Host evidence: isolated worker state writer/diagnostics ownership | T09/T10: actual concurrent logging and I/O |
| ESR-047 | Host evidence: frozen UI job snapshot and actual update cases | T08/T09: actual queued XP/UI state under worker progress |
| ESR-048 | Host evidence: bounded SPSC actual-thread test, drop accounting and single disk writer | T09/T10: actual callback logging and wall time |

## Remaining source/evidence work
- The source review here confirms a bounded additional worker transition fix; the normal worker still has multiple external observation intervals and engine calls. Do not equate repeated read checks with atomic lifetime guarantees. Continue source review of transitions and publication without inventing fields or adding unchecked calls.
- Current `load_select_context` and `load_player_ready` reconcile three candidate hints and current pawn backlinks, reject conflicts/uncertainty; their own source comment expressly disclaims LocalPlayer authority. Need grounded exact engine evidence rather than arbitrary selection rules.
- Original Steam Tick rejection and true campaign identity still lack decisive live evidence. MCM fallback policy remains a substantive owner decision; do not silently change XP or gameplay rank mutation semantics.
- Real Windows matrix, original failing setup, 100 reloads/deaths, 2h+ soak, CPU/frame time/private-byte comparison, final ZIP and independent security/license verification remain NOT RUN/BLOCKED as applicable. Maintain audit-only branch and all acceptance gates. Do not produce or distribute a playable candidate merely from host results.
