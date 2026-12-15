# Callback lease and concurrency audit — 2026-12-15

Audit branch only. No playable candidate.


## 2026-12-15 callback lease and concurrency — exact host results
- 1897e4a80b4d774ea120a0cdc85946f1e27b2705 CI 49532626981/job 152500608348 FAILURE at same unused `expected` array as 49532359879; later legacy MCM tests not reached. Independent 382/0/0 and all other gates passed, core SHA256 083f56c6c59f50b50ddf3dd10ed18af3a51c81fa3800dccafee0c46de7072a90. Prior test-only correction retained.
- 07fc119538868eb069efa8f8668d2cf5b565aec3 CI 49532703845/job 152500879783 full SUCCESS: actual late completion backoff and MCM live lease prior/current negatives reproduced, 2/4/8/16/16s, timely reset, verified reverse rollback, healthy controls PASS; independent 382/0/0, all other host gates PASS. Core unchanged from 1897e4a80b4d. Vortex skipped.
- 7094c10f8bd3bf2591a1361885b73c4a9980b964 CI 49532815447/job 152501269549 full SUCCESS: actual overrun pending retry baseline negative/current PASS, 1800 attempts/36000 polls, recovery and no cancellation; ownership gate PASS, independent 382/0/0 and other gates PASS. Core SHA256 7d157ec24662eb39e910ab3919ab90f093046195008938c420376901f302cbb3. Vortex skipped.
- 2cc493727b2fa8e9dad6a4f2415d330c3e93aa77 CI 49533063284/job 152502140145 full SUCCESS: actual PDA lease baseline and corrected creation/attach/cleanup/optional layout replay PASS, ownership and independent 382/0/0 and other host gates PASS. Core SHA256 e1c11c97cb3f3096699a6d542106b4325a4012c7988423469667efaec2dd63e5. Vortex skipped.
- ESR-043/010 0da86f2f5577f34230fd100299fe83727f925184 CI 49533431171/job 152503411886 full SUCCESS: 1000 historical untagged CAS real-thread replacement negatives, 12000 current rounds, exact production ticket helpers, stale/cancel/claim and payload assertions PASS. All previous replays, independent 382/0/0, 80 historical Lua, MCM, strict sanitizers, ownership/static/x64/reproducibility PASS. Core SHA256 e1c11c97cb3f3096699a6d542106b4325a4012c7988423469667efaec2dd63e5 (same runtime as 2cc493727b2f). Vortex skipped. No game acceptance.


Selected last CI log:
```
2026-12-15T11:51:42.2687629Z BASELINE NEGATIVE REPRO: 1000 real-thread stale-generation races admit a newer job under untagged CAS
2026-12-15T11:51:42.5465258Z PASS real-thread ticket contention: 12000 rounds, 4000 stale generations rejected, 6068 current claims, 1932 cancellation wins; one owner per job
2026-12-15T11:51:43.1360803Z BASELINE NEGATIVE REPRO: every late rejected callback resets dispatch backoff
2026-12-15T11:51:43.2464291Z PASS actual late completion backoff: 2/4/8/16/16 seconds; timely completion restores normal retry
2026-12-15T11:51:47.3125119Z BASELINE NEGATIVE REPRO: running overrun never retries failed pending export while samples remain pending
2026-12-15T11:51:47.4388491Z PASS actual overrun pending publication retry: bounded 1800/36000 polls, recovery, no ready overwrite or callback cancellation
2026-12-15T11:51:53.3205966Z BASELINE NEGATIVE REPRO: PDA mount and optional work continue after expired lease
2026-12-15T11:51:53.4838639Z PASS actual PDA lease boundaries: stop new mount after expiry, cleanup attached row, preserve successful mount and defer optional layout
2026-12-15T11:52:04.1109225Z BASELINE NEGATIVE REPRO: MCM live copies continue after expired lease during preparation or mutation
2026-12-15T11:52:04.3282263Z PASS actual MCM lease boundary: no new live mutation after expiry, verified reverse rollback remains allowed, healthy transaction preserved
2026-12-15T11:52:15.6149217Z AUDIT SUMMARY {'PASS': 382, 'FAIL': 0, 'ERROR': 0}
2026-12-15T11:52:15.6599711Z PASS historical Lua case inventory: 80 cases; omission/replacement/duplicate/empty rejected
2026-12-15T11:52:24.2692669Z OWNERSHIP GATE PASS: no unreviewed mutable/escaped intersection, no indirect worker calls
2026-12-15T11:52:32.2506573Z STATIC_ANALYSIS probe.c: exit=0 findings=0
2026-12-15T11:52:33.0522508Z STATIC_ANALYSIS death_reader.c: exit=0 findings=0
2026-12-15T11:52:33.0706817Z STATIC_ANALYSIS asi_loader.c: exit=0 findings=0
2026-12-15T11:52:33.0883105Z STATIC_ANALYSIS ue4ss_loader.c: exit=0 findings=0
2026-12-15T11:52:44.6649217Z BINARY_SHA256 ESRNativeCore.dll e1c11c97cb3f3096699a6d542106b4325a4012c7988423469667efaec2dd63e5 e1c11c97cb3f3096699a6d542106b4325a4012c7988423469667efaec2dd63e5
2026-12-15T11:52:44.6652507Z PASS same-toolchain clean rebuild byte identity (no runtime package)
```

## Progress and boundaries
- Stage 4 of 7, 3/7 completed reporting milestones = 43%, not measured remaining labor or forecast. Four runtime corrections and one new real-thread test. All failed attempts retained, no automatic packaging.
- The worker overrun path remains constrained by actual Clang AST ownership gate: no unreviewed mutable/escaped intersection, no indirect worker engine calls; worker/game logger has existing threaded SPSC stress. New pthread test exercises production ticket primitives under controlled contention, not actual Windows Tick, TSan or full Unreal thread scheduling.
- MCM new-write lease failure triggers existing conservative cleanup failure latch even if no live copy was attempted. Verified rollback/scratch release not blocked by deadline. No automatic legacy value conversion. PDA gate at major operation boundaries; an already-running native call and internal subcalls are not preempted. Extra validation can add delay; measure against baseline. No claim stuck game-thread callback can be forcibly recovered safely.
- Same Git blobs: mcm_policy.inc, rank_policy.inc, named_catalog.inc, locale_table.inc, death_policy.inc, xp_gate.inc, game_profiles.h, dispatch_ticket.h. main still a64bac90461d985611da8c98804426ce4a45ca04.
- ESR-004 original failing Steam dispatch, ESR-018 actual ownership/exception recovery, ESR-042 local-player and live campaign authority, ESR-033 owner decision on optional MCM fallback, ESR-010 genuinely stuck callback/engine ownership and remaining offline architecture remain open. No speculative ABI or forced thread termination.
- Real Windows GOG/Steam ASI/UE4SS, original failed installation, 100 reloads/deaths, 2h+ soak, comparative frame times/memory/log/object growth remain unexecuted. Independent security and combined-work license gates unresolved.
- Next: final boundary review of language/FString lifecycle, MCM scratch and actual callback result publication; consolidate remaining pre-game coverage and evidence gaps against T01–T12. HIGH reasoning; no playable package or Battle Test 1 recommendation.
