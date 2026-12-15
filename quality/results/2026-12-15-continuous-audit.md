# ESR continuous audit checkpoint — 2026-12-15 07:06 UTC
**Status: PRE-GAME ACCEPTANCE NOT COMPLETE. NO RUNTIME PACKAGE.**
Tested source/test commit `c5051a33728beac0b3d1664a16e9a6ecfd9c08de`; runtime source unchanged since `0a16a567cc7fb9b5fa35a723f187c64b9d3dbcc2`. Evidence [CI 49484758221](https://github.com/1Hels/ExpSystemRanks/actions/runs/49484758221), job 152336638684, inspected success and logs. Independent audit 151 PASS / 0 FAIL / 0 ERROR (includes historical negative reproductions explicitly labeled by test). Legacy regression and actual old/new replay, sanitizer corpus and ownership gate pass; fresh Windows x64 cross-build of ExpSystemRanksASI.asi, ESRNativeCore.dll, DCRNativeMultiASI.dll. Vortex workflow 49484758232 skipped; no installable artifact requested or approved. Documentation-only checkpoint does not create a new tested runtime.

## Confirmed progress (host only)
| Item | Tested SHA / CI | Evidence |
|---|---|---|
| ESR-042 context consensus | ec1fba4d1561 / 49476878650 | conflict/invalid context refused; same consensus worker and callback |
| ESR-032 legacy migration | cf4e2bcfb6f5 / 49477159386 | unmatched customized settings preserved, only proven identical equivalents eligible for cleanup |
| ESR-046 export isolation | 1437b262f4ac / 49477566824 | state writer independent of log; failed write retries |
| ESR-047 UI snapshot | e9d551e8eef3 / 49478264250 | XP/threshold/generation frozen; locale handoff on completion |
| ESR-048 log ownership | 066b2b5b8c2a / 49478764000 | bounded real pthread producer/consumer, single disk writer; drops counted |
| ESR-010 overdue running | f37e19942956 / 49479316067 | raw-only XP path continues, stale results rejected incl. late completion, no game calls/cancellation |
| ESR-021 coherent reads | 307cbe912147 / 49479798048 | relevant payload/header rechecks and changed-frame cross-source validation |
| ESR-029 entry and parameters | 80ad5df25c68 / 49480427905; 93d2e59378d8 / 49482605392 | executable/signature and checked reflected spans; negative detour/overlap/duplicate/extra tests |
| ESR-031 PDA lifecycle | ccb5e70647fc / 49480842890; 0a16a567cc7f / 49483862012; 7087b85b86cd / 49484006233 | failed cleanup retains identity, stable active views, ambiguous page rejected |
| ESR-030 sliced discovery | 5c7fa5aabc80 / 49481175836; 7b8bc48fe354 / 49483251544 | bounded staged source and metadata passes, no partial publish, reject registry/class/read changes |
| ESR-033 MCM provenance | dbf72c563874 / 49481444747 | stale result rejected; verified rates retained; explicit status and expiry |
| ESR-036 death reader | 71b9b14f5cd3 / 49481813412 | stale result cleared; 154 truncations, 4096 raw mutations, 3 compressed vectors, 96 malformed compressed cases |
| ESR-034 adapter provenance | ff7d23801a38 / 49483381929 | true adapter/version, reject mixed loader, retain format 1 |
| ESR-039 integrated raw analytics | c5051a33728b / 49484758221 | 76 new checks (38 per adapter identity), actual snapmap/stats/frame_recheck/progression/confirm_xp/export; mocked external source/discovery and game memory boundaries |

ESR-039 actual integrated checks: three frames not enough, fourth commits 615 XP (229 core), identity, each listed XP source delta, changed rate, death rebase, eight invalid source modes and eight recoveries per identity. No formula duplication as the unit under test. Expected deltas fixed by test oracle. Historical progression negative preserved in earlier fixture. The first run of newly added fixture `54fb0bcde69b` CI 49484456511 failed at Python syntax (extra parenthesis), no new tests executed; `c5051a33728beac0b3d1664a16e9a6ecfd9c08de` corrects only the harness syntax and full CI passes. Earlier failed harness runs remain in TEST_MATRIX.md.

Baseline invariants: compared actual Git blob hashes at audit baseline 0ae54017c2b0f5265f32f8571d9ccd3a8f77f71e and test commit: identical mcm_policy.inc (5db96579b52a...), rank_policy.inc (5d4461cc78dc...), locale_table.inc (6311b6746145...), death_policy.inc (ecfcd00b552b...), named_catalog.inc (065d0279db2b...). This proves those files unchanged, not runtime equivalence.

## Outstanding pre-game gates (do not relabel all as game-only)
- ESR-004/018/029/042: verified local-player authority (not consensus only); exact supported executable/allocator/virtual-property/dispatcher ABI, known UE4SS detour evidence and recovery; evidence unavailable here for exact failing chain. No unsafe guessed calls.
- ESR-031/012/013/014: remaining offline coverage for full mount and rollback injection after each attachment, geometry/height lifecycle, whole worker/dispatch/UI interaction and stale anchor scans; no claim that isolated cleanup tests cover these.
- ESR-039: actual integrated analytics is now covered, but full cross-version differential corpus, actual MCM/worker/UI integration and transition replay still incomplete. Existing formula/gate tests do not establish end-to-end loader/game behavior.
- ESR-007: inspect shipped MCM Blueprint command behavior and compare old log evidence. ESR-033: owner policy for unverified/no-MCM rank writes not silently altered.
- ESR-030: explicit F7 diagnostic walk still synchronous; bounded automatic slices are an engineering target, not measured latency.
- ESR-037: independent security review and distribution license verification pending; bounded compressed mutation corpus is not upstream decoder fuzz-safety or malware certification.

## Requires actual game / original configuration
GOG/Steam × ASI/UE4SS exact binary matrix; actual engine/GC/FText lifetime, save transfer/new/death/reload, UI mount/update and real MCM migration, original failures, benchmark P50/P95/P99 and memory growth with long session, GPU fault causality. No game acceptance inferred from host mocks. No closure without recorded game evidence or explicitly approved waiver.

Battle Test 1 remains withdrawn. Do not prepare or distribute another runtime candidate while pre-game gates remain open. No stable branch changes. Next focus: whole lifecycle UI/dispatcher and differential coverage, then evidence-based native authority/ABI and independent security/license gates.
