# ExpSystemRanks Native Death Reader 1.0

Source review package for the optional Native Death Reader used by ExpSystemRanks 1.0.15b (S.T.A.L.K.E.R. 2).

The main mod works independently. The optional native component reads the original campaign death counter for configurable XP penalties. It does not write to the game save. It reads CampaignsSave.sav under LOCALAPPDATA/Stalker2/Saved/{GOG,STEAM,EOS}/SaveGames. AUTO selects only a unique existing candidate; use DCR_platform.txt (GOG, STEAM or EOS) to resolve ambiguity, then restart the game. Game Pass is not supported. GOG tested by the author; Steam/EOS live testing pending.

The library starts a worker on request from Lua, reads local save data, validates CRC and size, invokes the bundled standalone ooz.exe with CREATE_NO_WINDOW to avoid console flashes, and parses campaign analytics. Temporary packed and raw files are created beside the DLL and normally deleted after processing; interrupted execution may leave them behind. A local status file reports campaign identifiers, death counts and errors to Lua. The native source contains no network operations. See BUILD.md for compilation and SHA256SUMS.txt for the binary hashes. main.lua is included to show integration with the optional component.

Third-party decoder: see THIRD_PARTY_NOTICES.md. The exact upstream binary match and corresponding source of the supplied OOZ executable remain unverified. Do not treat this package as proof of GPL compliance or a security certification.
