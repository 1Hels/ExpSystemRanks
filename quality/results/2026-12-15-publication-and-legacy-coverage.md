# Result publication, FText admission continuity and legacy execution coverage

Audit-only branch. Exact tested SHA e15f570876a7a253ab6edeb8662d45e7c3ee8be6. No playable candidate.


## 2026-12-15 result publication and legacy coverage — exact host results
- fc9ffb1224173a9c5ae7d70b8286c01d945fccf5 CI 49536527109/job 152514166603 full SUCCESS: actual FText setter old/new boundary, 8192 healthy cycles, reject stale target, verified release or quarantine and recovery; all existing host gates PASS. Core SHA256 8f0af4c35e818de6bf666b3a0b65cf17b37f9905cd8eccdc2818ebdfff7f9020. Vortex skipped.
- 7c8ded283e616187a69e0d45d88cd1c8cd5c336f CI 49536707981/job 152514813559 FAILURE: actual completion publication regressions passed, independent 382/0/0 and other host gates passed, one Clang dead-store warning in dispatch.inc:328 rejected. Core SHA256 02b2d73d1293ceea94241352a8f071c2e03e422d50e54113ad041ec2e98d74ad. No acceptance.
- 0334f9472957b5875e8fd711ee95008fa6ad180d CI 49536945606/job 152515625882 FAILURE: actual pre-conversion FText old/new replay passed, all regressions and independent gates passed except same static dead store inherited from parent. Core SHA256 cca01fe90a7ca9b72e721c659f5913efc4b7df903745a7c732b368cee6a8747f. No acceptance.
- 8b70d212eb4de7e04bf41187f4765849ca1f8761 CI 49537168051/job 152516405654 full SUCCESS: final rank/general context order (including loss during second rank check), all prior/new regressions and independent 382/0/0, 80 Lua, MCM, strict sanitizers, ownership, zero static findings, x64/reproducibility PASS. Core SHA256 a942356041abb70eff00a3c75ae33426127d7954d2c24d3faa01ab89000708b0. Vortex skipped.
- e15f570876a7a253ab6edeb8662d45e7c3ee8be6 CI 49537436905/job 152517362730 full SUCCESS: exact 99 top-level legacy invocations observed; omission/replacement/duplicate/empty negative controls rejected. All old/new replays, independent 382/0/0, 80 historical Lua, MCM, strict sanitizers, ownership/static/x64/reproducibility PASS. Core SHA256 a942356041abb70eff00a3c75ae33426127d7954d2c24d3faa01ab89000708b0 (same runtime as 8b70d212eb4d). No runtime distribution.


Selected last CI log:
```
2026-12-15T12:14:27.4873985Z BASELINE NEGATIVE REPRO: context/rank lost during UI or MCM reporting still publishes completed result
2026-12-15T12:14:27.7343618Z PASS actual completion publication boundaries: context loss before MCM or after report holds XP, rank-only loss isolated, healthy ready export
2026-12-15T12:14:42.1916990Z BASELINE NEGATIVE REPRO: converted FText writes to rejected target and cannot distinguish setter admission from release
2026-12-15T12:14:42.4435265Z PASS actual FText setter boundary: 8192 healthy cycles, reject stale target, verified release or quarantine independently, recover
2026-12-15T12:14:42.6836106Z BASELINE NEGATIVE REPRO: initialized text begins conversion after the lease becomes unavailable
2026-12-15T12:14:42.9188831Z PASS actual FText pre-conversion boundary: defer conversion after init, verified release, healthy retry
2026-12-15T12:15:10.5478443Z PASS legacy execution inventory: 99 reviewed top-level test invocations; omitted, replaced, duplicated and empty streams rejected
2026-12-15T12:15:19.8710585Z AUDIT SUMMARY {'PASS': 382, 'FAIL': 0, 'ERROR': 0}
2026-12-15T12:15:19.9336370Z PASS historical Lua case inventory: 80 cases; omission/replacement/duplicate/empty rejected
2026-12-15T12:15:32.7033830Z OWNERSHIP GATE PASS: no unreviewed mutable/escaped intersection, no indirect worker calls
2026-12-15T12:15:45.2711046Z STATIC_ANALYSIS probe.c: exit=0 findings=0
2026-12-15T12:15:46.4819084Z STATIC_ANALYSIS death_reader.c: exit=0 findings=0
2026-12-15T12:15:46.5116682Z STATIC_ANALYSIS asi_loader.c: exit=0 findings=0
2026-12-15T12:15:46.5442633Z STATIC_ANALYSIS ue4ss_loader.c: exit=0 findings=0
2026-12-15T12:16:02.2850221Z BINARY_SHA256 ESRNativeCore.dll a942356041abb70eff00a3c75ae33426127d7954d2c24d3faa01ab89000708b0 a942356041abb70eff00a3c75ae33426127d7954d2c24d3faa01ab89000708b0
2026-12-15T12:16:02.2853937Z PASS same-toolchain clean rebuild byte identity (no runtime package)
```

## Boundaries and remaining work
- Stage 4 of 7; 3/7 milestones completed (43%, not measured remaining labor). Three source correction groups plus one test-only execution inventory gate. All two failed full CI attempts preserved.
- FText repeats existing lifetime/lease checks after initialization and conversion, separately validates original converter before destruction. Actual helper and ui_set replays test synthetic boundaries, not true engine memory/ABI. Added checks may increase cost; no performance claim.
- Completion rejects results if context lost before MCM publication; if lost after settings already applied, invalidate provenance and hold XP without reverting configured rates. Recheck general context after rank validation, diagnostic after publication. UI already processed cannot be atomically rolled back, next discovery reconciles; no guarantee after last observation or during file publication.
- 99 legacy top-level invocations are not 99 individual assertions, not additive to 382 independent / 80 Lua cases. Actual script exit and invocation multiset verified; optional compressed corpus still separately mandatory.
- Confirmed unchanged Git blobs against 89380c915482: mcm_policy.inc, rank_policy.inc, named_catalog.inc, locale_table.inc, death_policy.inc, xp_gate.inc, game_profiles.h, dispatch_ticket.h, text_storage.inc. Main still a64bac90461d985611da8c98804426ce4a45ca04.
- T06/T08/T09 crosswalk updated by this report: specified completion and setter boundaries now HOST-PASS, not GAME-PASS. Remaining offline review: source-level coverage of worker transitions, outstanding proof of authoritative LocalPlayer and live campaign identity, original Steam detour, owner-approved settings fallback policy, actual engine lifetime evidence. Do not invent signatures or claim all source gaps closed. Independent security and combined-work license unresolved. Real Windows matrix, original failing configuration, 100 reloads/deaths, 2h+ soak and comparative performance not run.
- Next: consolidate remaining source-level gaps into explicit closure/blocker decisions against all durable ESR IDs, review worker transition/publication and MCM source verification where actual evidence permits. HIGH reasoning. No playable candidate.
