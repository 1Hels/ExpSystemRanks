# ExpSystemRanks 2.6.1 Battle Test 1 — controlled game test only

This candidate is not a public release or a claim that the mod is fully accepted. The owner requested a build for real-game validation after automated checks. Preserve the stable 2.6 release and do not upload this candidate to Nexus. Use only one edition; back up the relevant saves and MCM configuration first. Do not rely on this build for an irreplaceable Ironman campaign.

## Before distribution
Both exact-candidate CI workflows, production-function host regression suite, independent audit, fresh Windows x64 build and actual uploaded ZIP verification must be successful. Record commit, workflow run, artifact IDs and SHA256. No claims of Windows engine testing from mocked host tests.

## Known limitations / stop conditions
- ESR-004: original Steam/third-party Tick chain rejection still needs the actual failing configuration. Do not relax unknown ABI guards simply to get UI working.
- ESR-010: an engine call that never returns cannot safely be cancelled; worker owns shared state only outside the callback. ESR-038/045 bound waiting and later stages but do not solve a hung executing call.
- ESR-027: FText ownership and bounded retention have host/static evidence only; real Blueprint ownership, GC and memory slope need measurement.
- ESR-021/023 and all other P0/P1 acceptance requirements remain open until game evidence. ESR-041 cannot log ASI failures before the loader DLL reaches entry; inaccessible logs fall back to debugger output. ESR-044 cannot overwrite stale status when file I/O or startup itself fails.
- Unknown engine ABI, stale context, MCM settings and save identity must fail safely; no closure based on compile. Independent security and license review still required before public release.

## Game test order
1. GOG ASI, known working test save and controlled mod set. Confirm exact version marker in ExpSystemRanks.log; startup, load, no PDA until XP commit, then PDA rank/XP geometry and MCM. Check fresh XP gains, existing rank transitions and reopen.
2. Reload earlier save, fresh zero-kill campaign, death penalty on/off, MCM change while PDA is open, artifacts and blueprints, money, focus/minimize, loading and manager recovery. Compare XP deltas with approved formula. Preserve copies of logs locally.
3. Prolonged session and repeated reloads; collect CPU/frametime, memory, UI timing, dispatch deadline/backoff, failure and recovery evidence. Stop on crash, incorrect XP, missing widgets, rank mismatch, repeated hang or unbounded memory growth; revert to stable build.
4. Repeat on GOG UE4SS, Steam ASI/UE4SS, then original failing user configuration. Full test matrix in quality/TEST_MATRIX.md. No public release without owner approval and all required evidence.

Current audited runtime parent: 0363720348506c16d5d8f1013ba73bd01115f2a7. The candidate only changes version marker and distribution verification relative to that parent. Test results are recorded in the source repository; do not treat this readme as a completed game test.
