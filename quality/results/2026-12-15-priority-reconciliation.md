# ESR priority reconciliation — 2026-12-15

Owner requested return to the original ESR acceptance priorities after the decoder review. This is an evidence/closure navigation table, not a replacement for DEFECT_REGISTER.md or TEST_MATRIX.md. All 57 durable IDs are included; none is newly CLOSED based on host evidence. No new runtime source change in this batch.

## Verified progression and startup results
- 7c5abbe087a1ea8daa3dc935c2c8100474e57149, CI 49572864441/job 152642835696 SUCCESS: 523/0/0 independent cases. Actual pinned historical ASI 2.4 and shared 2.6 progression vs current 2.6.1; 39 reward settings and seven thresholds individually varied, restore with four-sample rebase; death penalty covered separately. Cooked Blueprint/real UE behavior not executed.
- cd65cf523e4113c2a4aecddc0a9cdff86d127add, CI 49573821926/job 152646265400 SUCCESS: 533/0/0. Historical 2.6 analytics probe reports two coherent pairs in synthetic raw statistics; current known reference uses no ambiguity scan. Both tested raw paths commit 717 XP from the correct reference, add 3 XP for next kill, reject mismatching reference and recover. Original failing live Steam configuration remains unverified.
- 46394b0938bfaa14425e0b0c39022384c4524ccc, CI 49574775673/job 152649709196 SUCCESS: 533/0/0 and additional legacy integrated worker replay, actual cold XP startup without dispatcher or MCM, four samples then subsequent gain 6000→6060, explicit unverified defaults, no native jobs. Additional screening 49574775449 both jobs SUCCESS: Cppcheck eight units zero findings, ClamAV four binaries zero detections, positive controls. Reproducible binaries identical to a9f4299; no gameplay changes.
- 06c59523297963d60cae46d21f9d9fbd4f05799c adds real sparse-map new game replay: genuinely empty kill map, 0/1/2/6/10 kills, same-context transient empty frame, recovery and new-context zero, two adapter identities. 20 new independent cases (expected inventory 553). CI 49575192334/job 152651181574 pending at this checkpoint; do not count as PASS before logs. Test-only change.
- Decoder work bounded at verified historical corpus a9f4299 (report 2026-12-15-decoder-historical-corpus.md). Do not extend unrelated upstream audits without concrete ESR failure, regression or mandatory acceptance gap.

