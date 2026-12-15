# Temporary ownership and T01–T12 coverage review — 2026-12-15

Audit branch only. No playable candidate. Exact tested SHA 71385d05d0e77ffeb6a554b38605861edb24764b.


## 2026-12-15 temporary ownership — exact host results
- e720d032f76facfc5cbac2d20fe764960c43d639 CI 49534694992/job 152507826367 full SUCCESS: actual language lifetime baseline negative/current replay, 10000 balanced cycles, changed metadata/malformed output rejected. Independent 382/0/0 and all other gates PASS. Core SHA256 656280e591524cd2e9304eef1785f716b5f28836a9dfc2e2cb19e89c71b49d6a. Vortex skipped.
- 9e18d2316f69e97b9c8d1218a696295faf598c0d CI 49534844813/job 152508359671 FAILURE: prior transaction-only extraction included new release helper, undeclared mcm_destroy/mcm_clean_failed/str. Other gates PASS. Core SHA256 f55d97f8c2be2ef2be02ffb87fb6a515cd9dfba553540e8dec41757c16a39a7f. No acceptance. Test-only extraction correction on 346c8c5e329444871882305c3b47d98e4c17b0ce.
- 346c8c5e329444871882305c3b47d98e4c17b0ce CI 49534951979/job 152508729935 full SUCCESS: actual scratch release negative and per-value identity/read refusal, ten successful releases; independent 382/0/0 and all other gates PASS. Core unchanged from 9e18d2316f69. Vortex skipped.
- 924c1c345ebb98fe9e10a133821f1454970f6ae5 CI 49535305499/job 152509905604 full SUCCESS: actual language unreadable allocation negative/current replay PASS; independent 382/0/0 and all other gates PASS. Core SHA256 64827d3ecfee9c7bfd6f739409fbe7339e651e144751205003984dd560a1ad22. Earlier language test's descriptive 'refused read/call release' label now only applies to readable failed-call control; explicit failed-read test supersedes it and requires quarantine. Vortex skipped.
- e1b5e65a381d586eb92170190e5a093c41efeaf2 CI 49535558783/job 152510798933 FAILURE: new FText lifecycle mock omitted native_entry_ready declaration, other gates PASS. Core SHA256 f5c5b0cf178c7b0359b9dede3ccb43965ee644aad744754199bdf0c966617c1f. Test-only stub added on 71385d05d0e7.
- ESR-027/029 71385d05d0e77ffeb6a554b38605861edb24764b CI 49535616721/job 152511001258 full SUCCESS: actual FText lifecycle old/new replay both profiles, explicit zero-offset and property-list reads, release identity/read rejection and recovery PASS. All previous replays, independent 382/0/0, 80 historical Lua, MCM, strict sanitizers, ownership/static/x64/reproducibility PASS. Core SHA256 f5c5b0cf178c7b0359b9dede3ccb43965ee644aad744754199bdf0c966617c1f. Vortex skipped. No game acceptance.


Selected last CI log:
```
2026-12-15T12:04:20.3454426Z BASELINE NEGATIVE REPRO: language temporary destruction uses stale property or malformed output
2026-12-15T12:04:20.5953959Z PASS actual language lifetime: 10000 balanced cycles, changed property/vtable/read/binding and malformed output quarantine, refused read/call release
2026-12-15T12:04:20.8260002Z BASELINE NEGATIVE REPRO: unreadable language allocation still passed to destructor
2026-12-15T12:04:21.0582504Z PASS actual language allocation read gate: unreadable output retained, no destructor or retry
2026-12-15T12:04:21.3276403Z BASELINE NEGATIVE REPRO: unreadable zero-offset/next-property fields admitted by FText lifecycle
2026-12-15T12:04:21.5607908Z PASS actual FText lifecycle: both profiles, explicit zero-offset and property-list reads, release identity/read rejection and recovery
2026-12-15T12:04:42.2591943Z BASELINE NEGATIVE REPRO: MCM scratch release continues after failed destruction or owner identity loss and discards claims
2026-12-15T12:04:42.4723579Z PASS actual MCM scratch release: verified ten destroys, per-value identity check, failed destroy retains claim and latches cleaner
2026-12-15T12:04:59.6963108Z AUDIT SUMMARY {'PASS': 382, 'FAIL': 0, 'ERROR': 0}
2026-12-15T12:04:59.7633332Z PASS historical Lua case inventory: 80 cases; omission/replacement/duplicate/empty rejected
2026-12-15T12:05:13.6462377Z OWNERSHIP GATE PASS: no unreviewed mutable/escaped intersection, no indirect worker calls
2026-12-15T12:05:27.5393168Z STATIC_ANALYSIS probe.c: exit=0 findings=0
2026-12-15T12:05:28.9231394Z STATIC_ANALYSIS death_reader.c: exit=0 findings=0
2026-12-15T12:05:28.9517099Z STATIC_ANALYSIS asi_loader.c: exit=0 findings=0
2026-12-15T12:05:28.9829361Z STATIC_ANALYSIS ue4ss_loader.c: exit=0 findings=0
2026-12-15T12:05:46.1975792Z BINARY_SHA256 ESRNativeCore.dll f5c5b0cf178c7b0359b9dede3ccb43965ee644aad744754199bdf0c966617c1f f5c5b0cf178c7b0359b9dede3ccb43965ee644aad744754199bdf0c966617c1f
2026-12-15T12:05:46.1979735Z PASS same-toolchain clean rebuild byte identity (no runtime package)
```

