# Worker context continuity and pending MCM publication — 2026-12-15

Stage 4/7; three completed stages (43%, milestone fraction, not work estimate). Audit only. Last exact full green runtime SHA: 4e2ecc2ad9284c5d85f2e51be6572cdb59354c01. No game-tested candidate.


## 2026-12-15 worker context continuity and pending MCM publication — exact evidence
- ESR-010/016/042: observed context loss between due samples in worker_overrun_sample was ignored, preserving ready state or partial confirmation. Preserve the sample cadence; invalidate the state and partial confirmation on an observed interruption even when no sample is due. Exact prior/current replay, healthy recovery and repeated unavailable poll controls. No new native entry or rate changes.
- a945f17f6df8a6b2da658014d8c4608d5074a3af CI 49546640374/job 152549548163 FAILURE: baseline reproduced; candidate expected immediate recovery sampling at t=8500, contrary to existing scheduler (next=9000). Locally transferred exact load_interval/load_due replay under ASan/UBSan verified 8100/8200/8500 not due, 9000 due. Other host gates passed, including independent 382/0/0 and reproducible x64 core 8e9ca2c49841e481b8ffc9ca3c2d9765a3823722e248cbabcffede952ed398b7. Legacy suite aborted; do not claim omitted tests passed.
- d27e348b41cf29997c151cf6cde6a274584614b0 CI 49546746328/job 152549909392 full SUCCESS after test-only timing correction; exact baseline negative and corrected context/partial-confirmation replay PASS; all 99 legacy invocations, independent 382/0/0, 80 historical Lua, MCM, strict sanitizers, ownership, zero static findings, x64/reproducibility PASS. Same core hash as a945f17f6df8. Vortex skipped.
- ESR-024/033: pending_export_retry previously treated xp_have&&!hold as ready even during uncommitted MCM settings generation. 4c18805a159ee4701b2e719b2983ecc21879c2bd CI 49546982727/job 152550719447 full SUCCESS: actual prior/current helper replay demonstrates failed pending write ignored before and paced retry/recovery after; all legacy, independent 382/0/0, Lua, MCM, corpus, ownership, static, x64/reproducibility gates PASS. Core 432e345a6552699716ba44539f34ab9a938f8d91873e9e44eb31183932e06afe. Vortex skipped. No change to rates or XP confirmation policy.
- ESR-016/033/042: ordinary worker can observe unavailable context immediately after earlier successful selection (including after staged metadata), without invalidating existing XP/partial confirmation. b34566adc1831bdfa0339d7793defeafa1109f1d adds worker_context_unavailable to both observation boundaries; invalidates rank, settings provenance, death binding and prior confirmation, preserves paced pending writes and avoids repeated hold. Exact initial old/new block and helper replay, post-discovery admission via existing F7 test. Local manually transferred focused C replay ASan/UBSan baseline negative and corrected PASS.
- b34566adc1831bdfa0339d7793defeafa1109f1d CI 49547300693/job 152551842256 FAILURE and 81381401b5cfd385975ed11f403e0c46b4123964 CI 49547532576/job 152552664589 FAILURE: test_log_path startup-only extraction captured new unrelated context helper, 10 undeclared identifiers/functions; earlier startup baseline negative reproduced, subsequent legacy invocations not reached. Other host gates PASS (382/0/0, x64, ownership/static and reproducibility). 81381401b5cf proactively supplied missing context boundary stub in metadata-admission test after source review; it did not solve the earlier test_log_path error. 4e2ecc2ad9284c5d85f2e51be6572cdb59354c01 narrows startup-only extraction, retaining old/new startup assertions. No runtime edits in either test-only correction.
- 4e2ecc2ad9284c5d85f2e51be6572cdb59354c01 CI 49547704989/job 152553270587 full SUCCESS: all three new baseline negatives and candidate controls PASS; 99 legacy top-level invocations, independent 382/0/0, 80 historical Lua, MCM assets and command inventory, strict sanitizer corpus, ownership gate, 0 static findings in four units, Windows x64 cross-build and four reproducible binaries. Core 6fc1ba073cc2dd5ce60e4bb69780bbd638f78aa7e5631a6ccc85d977c1406259 (same runtime as b34566adc183 and 81381401b5cf). Vortex 49547705005 skipped. No game acceptance.
- Re-reviewed actual ready/pending state writer call sites: ordinary XP commit, dispatcher completion, startup, MCM change, hold/retry. These are bounded observations, not engine-wide atomicity. No gameplay or UI design changes. Independent security scan context not available in this host; license notices/GPL present, combined-work permission not established. Continue remaining ordinary-worker boundary and integration coverage before any battle candidate. See quality/results/2026-12-15-worker-context-continuity.md.


