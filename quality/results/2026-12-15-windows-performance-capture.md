# T10 external performance capture — 2026-12-15

Continuation from f7b158011432df58687cd1bcff65af007438e572. No gameplay or runtime source changes, no new defect closure, no game test. The practical outstanding T10 data capture is implemented, not another native-code audit.

- 6b5215957c60a78f4104970f208c558fed0d1c3f adds read-only Windows process-counter collector and Windows CI smoke job. Full CI 49589457086: audit job 152702471603 SUCCESS, Windows job 152702472191 SUCCESS (actual runner process counters, monotonic sample times, initial missing CPU delta, existing-file protection). Logs inspected: 553/0/0, four exact binaries unchanged, same-toolchain clean rebuild byte identity.
- 2c21a093637749a8fcbbf1050184b44f571c87ab clarifies the CPU normalization denominator and captures optional diagnostic log length without reading its contents; refuses output/log path equality. Windows job 152703413245 SUCCESS, actual log-size positive control and preservation check. Full CI 49589713448 Linux job 152703412492 still in progress at checkpoint; do not claim full PASS yet. Last fully log-verified revision 6b5215957c60a78f4104970f208c558fed0d1c3f.
- Collector samples the selected process using ordinary OS counters, not game memory. Windows runner smoke uses its own PowerShell process, not S.T.A.L.K.E.R. 2. CPU and memory are process-wide; no isolated ESR overhead, FPS, frametime, soak or memory-leak verdict. No automatic game acceptance. Usage in GAME_VALIDATION.md.
- Existing internal performance helper and archived timings remain separate. No more speculative additions to test scope without a concrete acceptance gap.

## Outstanding
Actual game test and equal-condition 2.4/2.6/candidate benchmark remain NOT RUN. Original Steam 551 evidence and actual authoritative local-player/campaign metadata still absent. Owner decision required for MCM fallback/legacy mapping if changing behavior; recommendation preserve current fallback and legacy values, no automatic remap or deletion. Independent expert review and applicable distribution authorization remain external prerequisites. No package or main change. Stage 4/7 (3 completed, 43% stage fraction). Next inspect full CI result and resolve external evidence/decisions; do not manufacture progress with redundant synthetic checks.

## Final CI update
2c21a093637749a8fcbbf1050184b44f571c87ab: both jobs of [49589713448](https://github.com/1Hels/ExpSystemRanks/actions/runs/49589713448) SUCCESS; actual job 152703412492 logs inspected, 553/0/0, 99 legacy, 80 Lua, four unchanged binary hashes and clean rebuild byte identity. Windows job 152703413245 SUCCESS. Last fully verified revision 2c21a093637749a8fcbbf1050184b44f571c87ab. No game run. No runtime source change.
