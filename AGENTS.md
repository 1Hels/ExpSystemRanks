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

- Archive names (actual downloaded ZIP, not only chat labels) must use the full mod name, with spaces: ExpSystemRanks ASI <version>.zip, ExpSystemRanks UE4SS <version>.zip, and ExpSystemRanks <version> Source.zip. For prereleases include the alpha/RC designation. Do not abbreviate the mod name to ESR or append Vortex to the filename.