## All 57 IDs
| ID | Verified evidence / status | Outstanding closure gate |
|---|---|---|
| ESR-001 | Host: delayed startup, recovery, staged discovery; actual worker cold XP path without dispatcher or MCM (46394b0) | T01/T02/T11: actual game initialization, original configuration |
| ESR-002 | Host: actual historical 2.6 ambiguous scan vs current known reference (cd65cf5), matching and mismatching raw stats, correct subsequent gains and recovery | T03/T11: exact live Steam configuration and both platform layouts; first kills in game; new empty-map host replay CI pending at this checkpoint |
| ESR-003 | Host evidence: source rejection, missing source mask and recovery | T04/T09/T11: complete original user log, every live source delta and recovery |
| ESR-004 | OPEN P0: native call admission refuses unverified dispatch. Cold raw XP continues without dispatcher (46394b0); not a fix for original missing UI/rank/MCM. | T01/T06/T11: verified original live executable/chain and configuration; no speculative bypass |
| ESR-005 | Host: complete and absent MCM, staged discovery; actual cold XP remains available with explicit unverified defaults (46394b0). | T05/T11: actual cooked Blueprint/manager, late arrival on both adapters/platforms |
| ESR-006 | Host: whole-batch threshold validation and all seven configurable threshold differential checks across historical ASI and current (7c5abbe). | T05: actual user thresholds and old settings migration |
| ESR-007 | Host evidence: historical MCM authoring/cooked asset inventory and graph; does not execute shipped BP | T05/T11: actual legacy command behavior, no unsupported Lua compatibility assumption |
| ESR-008 | Host evidence: failed restore quarantine and XP worker continuation; integrated restore-conflict and protection quarantine preserves worker XP | T09/T10: real dispatcher conflict/recovery |
| ESR-009 | Host evidence: prior/current publish ordering, cancellation, late callbacks; actual admission and completion in worker loop, actual rank_tick boundary replay | T09/T10: actual concurrent engine callbacks |
| ESR-010 | Host evidence: raw overrun worker continues with frozen bindings/rates; completion and source checks, ownership and SPSC queue; this report adds post-death source check; actual worker/overrun/dispatch integration, running owner and late completion checked | OPEN: live concurrent engine, hung worker-native call, no recovery of a genuinely hung engine; T09/T10 |
| ESR-011 | Host: recovery pacing, staged scans, bounded fast mode; known reference no longer requires ambiguous candidate scan (cd65cf5). | T02/T10/T11: real comparative startup/reload latency |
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
| ESR-033 | Host: settings provenance, stale results, MCM→XP→rank/UI generation and cold no-MCM fallback. | OPEN owner decision: fallback defaults/last verified and rank mutation policy; actual MCM (T05/T06). Do not change gameplay semantics without approval. |
| ESR-034 | Host evidence: adapter/version/export provenance, same format version | T01/T12: actual consumers and exact delivered candidate metadata |
| ESR-035 | BLOCKED: no exact new real-game candidate/matrix in this host environment | T01–T12: real Windows GOG/Steam × ASI/UE4SS |
| ESR-036 | Host: parser/bridge sanitizers, 12 historical ordinary streams with decoded hashes and 96 existing malformed cases in each mode; read-only behavior. | T07/T09: actual saves and campaign binding. Limited decoder alignment exception; not universal safety proof. |
| ESR-037 | Host: x64 reproducibility, notices, Clang, Cppcheck 8 units and ClamAV four exact binaries, controls. | BLOCKED independent expert review and original/combined-work distribution permission T12; automated scans not certification. |
| ESR-038 | Host evidence: escalating failure backoff, queued lease and late completion rejection; actual integrated cancellation/requeue and late completion backoff | T09/T10: live XP cadence under failures |
| ESR-039 | Host: actual raw stats, worker/MCM/progression/dispatch replay; historical Lua; three-version actual ASI/shared progression differential, every 39 reward and 7 threshold mutation and restoration (7c5abbe). | T03–T08/T11: complete actual game paths, historical-equivalent configuration; no claim all UE4SS historical behavior identical. |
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
| ESR-050 | Host: exact historical/current bounded bootstrap diagnostic read, ASan, Cppcheck | T01/T09/T12: actual adapter error paths; no live crash established |
| ESR-051 | Host: original/current icon path bound under ASan | T08/T09: actual icon path/owner/mount; production buffer had spare capacity |
| ESR-052 | Host: corrected latent gamma helper and scalar UBSan control | T07/T09: actual save compatibility; no compiled source calls found |
| ESR-053 | Host: defined mask arithmetic and scalar controls, full historical corpus | T07/T09: actual save compatibility |
| ESR-054 | Host: initialized TANS member and equivalent arithmetic, historical corpus | T07/T09: actual save compatibility |
| ESR-055 | Host: ordinary pinned healthy corpus now passes strict arithmetic UBSan | T07/T09: actual saves; no real-game crash established |
| ESR-056 | Host: ordinary Bitknit vector now passes strict arithmetic UBSan | T07/T09: actual saves; no real-game crash established |
| ESR-057 | Host: ordinary Leviathan vector now passes strict arithmetic UBSan; historical byte identity | T07/T09: actual saves; no real-game crash established |

## Prioritized remaining work and external dependencies
1. P0 ESR-004 original Steam dispatcher failure: distinguish raw XP availability (host-confirmed) from real native UI/MCM/rank recovery (not established). Obtain original failing version/log and trusted live profile/chain evidence. Existing known-profile guards retained. No speculative engine calls.
2. ESR-042 and ESR-015/016: authoritative local-player and live campaign identity need exact engine metadata/observations; three agreeing hints and selected save identity are not proof. Preserve current fail-safe behavior. Use real load/new campaign/death/rollback cases, no guessed identity.
3. ESR-032/033: legacy values preserved, not silently mapped; resolve missing/unverified MCM fallback policy with owner. Current default/last-verified behavior preserved; alternative rank-write restriction requires explicit decision.
4. ESR-019: original dump and controlled GPU/driver/mod A/B needed, no causal claim. ESR-010/018/027/029/049: real UE/Windows concurrency, ownership, protection/ABI and timing evidence needed.
5. T01–T12 real four-combination matrix and original configuration, 100 reloads/deaths, 2h+ soak and equal-conditions performance comparisons. Prepare concrete scripts/checklists for game measurements, not artificial pass counts. Do not confuse game validation produced by a test build with prerequisites for private test packaging.
6. ESR-037 independent expert security review and distribution/combined-work license authorization; automated screens not equivalent. ESR-040 exact Vortex ZIP only when pregame gates and applicable permissions satisfied. No public release without actual game validation and owner approval.

Current stage 4/7 (3 completed; 43% of stage count, not work/time estimate). Last fully verified test revision 46394b0; current new test commit pending. No build distributed, no main change. Next: inspect 49575192334; if failure, diagnose and correct without reducing coverage. Then focus on actual outstanding P0/P1 dependencies and practical test preparation, not redundant synthetic scope.
