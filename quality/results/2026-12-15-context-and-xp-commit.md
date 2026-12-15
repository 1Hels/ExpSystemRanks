# Context and XP commit audit — 2026-12-15

Audit branch only. No runtime packaging or game approval.

| Revision | CI / job | Result |
|---|---|---|
| fbbddac3b3c882c574333b54d13eda46e1634bc6 | 49525694458 / 152476512671 | FAIL: unused helpers in new context fixture under -Werror |
| fc4f1c4966ce2f760a94f74e51e7c1e48c8a3ba0 | 49525816541 / 152476934912 | FAIL: same fixture, later tests not reached |
| 57c855a9bdeb025b11f362fcb47384496b68a9ad | 49525995691 / 152477548125 | FAIL: same fixture, later tests not reached |
| cb6fabd1dbaed11ca8d6500aefc71e65909b3c41 | 49526085387 / 152477857394 | Context and pending export old/new PASS; FAIL generated XP test duplicate definitions from forward declaration extraction |
| 89f3330ca77e8d90d14303c056af09bfa3edc30a | 49526437390 / 152479080196 | Full SUCCESS: all three fixes, core ec4846da40511cdcde9e24a163585d20d94b90d950da05671a25745011be2f7d |
| 50d47710501b56d5bc22f76b59a14fad3cf8bd7e | 49526605136 / 152479669200 | Legacy marker replay PASS; independent historical hash protection FAIL as expected for reviewed marker relocation |
| 2505e4e23aff5ae7926fd62703f68b21890dbdc7 | 49526935939 / 152480835779 | Full SUCCESS, exact historical gate fixture and constrained diagnostic delta, all prior tests retained |


## 2026-12-15 context commit audit — exact evidence
- CI 49526605136/job 152479669200 confirmed FAILURE: historical gate hash protection rejected `xp_gate.inc` diagnostic relocation. Legacy tests including commit marker passed, static/compile/rebuild passed; core SHA256 fc8c96e115b2dc25a83be721eb740116c359ad672e1e476e9422902360cbf68c. No full candidate acceptance on that run.
- CI 49526935939/job 152480835779, 2505e4e23aff5ae7926fd62703f68b21890dbdc7, full SUCCESS: actual old/new context rank, pending export, final XP commit with marker counts and four-frame recovery PASS. 382/0/0 independent, 80 historical Lua, MCM 47 commands/24 asset identities, strict sanitizers, ownership/static, x64, provenance and same-toolchain reproducibility PASS. Core SHA256 fc8c96e115b2dc25a83be721eb740116c359ad672e1e476e9422902360cbf68c. Exact historical gate retained (d5f7927a68e89a7ae3f6d3448fb2a03653e6ac6e), current gate differs only by removal of one diagnostic statement. Independent historical versions run archived gate, current runs current gate. Other balance policy files unchanged by Git blob comparison. Vortex skipped; no game acceptance.


Selected last CI log:
```
2026-12-15T11:13:47.9008566Z BASELINE NEGATIVE REPRO: prior observed rank and settings verification survive direct player change/loss
2026-12-15T11:13:48.0269667Z PASS actual context transition: invalidate prior observed rank/settings provenance, preserve healthy and recovered context
2026-12-15T11:13:49.1239833Z BASELINE NEGATIVE REPRO: failed pending publication never retried while XP sampling is idle
2026-12-15T11:13:49.2499923Z PASS actual pending export retry: no-context recovery, 1800 attempts per 36000 persistent-failure polls, no ready overwrite
2026-12-15T11:13:51.3021412Z BASELINE NEGATIVE REPRO: XP published before final context check fails
2026-12-15T11:13:51.6911581Z PASS actual XP commit final context gate: reject before publication, retain old XP, four-frame recovery
2026-12-15T11:14:15.8492676Z AUDIT SUMMARY {'PASS': 382, 'FAIL': 0, 'ERROR': 0}
2026-12-15T11:14:15.8960433Z PASS historical Lua case inventory: 80 cases; omission/replacement/duplicate/empty rejected
2026-12-15T11:14:31.4017448Z STATIC_ANALYSIS probe.c: exit=0 findings=0
2026-12-15T11:14:32.0699830Z STATIC_ANALYSIS death_reader.c: exit=0 findings=0
2026-12-15T11:14:32.0921663Z STATIC_ANALYSIS asi_loader.c: exit=0 findings=0
2026-12-15T11:14:32.1140715Z STATIC_ANALYSIS ue4ss_loader.c: exit=0 findings=0
2026-12-15T11:14:42.8171757Z BINARY_SHA256 ESRNativeCore.dll fc8c96e115b2dc25a83be721eb740116c359ad672e1e476e9422902360cbf68c fc8c96e115b2dc25a83be721eb740116c359ad672e1e476e9422902360cbf68c
2026-12-15T11:14:42.8173547Z PASS same-toolchain clean rebuild byte identity (no runtime package)
```

## Remaining limitations
- Actual old/new production functions executed against mocked context, file and memory boundaries; no actual UE lifetime, cross-source atomicity, or campaign authority established. Final context validation prevents known late rejection from publishing ready XP, but cannot eliminate a later race.
- Pending retry is independently paced at 2s on idle worker; 1800 attempts over 36000 synthetic polls. Existing immediate hold publication remains. No retry guarantee with permanently inaccessible path, worker blocked at initialization or in a running callback.
- Settings verification and observed game rank invalidated on changed context; approved rates and optional-MCM policy remain unchanged. Actual owner policy decision ESR-033 remains open.
- ESR-004 original failing Steam dispatch, ESR-018 real FName ownership/exception recovery, ESR-042 local-player authority remain open. ESR-010 architecture/overrun and performance require further review; no claim of closed P0/P1. Actual Windows GOG/Steam matrix, original failed installation, 100 reloads/deaths, 2h+ soak, comparative frame times/memory/log/object growth remain unexecuted. Independent security and combined-work license unresolved.
- Next: actual context/death source continuity and remaining architecture review. HIGH reasoning; no playable package or Battle Test 1 recommendation.
