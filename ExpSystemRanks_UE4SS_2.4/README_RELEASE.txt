ExpSystemRanks 2.0 — release build based on Beta 6.1 AutoMCM
Install as replacement for earlier ESR versions; remove standalone Cleaner/Inspector.
Requires compatible UE4SS and Mod Configuration Menu 2.0 for configuration.
Use only one rank-changing mod. Back up SaveGames before updating.
Live progression, 8 display ranks (4 engine ranks), 47 MCM settings, automatic legacy MCM migration.
The migration is guarded and does not require opening MCM; it removes only known legacy ESR IDs.
Normal game saving persists changes; older saves are checked again.
Artifact reward is flat by default; special enemy rewards are fixed.
GOG runtime tested by owner; Steam/Epic and other game builds not independently verified.
Release packaging: Lua version and diagnostic labels updated; DLLs and cooked assets unchanged.
Offline regression tests passed: test_beta.py, classification_test.py, test_ui.py, test_time.py, test_artifacts.py, test_migration.py.
IMPORTANT: Review THIRD_PARTY_NOTICES.md and obtain/confirm compatible licensing for the combined native death reader before public redistribution. OOZ GPLv3-or-later source and license are included in the separate source archive; publish corresponding source with the binary release if authorized. No new license is granted by this packaging step.

2.0.1 UI hotfix: deferred native StatsWeapon/StatsMutants sizing, verified height after a later layout pass, bounded retries, identity-aware caching, no cumulative resize. Existing +90 logical-unit adjustment retained. ESRLiveStatus includes LAYOUT result. Offline layout and regression tests pass; in-game visual verification pending.

2.0.2 UI warmup TEST: hidden native statistics page preparation, fast open fallback on existing 250ms callback, bounded discovery and sizing retries. No new timer or native DLL changes. If game creates the page only when opened or desired sizes are unavailable, mounting/sizing may still occur after opening. Offline tests passed; in-game verification pending.

2.2 UE4SS Edition: uses the same nine PNGs as ASI 1.0.1, under ue4ss/Mods/ExpSystemRanks/ESRIcons. Install as replacement for UE4SS 2.1; do not enable ASI Edition simultaneously. Existing native DLLs, cooked MCM assets and original XP/rank logic unchanged. In-game verification pending.
