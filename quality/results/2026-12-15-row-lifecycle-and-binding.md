# Row lifecycle and binding audit — 2026-12-15

Audit branch only. No runtime distribution or approval.


## 2026-12-15 lifecycle and binding audit — exact host results
- d96671946d8981c8d845e956c91144902c7c56b2 CI 49523285756/job 152468151815 full SUCCESS: ESR-031 uncertain row identity discarded/overwritten reproduced; live recovery and proven retirement PASS; 382/0/0, historical Lua/MCM, strict sanitizers, ownership/static, x64, provenance and identical rebuild PASS. Core SHA256 7d640f2bc07504741e6d641cb66d3cfffb9636aab97fe3184b724c3430268a05. Vortex skipped; no game acceptance.
- 2fcc9c70f3103accd8362e68a37a48854ba7ca25 CI 49523465271/job 152468776366 full SUCCESS: ESR-031 six uncertain parent/slot observations reproduced; checked repeated metadata and stable null recovery PASS; 382/0/0, historical Lua/MCM, strict sanitizers, ownership/static, x64, provenance and identical rebuild PASS. Core SHA256 99226a2d857323fe07199add98ed340b3db95e0a7935b19241aaeaf3bb2e5816. Vortex skipped; no game acceptance.
- 77afc95c08e08f73dc9ce19f2521a2476732d7c7 CI 49523596244/job 152469247057 full SUCCESS: ESR-014/031 seven malformed registry retirement observations reproduced; full extent and confirmed retirement PASS; 382/0/0, historical Lua/MCM, strict sanitizers, ownership/static, x64, provenance and identical rebuild PASS. Core SHA256 a7205fdd3973c49a2914e0908d7ef9e463ffddf4766882066e34dc99e39bd65c. Vortex skipped; no game acceptance.
- 706ffb35b61b50adafba8dc035c1cd459525c593 CI 49523775504/job 152469870170 full SUCCESS: ESR-031/042 nine owner chain/flags/CDO observations reproduced; normal and early null recovery PASS; 382/0/0, historical Lua/MCM, strict sanitizers, ownership/static, x64, provenance and identical rebuild PASS. Core SHA256 5598e607a2239d4c8df7e082e1c4dadffa756626b4021b4d804ecfe4d7796ad5. Vortex skipped; no game acceptance.
- ESR-023 f9bb57dbcdd682beb31f5a118eda2234b444094b CI 49524055334/job 152470859508 full SUCCESS: exact prior/current binding replay, 11 negative cases, valid zero serial and recovery PASS; all host gates PASS. Core SHA256 c1fea2876a5f99b5fcf49cfe982c0308c8ec027e73eb098f4b3843668e4bfbbd. Vortex skipped; no game acceptance.


Selected latest CI log:
```
2026-12-15T10:57:55.4916772Z BASELINE NEGATIVE REPRO: uncertain row identity discarded or overwritten without retirement evidence
2026-12-15T10:57:55.6891340Z PASS actual tracked row identity: uncertain observation retained; live recovery and proven retirement release
2026-12-15T10:57:55.8566707Z BASELINE NEGATIVE REPRO: uncertain row or slot metadata and torn null admitted by tracked-parent observation
2026-12-15T10:57:56.0385891Z PASS actual tracked-parent observation: checked repeated layout/identity, stable null and parent, reject uncertainty and recover
2026-12-15T10:57:57.7875904Z BASELINE NEGATIVE REPRO: malformed registry extent admitted as retired identity
2026-12-15T10:57:57.9717615Z PASS actual retirement proof: malformed initial/final extent and lost index reject, confirmed retirement retained
2026-12-15T10:58:00.5842338Z BASELINE NEGATIVE REPRO: unreadable flags/CDO or changed outer/class chain accepted as PDA owner
2026-12-15T10:58:00.7745542Z PASS actual PDA owner chain: checked flags/CDO, repeated outer/class chain, early-null and recovery
2026-12-15T10:58:01.3490613Z BASELINE NEGATIVE REPRO: binding admits malformed extent or changed index/class/size/flags after first observation
2026-12-15T10:58:01.5353957Z PASS actual binding extent: complete repeated registry/identity metadata, valid zero serial and recovery
2026-12-15T10:58:24.5785654Z PASS acceptance inventory: 382 observed cases (reviewed multiplicities); omitted, replaced, duplicated and empty streams rejected
2026-12-15T10:58:24.5802868Z AUDIT SUMMARY {'PASS': 382, 'FAIL': 0, 'ERROR': 0}
2026-12-15T10:58:24.6400368Z PASS historical Lua case inventory: 80 cases; omission/replacement/duplicate/empty rejected
2026-12-15T10:58:46.5179201Z STATIC_ANALYSIS probe.c: exit=0 findings=0
2026-12-15T10:58:47.5855466Z STATIC_ANALYSIS death_reader.c: exit=0 findings=0
2026-12-15T10:58:47.6090771Z STATIC_ANALYSIS asi_loader.c: exit=0 findings=0
2026-12-15T10:58:47.6327401Z STATIC_ANALYSIS ue4ss_loader.c: exit=0 findings=0
2026-12-15T10:59:02.1548503Z BINARY_SHA256 ESRNativeCore.dll c1fea2876a5f99b5fcf49cfe982c0308c8ec027e73eb098f4b3843668e4bfbbd c1fea2876a5f99b5fcf49cfe982c0308c8ec027e73eb098f4b3843668e4bfbbd
2026-12-15T10:59:02.1553693Z PASS same-toolchain clean rebuild byte identity (no runtime package)
```

## Remaining gates and tradeoffs
- Five source correction groups: uncertain row retention, stable parent observation, complete retirement extent, page ownership chain and shared binding validation. These are host-test results with synthetic read boundaries, not proof of actual UE lifetime or atomicity. Retain all prior evidence.
- The new checks can defer mount or geometry when identity is uncertain. Central binding now uses full headers and repeats index/class/size/flags; successful path has 16 checked reads vs 14 before by source inspection, not a game timing measurement. Need actual performance comparison and long session stress.
- ESR-004 original failing Steam dispatch, ESR-018 real name ownership/exception recovery, ESR-042 local-player authority and ESR-033 optional MCM fallback policy are not closed. Offline architectural review still open; do not treat these as waived or silently switch settings policy.
- T10/T11 actual Windows GOG/Steam ASI/UE4SS, original failed installation, 100 reloads/deaths, 2h+ soak, comparative frame times/memory/log/object growth remain unexecuted. Independent security and combined-work license gates unresolved. No package; no recommendation of withdrawn Battle Test 1.
- Next: source and evidence review of remaining context admission/commit lifecycle and unresolved architectural boundaries. Reasoning HIGH.
