# Ordinary worker orchestration — 2026-12-15

Audit branch. Stage 4/7; three completed stages (43%, milestone fraction, not effort estimate). Last full green tested SHA: 140c70f5dbcf8074a974ebc15c77c4d07fd54c32.


## 2026-12-15 ordinary worker boundary and orchestration integration — exact host evidence
- ESR-016/033/042: the ordinary worker reused an earlier context observation after recovery, metadata/MCM polling and death-reader work. Parent 8375654b1854062fa8764f6b8d749581725b8afa: exact old tail accepts subsequent stats or dispatch in seven injected boundary loss cases. Candidate rechecks context before metadata, after metadata and MCM, after death reader, before UI and before dispatch. Invalid observation invokes existing worker_context_unavailable and suppresses further dependent work in that iteration. Existing schedule, XP arithmetic, rank policy, MCM rates and UI design unchanged. No new layout assumption. Extra observations may cost time; T10 real performance remains mandatory.
- 8ac8ae1172f8bfbeb3b1929f70cc9337c1e06e78 CI 49549400753/job 152559244565 full SUCCESS: actual prior/current worker tail replay, seven boundary faults and healthy path PASS; existing 99 reviewed invocations, independent 382/0/0, 80 historical Lua, MCM, sanitizer corpus, ownership/static, x64/reproducibility PASS. Core SHA256 2b6bf54a296654e5620f3bb995eab0c29142ae218cb5aba3749186475ec83390. Vortex 49549400802 skipped.
- ESR-039/010/038/026: c0850fb5cf051536135a44ff7138f306423bb3d1 adds complete actual worker_body replay with finite mock lifetime and actual load/recovery/recalc policies. First CI 49549745754/job 152560458421 FAILURE: missing PERF_SCAN in test enum, compilation stops before new complete-loop assertions. 48803666575782ce24d1da66dff7cda88d634c77 corrects timing expectation by source review (recover at 500ms floor, two total samples, not one); CI 49549806761/job 152560674801 FAILURE at same inherited missing PERF_SCAN. Both other gates PASS and same core hash as 8ac8ae1172f8. Do not count unexecuted tests as passed. b1cf9fe9086440595741ccfd057d959587f37334 adds missing test enum only; CI 49550097278/job 152561708033 full SUCCESS: complete actual worker_body startup failure, idle, queued/in-flight, quarantine, simulated dispatcher handoff, context recovery; all old and independent gates PASS. Core unchanged.
- 140c70f5dbcf8074a974ebc15c77c4d07fd54c32 (test-only) integrates actual worker_overrun_sample in complete worker replay, includes actual ticket phase helper, deadline, queued/running, simulated transition to quarantine and same load schedule, and 12-attempt MCM recalc ceiling. Local focused manual transfer of actual load/recalc functions compiled/run under ASan+UBSan: healthy initial sample at 10000, 12 rapid attempts from 10400 to 13700 at 300ms, next at 15700; no local full checkout claim. CI 49550436046/job 152562940027 full SUCCESS: actual worker_body plus overrun orchestration, all 99 invocations, 382/0/0 independent, 80 Lua, MCM asset inventory, strict corpus sanitizers, ownership gate, 0 static findings in four units, Windows x64 cross-build and four reproducible binaries. Same core 2b6bf54a296654e5620f3bb995eab0c29142ae218cb5aba3749186475ec83390. Vortex 49550436100 skipped.
- Host integration has a simulated clock, external source reads, startup, MCM mutation and dispatcher completion boundaries. Actual dispatch_poll, progression and native UI have separate replays; full combined worker/actual dispatcher/native UE integration and engine lifetime not proved. Existing private old logs again located in accessible project material: missing/ambiguous Tick and unverified chain are distinct historical failure observations, not proof of actual live chain or safe compatibility. No raw logs, addresses or private identifiers copied to public repo. Current repository default-branch searches for LocalPlayer/GetOwningLocalPlayer/GetPlayerController/CampaignId returned no results; recursive audit tree has no SDK dump file found by name. This is limited search evidence, not proof such data do not exist. ESR-004/015/042 remain open. No package.


## Exact final CI excerpts
[Run 49550436046](https://github.com/1Hels/ExpSystemRanks/actions/runs/49550436046), job 152562940027:
```
2026-12-15T13:25:11.7690253Z PASS actual ordinary worker tail: seven context loss boundaries, healthy path and paced sampling
2026-12-15T13:25:12.0788756Z PASS actual worker_body and overrun orchestration: startup, idle, queued/running, quarantine transition, context recovery and MCM retry ceiling
2026-12-15T13:25:49.1964950Z PASS legacy execution inventory: 99 reviewed top-level test invocations; omitted, replaced, duplicated and empty streams rejected
2026-12-15T13:25:57.9992533Z AUDIT SUMMARY {'PASS': 382, 'FAIL': 0, 'ERROR': 0}
2026-12-15T13:25:58.0643379Z PASS historical Lua case inventory: 80 cases; omission/replacement/duplicate/empty rejected
2026-12-15T13:26:11.5057653Z OWNERSHIP GATE PASS: no unreviewed mutable/escaped intersection, no indirect worker calls
2026-12-15T13:26:24.6304406Z STATIC_ANALYSIS probe.c: exit=0 findings=0
2026-12-15T13:26:25.9369090Z STATIC_ANALYSIS death_reader.c: exit=0 findings=0
2026-12-15T13:26:25.9646119Z STATIC_ANALYSIS asi_loader.c: exit=0 findings=0
2026-12-15T13:26:25.9943376Z STATIC_ANALYSIS ue4ss_loader.c: exit=0 findings=0
2026-12-15T13:26:42.3051904Z PASS same-toolchain clean rebuild byte identity (no runtime package)
```
Reproducible SHA256:
- ExpSystemRanksASI.asi 9164c6b1e4e27fdc693b75dd85bfbf129e6cbb1eff0c7dbd04005cd7b1e25989
- ESRNativeCore.dll 2b6bf54a296654e5620f3bb995eab0c29142ae218cb5aba3749186475ec83390
- DCRNativeMultiASI.dll 43dfe2ea34a2fec191d5b0d8503d43cc5779cfe2b3ea00e68af05667d539441c
- ESRBootstrap.dll ae2cf3e9fc365778b6fed3caecebaa222eb8462d707d9fe732368d8615a44586

## Remaining gates and checkpoint
- Host orchestration sub-block: PASS for the bounded scenarios above. All 48 defect IDs remain tracked; no blanket CLOSED or GAME-PASS claim.
- Next offline focus: integrate actual dispatch completion/cancellation with worker orchestration and verify the boundary between completed job, pending XP publication, MCM generation and next dispatch. Avoid more speculative lifetime checks without an explicit failing scenario. Actual engine context, LocalPlayer authority and live campaign identity are external evidence gaps.
- Original Steam detour still not established from existing logs; do not broaden native admission. Owner-approved MCM fallback policy, actual UE lifetimes, independent security review and combined-work license permission remain outstanding. GOG/Steam × ASI/UE4SS, original failed configuration, 100 reloads/deaths, 2h+ soak, comparative CPU/frame time/private-byte growth and final ZIP remain not run. No playable candidate. Stable branch unchanged.
- Recommended reasoning level high. Resume from HEAD of dev/2.6.1-quality-audit with AGENTS.md and this report. All pre-game gates remain mandatory.