## Acceptance crosswalk — updated from historical-distribution audit
All T01–T12 have partial host evidence. None is GAME-PASS on the current SHA; counts below are not completed game tests.

| ID | Verified host evidence (including prior audit reports) | Remaining offline / evidence work | Real-game / release gate |
|---|---|---|---|
| T01 | Startup admission, duplicate and missing dependencies, exact original profile, native entry refusal | Original Steam live detour evidence unavailable; do not broaden signature acceptance without proof | GOG/Steam x ASI/UE4SS startup and incompatible/duplicate loader |
| T02 | Actual context consensus/hold/retry, final XP commit, four-frame provenance, bounded pending load pacing | LocalPlayer authority and live save identity not established | Old/new saves before PDA, delayed object startup, load latency |
| T03 | Actual zero/transient/rollback tests, stats pipeline and historical Lua replay | Same-pawn true zero-kill rollback vs transient zero distinction requires live identity evidence | New game 1/2/6/10 kills and original Steam freeze |
| T04 | 201 historical differential checks across 3 source versions, actual 18 mutant and NPC/quest/artifact/etc pipeline, 80 archived Lua cases | No identified arithmetic regression in covered sources; historical live event semantics still require evidence | All actual game event deltas and rollback |
| T05 | 47 IDs/defaults and pinned cooked assets, 47 missing/duplicate/invalid each, extrema and exact migration/rollback/release tests | Owner policy for unverified settings/rank writes and aggregate legacy values, actual Blueprint flow not proved | Persistence/restart, custom settings, late subsystem, open menu, both adapters |
| T06 | Rank boundary, query/command admission, stale result/lease, threshold and backoff | Completion-to-publication recheck still needs review, authoritative rank context | Actual engine rank up/down and rejection across both editions |
| T07 | Read-only parser pinned compressed corpus, truncations/mutations, death policy, campaign-ID transitions and pending provenance | Disk-selected campaign vs active pawn not proven | Real multi-campaign death/reload and invalid saves |
| T08 | Actual host mount, text, reversible layout, identity/traversal, lease and cleanup, language/FText lifetime | Review setter admission continuity after conversion and callback publication; genuine allocator ownership not established by mocks | Actual Unreal ABI/GC, PDA Ready/other mods, geometry and visual behavior |
| T09 | Actual map/binding/context/metadata/export fault replays, bounded scheduler, 12000 concurrent ticket rounds, worker ownership gate | Remaining result publication boundary, stuck engine call not safely preemptible; no full engine thread or TSan proof | Full integration, fault recovery and original configuration |
| T10 | 10000 language cycles, existing 8192 FText and historical 10000 synthetic text updates, bounded retry/queue and threaded host tests | Compare instrumented cost after real baseline; no estimated FPS claims | 100 reloads/deaths, 2h+ soak, focus/menu, CPU/frametime/private bytes/log/object growth |
| T11 | Pinned historical versions/logs and exact source regression controls | Missing exact original failing installation evidence, Steam tick/LocalPlayer authority | Original config or demonstrated equivalent |
| T12 | Exact audit SHA, x64, imports/exports/assets, same-toolchain reproducible hashes | Independent security scan and combined-work license unresolved; no archive authorization | Actual Vortex root/archive/source and release approval |

## Scope and remaining decisions
- 3 of 7 milestones completed (43%); stage 4 still in progress. This is a conservative reporting convention, not a percent of code verified or forecast.
- Four source correction groups: language lifetime, MCM release, unreadable language allocation, explicit FText metadata reads. Prior two test harness compilation failures preserved with exact corrective commits.
- Language quarantine is one session-lifetime slot; last locale preserved. MCM release failure stops optional cleaner and retains known outstanding scratch; earlier partially initialized/unverified scratch remains deliberately abandoned on failed preparation, not a proven recoverable allocation. Successful release path and actual prior/current boundary tests run under ASan/UBSan with mock native methods. Real Windows SEH/Unreal allocation ownership and exact original failure remain unproved. No automatic clearing or retry of uncertain memory. Readable payload and stable metadata are necessary checks, not allocator certification.
- Confirmed unchanged Git blobs against 189c1d29330c: mcm_policy.inc, rank_policy.inc, named_catalog.inc, locale_table.inc, death_policy.inc, xp_gate.inc, game_profiles.h, dispatch_ticket.h, text_storage.inc.
- Next: final callback result publication boundary and FText setter continuity, review remaining source-level gaps listed in crosswalk. Prior owner policy, missing evidence, real game performance and independent security/license gates are not waived. HIGH reasoning. No playable candidate.
