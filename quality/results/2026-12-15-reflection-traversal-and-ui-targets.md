# Reflection traversal and UI target audit — 2026-12-15

Audit branch only. Stable release unchanged; no playable package.

| Candidate SHA | CI / job | Evidence |
|---|---|---|
| 6b2e92199d3fd5e312877a249f876f6b07e8e7c0 | 49519465118 / 152454804796 | UI anchor extent: old malformed slice/final accepted, new rejects and recovers; full CI PASS |
| ac78ab4ec5ff4f2ebf59414d6231ad991336b20d | 49519607607 / 152455303493 | inherited property lookup: six negative cases, positive controls; full CI PASS |
| 8c7eb183515eb9518d065ad49179900e8b8ecbc7 | 49519990657 / 152456641090 | inherited SetText lookup: 13 negative cases, positive controls; full CI PASS |
| c0b1899a65fe1bfab228b15d7cba1a21da45baea | 49520181981 / 152457298606 | ESR-018 current production name admission with local stubs; full CI PASS; actual Windows SEH untested |
| c1779321a72c8bb348ef7a80b5c3b1acf0f3183c | 49520362507 / 152457939614 | FAIL: old layout fixture state-only slice unintentionally includes new helper, undeclared objname/eq/rd. All other gates PASS; candidate not accepted |
| 5f4244e2f39abdd66cdd56b6220147c00929ead0 | 49520754874 / 152459329115 | fixture-only boundary correction, no assertion removal; full CI PASS, old/new widget selection replay and original layout tests passed |

Latest verified core SHA256 e5f8ca3996720ec139ddfebc2a27406a530fc8e51d2d2f904c35386ea911ca7a. 382 independent / 80 historical Lua cases, MCM 47 commands and 24 asset identities, strict sanitizer, ownership/static, x64, provenance and reproducibility on verified revisions. Not additive across repeated runs.

Selected latest CI log:
```
2026-12-15T10:39:30.1399417Z PASS actual name admission: transient preflight/output rejection recovers; uncertain ownership and modeled exception remain latched
2026-12-15T10:39:34.5516101Z BASELINE NEGATIVE REPRO: widget uniqueness accepted despite unresolved node/name/class
2026-12-15T10:39:34.7759795Z PASS actual named child and icon selection: unknown observations reject, unique/known-type/fallback recovery retained
2026-12-15T10:39:57.2926655Z AUDIT SUMMARY {'PASS': 382, 'FAIL': 0, 'ERROR': 0}
2026-12-15T10:40:18.6813253Z STATIC_ANALYSIS probe.c: exit=0 findings=0
2026-12-15T10:40:19.6054102Z STATIC_ANALYSIS death_reader.c: exit=0 findings=0
2026-12-15T10:40:19.6302039Z STATIC_ANALYSIS asi_loader.c: exit=0 findings=0
2026-12-15T10:40:19.6564679Z STATIC_ANALYSIS ue4ss_loader.c: exit=0 findings=0
2026-12-15T10:40:32.6234556Z BINARY_SHA256 ESRNativeCore.dll e5f8ca3996720ec139ddfebc2a27406a530fc8e51d2d2f904c35386ea911ca7a e5f8ca3996720ec139ddfebc2a27406a530fc8e51d2d2f904c35386ea911ca7a
2026-12-15T10:40:32.6237013Z PASS same-toolchain clean rebuild byte identity (no runtime package)
```

## Open evidence and trade-offs
- New reflected traversal refuses uncertain inheritance and incompatible named method, and unique UI target selection refuses incomplete metadata. No new layout offsets or native ABI assumptions. Optional layout/icons or text may wait if a real class has unsupported metadata. Additional checked reads require real game timing.
- ESR-018: transient pre-call failure and safe stub output failure recover; uncertain ownership remains latched. Actual exception handling and engine string ownership not established by this test. No speculative re-enable.
- ESR-042: historical DCP 2.2 log from November 25 enumerates two GameInstance objects and reports zero successful field reads for each, while one PlayerController and one PlayerState are present. This strengthens the need for active world/LocalPlayers/Controller/Pawn identity evidence, not arbitrary enumeration. Raw private logs/addresses not copied.
- ESR-004 original failing Steam dispatch, ESR-033 optional MCM fallback policy, ESR-042 authoritative selection still unresolved; continue offline review where evidence permits.
- No current real-game GOG/Steam ASI/UE4SS acceptance, original failed installation, 100 reloads/deaths, 2h+ soak or measured comparative frame times/memory/log/object growth. Independent security and combined-work license gates remain unresolved; compiler analyzer is not that security verdict.
- Battle Test 1 withdrawn; no new runtime packaging. Recommended reasoning HIGH.
