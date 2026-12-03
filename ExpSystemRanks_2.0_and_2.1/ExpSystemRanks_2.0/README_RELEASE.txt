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
