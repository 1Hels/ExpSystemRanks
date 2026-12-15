# T10 performance evidence preparation — 2026-12-15

Continuation from 8bf26fdf75a5c1dc2a099145c80d164003356972. Prior migration matrix 5a25c3089815a3aa30e4c7b0af648abb6f171ca0: 24 legacy names, 72 scenarios and full CI 49578730120 SUCCESS; no game migration proof. No further change to migration or fallback policy.

## New practical tool
eda6bce153b69c9062982b3a859a07c9e09b4eaa adds quality/summarize_perf_log.py, self-test and CI integration. Uses existing logged durations/counters, not runtime instrumentation. Complete marker-delimited windows, weighted mean per call, maximum and total elapsed microseconds, count/rate per reporting minute for known counters; ignores unrelated text, rejects contradictory/duplicate fields, counts interrupted and incomplete windows. Older unreported counters remain missing, not zero. No raw lines/paths in output. Timing aggregates are not CPU, FPS, frame-time percentiles or memory-growth proof; no automatic game acceptance.

## Historical source evidence
Private indexed log with header ESR Native Core 2.5.1 Alpha 6, GOG 2.1; all 61 matching performance lines retrieved from a 769-line historical log. Independently counted four complete windows, 240312 ms, no invalid/incomplete window among the retrieved markers. Not independent launches; no current version measurement, no controlled baseline comparison.
| Operation | Calls | Total elapsed us | Max elapsed us |
|---|---:|---:|---:|
| object_scan | 5 | 470536 | 335652 |
| reflection | 1 | 448630 | 448630 |
| ui_search | 1058 | 2907219 | 351286 |
| tick_search | 57 | 246633 | 64260 |
| stats | 123 | 135658 | 3530 |
| pda_job | 9 | 49169 | 20697 |
Three full tick searches across the reported windows. Historical Alpha2 log also has performance windows. Neither historical raw log could be materialized in this environment, so the new Python tool was not executed against those raw bytes; historic indexed marker analysis is separate from the self-test. No raw user log committed.

## Full validation
[CI 49587775081](https://github.com/1Hels/ExpSystemRanks/actions/runs/49587775081), job 152696393149 SUCCESS, actual logs inspected: performance helper self-test PASS, 553/0/0 independent cases, 99 legacy top-level invocations, 80 historical Lua, MCM, existing sanitizer corpus, ownership, static checks, native x64 and reproducible clean rebuild PASS. Four binary hashes unchanged:
- ESRNativeCore.dll ed3a34981d204ab91a3d9700ee5582018c5e844e2f66badca8fb36e3c67ea288
- ExpSystemRanksASI.asi d44f34fc94c8988cbdbb826ad359f45eeb2572e0aeb85be85c30180e454c53a6
- DCRNativeMultiASI.dll 2b67199d16cf1101ec0e006087b73993f3cf8ddf9567e02f7131c0fa8943b5a4
- ESRBootstrap.dll 4d9960652618c99f188640e57d96b61d6dfcd10b4c4a466ab4f29ae3ade08371

No new runtime change, no extra independent game-logic case count, no playable package or new CLOSED ID. Prior automated source/binary screens of identical bytes remain separate from independent expert verification. Native Daybreak scan launcher/context unavailable in this session; no claimed Daybreak scan or access change.

## Remaining
Stage 4/7 (3 completed, 43% stage fraction). T10 real equal-condition CPU, private bytes, frametime, soak, reloads/deaths remain NOT RUN; source helper preparation completed. Remaining substantive blockers unchanged: original 551 XP incident evidence and actual live local player/campaign authority; owner decisions for unverified MCM/legacy mapping if needed; applicable independent expert verification and distribution/combined-work authorization; actual Windows/game matrix and final archive acceptance. Keep original priorities. Do not invent native calls, bypass guards, expand unrelated decoder audits or generate redundant synthetic cases to conceal external blockers. Last fully verified revision eda6bce153b69c9062982b3a859a07c9e09b4eaa.
