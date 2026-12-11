# ExpSystemRanks 2.6 — release build

Owner approved preparation of release from Alpha 6. Tested runtime baseline: f00e683cfebfe76e37ebdf3ad72ee237cfbc47e2. The sole runtime code change is the version banner in probe.c; packaging and documentation are updated. Previous release 2.5 and all alpha branches are preserved.

## Runtime validation of Alpha 6
- Steam 2.1 (Anton's saves): XP 1393; initial stable confirmation 1.797s; row mount 31ms and layout completion 46ms from observed PDA active view. Earlier save restored 1391 XP; same-job layout successful again.
- GOG 2.1: row mount 46ms and same-job layout 62ms; 7 successive MCM generations followed by an eighth threshold change; new kill XP increments +80 three times; death count 233 to 234, penalty +100, rollback of unsaved +240 XP. Final game rank transition 3 to 2 verified RANK_SYNC_OK. Following death/reload, ready XP and same-job layout in 47ms from observed view.
- These are measured diagnostic intervals, not guaranteed frame or loading-screen latency. Actual loading completion event is not hooked. Steam/GOG game profiles confirmed; separate Alpha 6 UE4SS runtime matrix not demonstrated by the submitted logs. Both loaders share the native core. Final version-banner-only binary still needs a startup smoke test.
- Unknown layouts remain inactive. No formula or default balance changes in the final build. Tested saves/configurations are not exhaustive.

## Distribution
Install one Vortex edition, ASI or UE4SS, with its prerequisites. Log remains ExpSystemRanks.log. Separate matching sources. CI checks version, portable regression tests, Windows PE x64, archive layout and hashes. No Nexus publication or independent antivirus certification. As noted in RELEASE-2.5.md, independent security review and licensing confirmation remain pending; do not ignore security warnings. Review OOZ GPLv3-or-later obligations and permissions before public redistribution.
