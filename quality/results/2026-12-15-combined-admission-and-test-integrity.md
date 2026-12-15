# Combined admission and test integrity — 2026-12-15

Audit branch only; no runtime distribution.

| SHA | CI / job | Evidence |
|---|---|---|
| 5e6cdc6fad084d3428caba832d1bd728960e5642 | 49514153145 / 152436293195 | combined admission previous/current replay, 18001→1200 automatic starts / 36000 synthetic polls; full CI PASS |
| 0f683f0a54b41a6073ebab734939cd85b2164a3d | 49514347208 / 152436972702 | compiler static analyzer 4 own C units, 0 findings; full CI PASS |
| ec784cf47ebeecdb56addc70156699f8de54da40 | 49514644464 / 152438007353 | 382 case inventory, missing/replaced/duplicate/empty negative controls; full CI PASS |
| 5b30715ff01088cf55e72f58a0a1a4eff3253a25 | 49514905799 / 152438898991 | 80 historical Lua case inventory and controls; full CI PASS |
| a509ff2e703f7b11e289fea1549454b95be2e5ab | 49515100331 / 152439571190 | strict sanitizer gate; full CI PASS |

Last fully verified runtime core SHA256: 475d3a00436e6819763574d468b6d79030c989570c3e5a547e8d33b4449f61a5. Runtime changes only in combined admission; subsequent commits improve audit infrastructure. 382 independent cases, 80 historical Lua cases, MCM 47 commands and 24 asset identities, legacy and save corpus, compiler static diagnostics, x64, ownership and identical same-toolchain builds verified. Counts not additive across repeated runs. No new package, stable branch unchanged.

Selected exact latest log evidence:
```
2026-12-15T10:08:15.2461720Z PASS sanitizer gate: prior recoverable UBSan error reproduced; strict run returns failure
2026-12-15T10:08:44.6025574Z PASS acceptance inventory: 382 observed cases (reviewed multiplicities); omitted, replaced, duplicated and empty streams rejected
2026-12-15T10:08:44.6035869Z AUDIT SUMMARY {'PASS': 382, 'FAIL': 0, 'ERROR': 0}
2026-12-15T10:08:44.6506168Z PASS historical Lua case inventory: 80 cases; omission/replacement/duplicate/empty rejected
2026-12-15T10:09:00.9036417Z STATIC_ANALYSIS probe.c: exit=0 findings=0
2026-12-15T10:09:01.6817660Z STATIC_ANALYSIS death_reader.c: exit=0 findings=0
2026-12-15T10:09:01.7003433Z STATIC_ANALYSIS asi_loader.c: exit=0 findings=0
2026-12-15T10:09:01.7189620Z STATIC_ANALYSIS ue4ss_loader.c: exit=0 findings=0
2026-12-15T10:09:13.1206617Z BINARY_SHA256 ESRNativeCore.dll 475d3a00436e6819763574d468b6d79030c989570c3e5a547e8d33b4449f61a5 475d3a00436e6819763574d468b6d79030c989570c3e5a547e8d33b4449f61a5
2026-12-15T10:09:13.1209744Z PASS same-toolchain clean rebuild byte identity (no runtime package)
```

## Remaining admission gates
- Combined automatic discovery floor uses existing 3s pacing constant, allows ongoing slices and explicit F7. It may add up to 3s before a new automatic pass; actual game timing unmeasured.
- ESR-004 original failing Steam dispatch, ESR-018 name-resolution fault recovery and ESR-042 local-player authority are not closed by compiler or synthetic success. Further source/evidence review remains open; no speculative engine ABI changes. ESR-033 optional MCM fallback policy unchanged.
- T01–T09 offline coverage expanded but not a claim of full architectural closure; no current real-game PASS.
- T10/T11 real Windows GOG/Steam ASI/UE4SS, original failed installation, 100 reloads/deaths, 2h+ soak, comparative frame times/memory/log/object growth remain unexecuted.
- T12 independent security review and combined-work license permissions unresolved. Compiler static analysis excludes third-party OOZ C++ and is not an independent security review. No Vortex archive or release approval.
- Do not recommend withdrawn Battle Test 1. No battle-ready claim. Next focus: remaining architectural/evidence review, exact latest CI verification if pending. Recommended reasoning HIGH.
