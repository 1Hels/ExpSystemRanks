# Dispatcher integration and slot protection — 2026-12-15

Audit branch only. Stage 4/7; three completed stages (43%, completed milestone fraction, not remaining-effort estimate). Last full green tested SHA: 69939d936db7c9d971cf07b200af71a607e8594e. No battle candidate.


## 2026-12-15 worker/dispatcher/MCM integration and ESR-049 — exact evidence
- ESR-008/009/010/024/033/038/039/042/043/045: 28db581ec8a0879428e007b936da19585bec9ada (test-only), CI 49552175174/job 152569085447 full SUCCESS. Execute actual worker_body, overrun sampler, dispatch_poll, install/backoff, rank_poll_due, MCM poll/prepare/cancel/report and UI cancel/stale marker in one host replay. Inject native/source reads, writer, clock, initial slot and completion; next admission uses real rank gate and install. Healthy MCM completion/failed pending write retry, generation gate, timeout/aborted cancellation and requeue, restore conflict, stale completion and running ownership pass. Confirmed XP source is an injected boundary, not a proof of native read or four-frame behavior. Core 2b6bf54a296654e5620f3bb995eab0c29142ae218cb5aba3749186475ec83390 unchanged.
- 3bad65d0242c50f008668f96c06cc8e03cfdd08d (test-only), CI 49552339047/job 152569655753 full SUCCESS. Exact historical pending-generation helper and completion function independently inserted into integrated replay: failed pending publication leaves old ready file; stale completion applies settings and queued cancellation retains UI job. Current production prevents both. Same core. All 99 reviewed legacy calls, 382/0/0 independent assertions, 80 historical Lua cases, MCM, strict sanitizer corpus, ownership, static diagnostics and reproducible Windows x64 pass on both runs. No omitted tests or failed runs in this batch.
- ESR-049 P1 (new distinct defect, related ESR-008/009/029/037): parent 3bad65d0242c50f008668f96c06cc8e03cfdd08d, actual change_slot logs failure of second VirtualProtect (restore page protection) but returns CAS result. A successful CAS could still publish a ticket, and a failed CAS could still allow later dispatch, despite uncertain protection. This is CODE/REPRO from actual source and injected WinAPI, not an observed user crash or proof of exploit. Closure: actual Windows behavior and independent security/lifetime review, T09/T10/T12; no unsafe retry or rollback under unknown protection. Preserve original pointer pin and idle ticket; do not claim protection itself is restored by quarantine.
- 52eee714b7972cc9f62fa98007cf583e7941ab90 FIXED-SOURCE: distinguish SLOT_SWAP_REJECT, SLOT_SWAP_OK and SLOT_PROTECTION_UNCERTAIN; admission on uncertainty cancels prepared MCM/UI, retains idle generation, quarantines, and does not publish; restoration recognizes only explicit success, otherwise quarantines. Exact old/new slot/CAS/admission replay with mock VirtualProtect: baseline publishes or allows next dispatch; current quarantines both success/failure of CAS under failed protection restoration, normal first protection failure and CAS conflict retain ordinary retry, healthy case publishes. Actual dispatch_poll restore uncertainty test passes. CI 49552696251/job 152570914835 full SUCCESS. Core SHA256 08ea36a10e00dc7150caf229ff9659667df7ac2383d33eb93adc8011b5c59884. Vortex 49552696503 skipped. No gameplay, balance, UI or save changes.
- c16b7746489b44cb031215e565ded987eeb659fb (test-only), CI 49552944786/job 152571805174 full SUCCESS. Integrated worker/dispatcher replay covers uncertain installation and restoration; no next ticket and raw XP continues; late running completion rejects stale MCM and preserves backoff. Same runtime SHA256.
- 69939d936db7c9d971cf07b200af71a607e8594e (test-only), CI 49553248259/job 152572898768 full SUCCESS. Actual rank_tick plus actual followups, rank policy and original function pointer under mock native/clock/ABI: original arguments/call order, idle/stale generation, wrong engine requeue, deadline/context/engine abort, query-only, command success/failure and confirmation, invalid source/result, lost context and overrun follow-ups pass. No proof of Windows SEH or actual ProcessEvent ABI; tests use synthetic C native boundaries. All prior integrated controls, 99 reviewed legacy invocations, 382/0/0 independent, 80 historical Lua, MCM, strict corpus sanitizers, ownership gate, 0 static findings in four units, Windows x64 cross-build and four reproducible binaries pass. Core unchanged 08ea36a10e00dc7150caf229ff9659667df7ac2383d33eb93adc8011b5c59884. No runtime package or real-game acceptance.


