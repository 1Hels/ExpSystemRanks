# ESR continued PDA/dispatcher lifecycle audit — 2026-12-15 07:19 UTC
**PRE-GAME ACCEPTANCE NOT COMPLETE. NO RUNTIME PACKAGE.**
Verified source/test SHA `33e2fa34ac1a8a6aa6443f2e63d8bbcc3b368f31`, CI 49486788787/job 152343365044. All four successive audit runs succeeded; 151 PASS / 0 FAIL / 0 ERROR independent audit each, extended regression suite, sanitizer corpus, AST ownership gate and fresh PE x64 cross-build. The new legacy-suite fixtures are separate from the 151-check count. Vortex workflow 49486788881 skipped. No actual game tests, no release.

| Item | Exact tested SHA | CI | Actual baseline/current evidence |
|---|---|---|---|
| ESR-031 mount | 96d41bf7d974e8e8031d91de0ca252b94d9e51e0 | 49486019690 | Old partial row duplicates and post-attach text failure falsely reports success; current actual ui_execute passes 19 individual stage failures/retries plus blocked cleanup, ambiguous add result, failed post-attach binding/update |
| ESR-014/031 geometry | c7e5e25101b0b1072493624dd0afabed6a34afde | 49486235947 | Old misses replaced SizeBox and can add +90 twice, replaces panel without tracking old parent; current retained per-binding target, retry, invalid sizes and same-page panel replacement pass |
| ESR-031 page candidate | 29f506cab7572953279e197fa0bc2a535bc37804 | 49486463761 | Old rejected candidate overwrites live binding, duplicate anchor silently wins; current checks before publication and refuses distinct observed anchor, preserves live state on refusal |
| ESR-042/033/045 completion | 33e2fa34ac1a8a6aa6443f2e63d8bbcc3b368f31 | 49486788787 | Old publishes rank and MCM after context lost; current actual dispatch_poll plus actual MCM report and UI marker, stale result/healthy result/rank-only conflict/overdue/queued-cancel controls pass |

All fixtures mock engine boundaries. No evidence that actual Unreal lifecycle or timing is equivalent to mock behavior. Earlier checkpoint and historical negative fixtures retained. Existing policy files checked against audit baseline `0ae54017c2b0f5265f32f8571d9ccd3a8f77f71e`: all five content and Git blob identities unchanged:
- mcm_policy.inc: 5db96579b52a7857fb02db8571862448087c9f43
- rank_policy.inc: 5d4461cc78dcc098929cf7698a8b1b85e5b0cf96
- locale_table.inc: 6311b67461451e1b3ca35b8f3b36d9d76cea5263
- death_policy.inc: ecfcd00b552bc87f742236857bc77cc8b4175fab
- named_catalog.inc: 065d0279db2b1957b6f5aa501c96e3f29e41d159

## Remaining pre-game work (not a game-only waiver)
- Complete anchor traversal and fallback registry consistency: observed conflicts rejected, but the fast tree path remains bounded and may conflate unreadable or truncated branches with absence; staged fallback needs further review of identity/growth across slices. Actual geometry restoration without explicit override evidence is not implemented; do not guess original override from desired height.
- ESR-004/018/029/042: checked available historical diagnostic materials; GameInstance metadata includes LocalPlayers, and historical probes can find multiple GameInstance objects. These observations do NOT establish current live engine→local-player→controller ownership or exact allocator/dispatcher ABI across both platforms; no raw private logs/addresses committed. Need verified evidence, no speculative native calls.
- ESR-039: integrated raw analytics verified; full worker/dispatcher/MCM/PDA transition and historical cross-version differential coverage still incomplete. Completion handoff fixture expands this, does not close it.
- ESR-007/032/033: shipped Blueprint command behavior, ambiguous legacy mapping and owner decision about rank writes under unverified MCM remain open. No automatic balance conversion.
- ESR-030: explicit F7 diagnostic pass still synchronous and requires separate review; timing budget not measured in game.
- ESR-037: independent security review and distribution license verification pending. No Daybreak scan launched; no explicitly requested Daybreak task or native scan context. Existing sanitized bounded corpus is not malware/fuzz-safety certification.
- Actual GOG/Steam × ASI/UE4SS exact binary matrix, original failing configs, real GC/FText lifetime, GPU fault causality, save/campaign transitions, MCM migrations, long-session memory and latency benchmarks remain BLOCKED by lack of running Windows game environment here. No Vortex ZIP gate until offline audit complete.

Battle Test 1 remains withdrawn. Stable branches untouched. Next focus: anchor traversal/diagnostic publication and historical differential tests; then remaining evidence-gated ABI and packaging/security review.
