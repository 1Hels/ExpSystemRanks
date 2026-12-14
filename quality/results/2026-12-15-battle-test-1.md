# 2.6.1 Battle Test 1 — exact candidate acceptance (2026-12-15)

Runtime SHA: 1d25bce672cdbc0188c76a3e9aa0b03e90e9b35c. Parent runtime 036372034850. Candidate runtime diff from audited parent is only version log marker. No gameplay policy, XP balance, rank thresholds, localization, MCM policy, icons or Paks changed versus release/2.6 according to file comparison.

- Independent audit: https://github.com/1Hels/ExpSystemRanks/actions/runs/49410960246, job 152085799371, SUCCESS. 64 PASS / 0 FAIL / 0 ERROR, existing suite and fresh PE x64 cross-build PASS.
- Packaging: https://github.com/1Hels/ExpSystemRanks/actions/runs/49410960310, job 152085800289, SUCCESS. Legacy suite, independent audit 64/0/0, version marker, common log name, staged source archive audit 64/0/0, actual uploaded ZIP downloads, content comparison, CRC, PE x64, assets, root and digest verification PASS.
- Prior 3b5a3d9a4918 packaging passed but superseded before delivery because standalone source archive audit layout needed correction. Do not mix artifacts.

| Artifact | ID | Bytes | SHA256 |
|---|---:|---:|---|
| ASI | 16817163288 | 738490 | 107838469a962361078bf5d6df9471bfdf0d606b3705c46d6ce37bc8c85bd61a |
| UE4SS | 16817213293 | 739560 | e588ee1174bd48c8e21482df1e5079f21cc30ca6879ec8d5df605ea3429cb43f |
| Source | 16818890456 | 820790 | dc8c38faba795009cef8a44201e01a4a3360da62433f7f308fdfd1dfada32a5b |

Actual game tests: BLOCKED (no Windows game execution in CI). Controlled test candidate only, not public release. ESR-004 original failing Tick chain, ESR-010 genuinely hung running engine call, ESR-027 live FText/GC and memory, multi-source coherence, authoritative player context, full GOG/Steam matrix, failed-user configuration, independent security/license and performance evidence remain open. No P0/P1 closure based on host tests. Owner to use backup/noncritical save; stop and revert if crash or incorrect progression. See quality/BATTLE_TEST.md and quality/ACCEPTANCE.md.
