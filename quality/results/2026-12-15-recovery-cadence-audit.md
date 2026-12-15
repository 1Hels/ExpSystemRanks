# Recovery cadence and manager discovery checkpoint — 2026-12-15

Audit branch only. No package or game test recommended.

| Candidate SHA | CI / job | Evidence |
|---|---|---|
| 2ddf9805523b02b650a0337e62f4cacd89aa324b | 49510625189 / 152424119000 | Full ESR-029 replay, 382/0/0 and all host gates PASS (supersedes prior pending report) |
| 6593bdee228f7d48260e3a6f7e734a97300b80d4 | 49512218639 / 152429625444 | Recovery scheduler actual old/new replay, full CI SUCCESS |
| 5ac4e3561648088b1fee6ead0a035b93ccc7a45d | 49512505037 / 152430610028 | Load scheduler actual old/new replay, full CI SUCCESS |
| e67b0f59439338f17f94f1b2d0327100604cf8a2 | 49512751108 / 152431472093 | Manager scan repeated complete header validation; CI completed success; see exact job log. |

Synthetic one-hour sequences (36,000 polls, 100ms synthetic time):
- alternating recovery cause 36,000→1,201 admissions; cause clears/reappears 18,000→1,201; context alternating 36,000→1,201. First wake and existing positive backoff checks retained.
- continuous pending plus context flapping 18,000→1,817 sample admissions; 17,925→0 late fast polls. Existing normal and MCM cadence/overrun cases retained. A new genuine reload during unresolved pending may wait for normal cadence rather than renew the fast burst; explicitly measure live latency.
- These count scheduler decisions, not actual full scans or FPS. Three-second expedited wake guard matches the existing active-context base retry; it is a technical policy choice, not a measured game-performance threshold. Explicit manual F7 and independent readiness hints have separate logic; do not infer an end-to-end throttle proof.

Last fully verified scheduler core hash: 942eecc765c61ebdbbbee2c4e90bab62790c57b04581a7ccba17ffd8bb1cea5f. Independent 382/0/0, historical Lua 80/80, historical MCM 47 commands and 24 asset identities, legacy regression suite, sanitizer corpus, ownership, x64, provenance and two identical clean builds passed on the scheduler candidate. Counts are not cumulative across CI runs.

Latest manager scan CI selected log evidence:
```
2026-12-15T09:55:02.2138113Z continuous pending + context flapping: 18000 samples, 17925 late fast polls
2026-12-15T09:55:02.2572797Z continuous pending + context flapping: 1817 samples, 0 late fast polls
2026-12-15T09:55:15.5698548Z BASELINE NEGATIVE REPRO: staged manager scan admits malformed post-slice/final header and defers invalid growth
2026-12-15T09:55:15.8175139Z PASS actual manager scan header validation: post-slice/final extent, retained binding and valid recovery
2026-12-15T09:55:29.7487628Z AUDIT SUMMARY {'PASS': 382, 'FAIL': 0, 'ERROR': 0}
2026-12-15T09:55:50.3246402Z BINARY_SHA256 ExpSystemRanksASI.asi 9164c6b1e4e27fdc693b75dd85bfbf129e6cbb1eff0c7dbd04005cd7b1e25989 9164c6b1e4e27fdc693b75dd85bfbf129e6cbb1eff0c7dbd04005cd7b1e25989
2026-12-15T09:55:50.3247195Z BINARY_SHA256 ESRNativeCore.dll 741067d45837211cc846d32f8c2f5db39bbcfd9de20d48f8b07052958d9fba73 741067d45837211cc846d32f8c2f5db39bbcfd9de20d48f8b07052958d9fba73
2026-12-15T09:55:50.3247819Z BINARY_SHA256 DCRNativeMultiASI.dll 43dfe2ea34a2fec191d5b0d8503d43cc5779cfe2b3ea00e68af05667d539441c 43dfe2ea34a2fec191d5b0d8503d43cc5779cfe2b3ea00e68af05667d539441c
2026-12-15T09:55:50.3248462Z BINARY_SHA256 ESRBootstrap.dll ae2cf3e9fc365778b6fed3caecebaa222eb8462d707d9fe732368d8615a44586 ae2cf3e9fc365778b6fed3caecebaa222eb8462d707d9fe732368d8615a44586
2026-12-15T09:55:50.3248914Z PASS same-toolchain clean rebuild byte identity (no runtime package)
```

## Gate status (not a closure ledger)
- T01–T09: substantial host coverage including historical replay, exact failure/recovery cases, actual production functions and mocked engine boundary. No current real-game PASS; exact local-player authority ESR-042 and MCM optional-policy ESR-033 unresolved. Continue offline coverage review; no unsupported engine assumptions.
- T10: scheduler synthetic improvements and 10k synthetic setter updates established. Real focus/minimize, 100 reloads/deaths, 2h+ soak, CPU/frametime/private bytes/log/object growth and comparative performance not executed.
- T11: original failing Steam configuration and current engine behavior unverified; historical logs are not current game results.
- T12: audit binaries and provenance checked for verified SHA; independent security scan and combined-work license permissions still unresolved; no Vortex packaging permitted on audit branch.

No stable branch changes. No game acceptance. Battle Test 1 remains withdrawn. Next focus: verify exact latest CI, independent review of scheduler integration and remaining offline source coverage, explicit authority evidence and optional-MCM policy. Recommended reasoning HIGH.