## Exact final CI excerpts
[Run 49553248259](https://github.com/1Hels/ExpSystemRanks/actions/runs/49553248259), job 152572898768:
```
2026-12-15T13:39:26.0900337Z BASELINE NEGATIVE REPRO: failed page-protection restoration still publishes or permits another dispatch
2026-12-15T13:39:27.6077182Z PASS actual dispatcher quarantines uncertain page protection after restoration
2026-12-15T13:39:29.0967347Z PASS actual rank_tick: original arguments, stale generation, wrong engine, abort, read/query/command confirmation, deadline and follow-up gates
2026-12-15T13:39:34.2943078Z PASS actual worker/dispatch/MCM integration: generation gate, failed pending retry, cancellation/requeue, stale completion, restore quarantine and running ownership
2026-12-15T13:39:34.2944037Z PASS integrated protection uncertainty and late running completion: no new ticket, raw XP continues, stale MCM rejected
2026-12-15T13:40:02.0363071Z PASS legacy execution inventory: 99 reviewed top-level test invocations; omitted, replaced, duplicated and empty streams rejected
2026-12-15T13:40:07.7910127Z AUDIT SUMMARY {'PASS': 382, 'FAIL': 0, 'ERROR': 0}
2026-12-15T13:40:07.8348295Z PASS historical Lua case inventory: 80 cases; omission/replacement/duplicate/empty rejected
2026-12-15T13:40:17.0182574Z OWNERSHIP GATE PASS: no unreviewed mutable/escaped intersection, no indirect worker calls
2026-12-15T13:40:24.9498990Z STATIC_ANALYSIS probe.c: exit=0 findings=0
2026-12-15T13:40:25.6150745Z STATIC_ANALYSIS death_reader.c: exit=0 findings=0
2026-12-15T13:40:25.6374234Z STATIC_ANALYSIS asi_loader.c: exit=0 findings=0
2026-12-15T13:40:25.6598462Z STATIC_ANALYSIS ue4ss_loader.c: exit=0 findings=0
2026-12-15T13:40:36.8521083Z PASS same-toolchain clean rebuild byte identity (no runtime package)
```

Reproducible SHA256:
- ExpSystemRanksASI.asi 9164c6b1e4e27fdc693b75dd85bfbf129e6cbb1eff0c7dbd04005cd7b1e25989
- ESRNativeCore.dll 08ea36a10e00dc7150caf229ff9659667df7ac2383d33eb93adc8011b5c59884
- DCRNativeMultiASI.dll 43dfe2ea34a2fec191d5b0d8503d43cc5779cfe2b3ea00e68af05667d539441c
- ESRBootstrap.dll ae2cf3e9fc365778b6fed3caecebaa222eb8462d707d9fe732368d8615a44586

## Closure and next checkpoint
- Worker + dispatch completion/cancellation host integration and actual rank_tick host boundary replay: PASS within defined mocks. Add ESR-049 to 48 previous tracked IDs, total 49; no CLOSED/GAME-PASS by host evidence alone.
- Next bounded offline integration: replace injected XP commit in worker/dispatch/MCM replay with actual progression and confirmation policy, using existing production progression fixtures; verify MCM increase/decrease, stable rebase, old/new generation gating, failed writer recovery and rank/UI handoff. Existing separate actual progression and MCM→analytics→PDA replay are not a proof of the complete worker orchestration. Do not equate any four synthetic samples with all MCM changes; actual confirmation requires four for a rebase, not every increase.
- Reconcile remaining source-level gaps after this integration against 49 defect IDs and stop expanding arbitrary mock scenarios unless a reproducible defect or required gate is identified. Actual LocalPlayer/campaign authority, original Steam chain, no-MCM policy owner decision, original problem configuration, real native lifetimes, actual VirtualProtect failure and performance are external gaps. A quarantined uncertain page is not restored or certified safe; no forced recovery. Independent security and combined-work license gates remain unproved. Real four Windows combinations, 100 reloads/deaths, 2h+ soak, comparative metrics and exact final ZIP remain not run. No playable candidate; no changes to main.
- High reasoning recommended. Continue from exact HEAD of dev/2.6.1-quality-audit; read AGENTS.md and this report. All pre-game gates mandatory.
