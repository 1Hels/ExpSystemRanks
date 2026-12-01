ExpSystemRanks 2.0.0-beta.2 — private integration test

Install with Vortex. Disable ExpSystemRanks 1.x, all AnalyticsManagerProbe builds and other mods that change player ranks. UE4SS and existing MCM dependency remain required. Back up saves before testing. This beta can change the real game rank based on the new historical XP balance.

The native live reader automatically binds four managers after a player pawn is available. It reads core statistics every 250 ms, quests, time and map roughly every second. It publishes only a validated combined snapshot; temporary invalid/decreasing snapshots suspend the external API and rank changes until stable. No PDA or save-file polling is used for these XP sources. The original DCRNativeMulti.dll with embedded OOZ is unchanged, and the original death penalty preference is retained (default zero). Death counting continues to use CampaignsSave. The native reader is guarded for the previously tested executable layout, not a universal game-version compatibility layer.

Rewards: approved weighted mutant/NPC balance; headshot 4, stealth 6, knife 6, main quest 100, side/unknown completed quest 40, artifacts 60, anomalies 8, blueprint 40, repair 6, grenade 3, 1 per 2500 earned coupons, 2 per full hour, explored region 80, location 20, hub 40. Archeanomaly marker names excluded to avoid double exploration rewards. Separate hub/location records with same name earn both. Failed quests and phantoms earn zero. No old region counter is included. Unknown kill SID fallback stays 8; legacy unknownKill MCM control is not used by the validated native kill channel.

Existing cooked MCM UI is unchanged. Existing stalker and mutant settings scale their weighted aggregate (defaults 8 and 4 retain approved weights); other existing rates apply directly. New map rates can be changed through ESRSetXP location 20 and ESRSetXP hub 40. Separate graphical controls for these rates and per-species/per-band weights are not added in this beta. Rank thresholds, 18 language tables and PDA layout are retained. The native sources and all settings must be validated in the Windows game; offline tests are not gameplay tests.

Commands:
ESRLiveStatus — prints readiness and XP, writes a separate timestamped ExpSystemRanks_2.0_Beta2_YYYYMMDD_HHMMSS_NNNN.log in %LOCALAPPDATA%\Stalker2\Saved. The legacy live.log is a temporary latest snapshot; send the timestamped files. No need for amp_live_start or amp_map_start.
ESRLiveRebind — manual recovery/testing of native manager binding; not needed in normal operation.

Test: load ordinary save, wait for initialization, leave PDA closed and kill a known mutant or explore a new object; use ESRLiveStatus before and after. Then open PDA Statistics to verify both tiles and rank. Save and load an earlier save, wait for stabilization, run ESRLiveStatus again. Send native log and UE4SS log. Steam/Epic and full runtime integration not yet validated. Artifact rarity remains deferred; all found artifacts 60 XP at default settings.

Beta 2: validates actual widget parent/child attachment, retries UI creation with a 3-second discovery throttle, separates UI cadence and errors from XP calculation, writes only changed texts, records native QPC timings for bridge/rank/UI. Tested in mocked Lua widgets, not in the game. Existing repeated quest status behavior remains unchanged.