## Exact final CI excerpts
[Run 49547704989](https://github.com/1Hels/ExpSystemRanks/actions/runs/49547704989), job 152553270587:
```
2026-12-15T13:11:16.2752906Z BASELINE NEGATIVE REPRO: failed MCM pending write not retried until XP recalculates
2026-12-15T13:11:16.3890402Z PASS actual pending export retry for uncommitted settings generation, bounded retry and ready recovery
2026-12-15T13:11:16.4984066Z BASELINE NEGATIVE REPRO: ordinary worker ignores failed readiness observation after earlier selection
2026-12-15T13:11:16.6145195Z PASS actual ordinary worker context invalidation: ready rank/XP and partial confirmation, no repeated hold
2026-12-15T13:11:18.0874164Z BASELINE NEGATIVE REPRO: inter-sample context loss preserves ready XP or partial confirmation
2026-12-15T13:11:18.2263927Z PASS actual overrun inter-sample context loss invalidates publication and partial confirmation, paced recovery
2026-12-15T13:11:43.9550742Z PASS legacy execution inventory: 99 reviewed top-level test invocations; omitted, replaced, duplicated and empty streams rejected
2026-12-15T13:11:50.1133387Z AUDIT SUMMARY {'PASS': 382, 'FAIL': 0, 'ERROR': 0}
2026-12-15T13:11:50.1600360Z PASS historical Lua case inventory: 80 cases; omission/replacement/duplicate/empty rejected
2026-12-15T13:11:59.0825896Z OWNERSHIP GATE PASS: no unreviewed mutable/escaped intersection, no indirect worker calls
2026-12-15T13:12:07.8093162Z STATIC_ANALYSIS probe.c: exit=0 findings=0
2026-12-15T13:12:08.6484865Z STATIC_ANALYSIS death_reader.c: exit=0 findings=0
2026-12-15T13:12:08.6690433Z STATIC_ANALYSIS asi_loader.c: exit=0 findings=0
2026-12-15T13:12:08.6903187Z STATIC_ANALYSIS ue4ss_loader.c: exit=0 findings=0
2026-12-15T13:12:20.9553642Z PASS same-toolchain clean rebuild byte identity (no runtime package)
```
Exact reproducible SHA256:
- ExpSystemRanksASI.asi 9164c6b1e4e27fdc693b75dd85bfbf129e6cbb1eff0c7dbd04005cd7b1e25989
- ESRNativeCore.dll 6fc1ba073cc2dd5ce60e4bb69780bbd638f78aa7e5631a6ccc85d977c1406259
- DCRNativeMultiASI.dll 43dfe2ea34a2fec191d5b0d8503d43cc5779cfe2b3ea00e68af05667d539441c
- ESRBootstrap.dll ae2cf3e9fc365778b6fed3caecebaa222eb8462d707d9fe732368d8615a44586

## Remaining and next exact checkpoint
- All 48 defect IDs remain tracked by previous closure crosswalk. This batch adds bounded host evidence for ESR-010/016/024/033/042, not CLOSED or GAME-PASS.
- Next offline focus: normal worker transition after manager/metadata and death-reader work before XP sampling and dispatch; actual production-block replay for context changes between these boundaries and interaction with pending publication/recovery, preserving scheduler cadence. Current progression already has its own final context checks; do not claim proven engine lifetime or add speculative layouts. Review actual full worker orchestration coverage rather than counting only the separate functions.
- Actual LocalPlayer authority, original Steam detour, live campaign identity, no-MCM behavior owner decision, real UE lifetime and timing still outstanding. Independent security review is not performed; the required local scan launcher/native scan context was not present. Existing static compiler checks are not independent malware certification.
- Current THIRD_PARTY_NOTICES.md and PREVIOUS_THIRD_PARTY_NOTICES.md confirm OOZ statically integrated into separate DCR reader, GPL notices supplied, no verified license grant for original reader/combined work. No license assignment or distribution approval made. Real GOG/Steam × ASI/UE4SS, original failed setup, 100 reloads/deaths, 2h+ soak and comparative performance remain not run. Main unchanged at a64bac90461d985611da8c98804426ce4a45ca04. No package.
- Reasoning effort recommended: high. Resume from exact HEAD of dev/2.6.1-quality-audit, read this report and AGENTS.md. Do not stop at one green test; preserve all failed and passed runs.
