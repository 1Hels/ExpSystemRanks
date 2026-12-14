-- Only loads the native ESR core. No XP, MCM, UI or polling logic in Lua.
local ok, err = pcall(require, "ESRBootstrap")
if not ok then
    print("[ESR] Native bootstrap load failed: " .. tostring(err) .. "\n")
else
    print("[ESR] Native bootstrap invoked (not a readiness check); see Win64/ExpSystemRanks.log\n")
end
