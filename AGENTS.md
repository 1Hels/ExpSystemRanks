# Mandatory ESR project instructions (AGENTS.md)

Read this file before any change, build, packaging or delivery. These are owner requirements, not optional suggestions.

- Every playable test or release must be directly installable using Vortex. The actual downloadable ZIP must contain Stalker2/ at archive root, never a nested ZIP or an extra version/repository directory. ASI runtime: Stalker2/Binaries/Win64/ExpSystemRanksASI.asi and DCRNativeMultiASI.dll; include required icons and MCM assets in their existing game-relative paths. UE4SS runtime must use its appropriate mod paths.
- Keep source archives separate. Runtime archive must not contain source, build intermediates, old binaries or logs. Preserve required license notices.
- GitHub Actions artifact downloads must themselves be the installable ZIP: upload the staged directory CONTENTS, not a prebuilt ZIP. Validate the downloaded archive layout before delivering whenever accessible. No manual extraction or repacking by the owner.
- Always provide a direct download link in chat for the exact tested build. Check successful CI, artifact existence, commit SHA, required files, nonempty binaries, PE x64, archive root and hashes. Do not claim a build exists if not verified. Delete previous compiled binaries before compiling. Embed and verify version marker in the new binary and log. Stable log name: ExpSystemRanks.log.
- Use GitHub as canonical source and CI for compilation. Work in a dev branch; do not overwrite approved stable versions or publish to Nexus without owner approval.
- Primary manual test platform is GOG. Steam only for material changes to signatures/dispatch/platform compatibility and final release validation; avoid redundant switches. Reuse existing diagnostic logs for offline tests.
- ESR 2.5 target: one native core shared by ASI and UE4SS thin loader wrappers, not duplicated Lua logic. Dynamic address resolution, safe runtime layout validation, unified dispatch. Keep approved XP balance, ranks, death penalty, MCM, localization and PDA UI intact unless owner requests changes.
- Preserve working releases; clearly distinguish compile tests, offline tests and real game tests. No unsupported success claims. Investigate logs before asking owner to repeat a test. Keep updates concise and in Russian.

## Mandatory quality and acceptance gate (owner directive, 2026-12-15)

- Every development branch must carry forward `quality/DEFECT_REGISTER.md`,
  `quality/TEST_MATRIX.md`, `quality/ACCEPTANCE.md` and the audit harness.
  No deletion of old evidence; append entries or explicitly supersede them.
- Use durable ESR-NNN IDs. For every defect record symptom, affected version,
  environment, evidence (commit/log and exact event or line), root cause
  confidence, correction, regression test, all failed and passed attempts,
  and closure evidence. Distinguish reported, reproduced, fixed in source,
  host-tested, game-tested and verified on original failing configuration.
- Never mark an issue closed from successful compilation or a model of its
  logic. Exercise the actual production function, include a negative control,
  and preserve the fail-before/pass-after evidence. If actual UE behavior
  cannot be tested offline, explicitly mark that scenario blocked.
- Before a runtime change, read historical fixes, the current defect ledger,
  last accepted baseline and test results. Preserve balance, UI, platform
  guard, validated save behavior, old fixes and compatible packaging.
- Release requires green regression and acceptance checks, no open P0/P1
  affecting normal use, real-game GOG and Steam ASI/UE4SS matrix, failed-user
  configuration evidence or a demonstrated equivalent reproduction, fault
  recovery, performance and memory-growth checks. Explicit owner approval.
  A waiver must name risk/evidence and may not hide a failure.
- Keep a results log keyed to exact tested SHA/build, not just version name.
  Record negative, positive, skipped and blocked cases; do not overwrite
  earlier results. Do not publish raw user saves, logs, personal data or memory
  addresses to this public repository.
- Current audit baseline: `0ae54017c2b0f5265f32f8571d9ccd3a8f77f71e`.
  Alpha 2 is not accepted. Do not publish a new runtime artifact merely for
  changing documentation or to silence a failing audit test.

## Continuous audit gate clarification (owner directive, 2026-12-15)
- The instruction to continue without intermediate confirmation is a work-depth/cycle instruction, NOT permission to lower the acceptance gate or jump to packaging. Repeat review, negative reproduction, source correction, regression, independent re-review and coverage review until every available pre-game check is complete. A passing subset or a green CI is not sufficient. Record explicit blockers separately and do not classify unfinished offline work as game-only.
- Battle Test 1 (1d25bce672cd) was prematurely prepared and is WITHDRAWN from recommended game testing. Preserve its evidence, do not distribute/recommend it. No new runtime candidate while reproducible offline P0/P1 defects, unresolved offline architectural review or incomplete pre-game coverage remain. No automatic packaging from this audit branch. Release gate remains unchanged.
- End each execution report with exact verified results, outstanding blockers, next audit focus and recommended reasoning level (medium/high). Do not promise unbounded or background execution.
