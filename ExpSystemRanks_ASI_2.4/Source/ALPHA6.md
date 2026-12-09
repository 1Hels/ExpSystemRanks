# ESR 2.5 Alpha 6 — experimental layout validation

Known GOG/Steam 2.1 address vectors retain their tested startup behavior. Addresses
are always discovered by signature. The new ABI preflight is logged on known
builds, and mandatory for unknown address vectors. It checks executable entry
heads, allocator Free, and sampled class/metaclass object-array backlinks before
allowing experimental initialization.

Unknown versions are disabled by default. For controlled testing only, set the
process environment variable ESR_ALLOW_UNKNOWN_LAYOUT=1 before launching the game.
This is not a compatibility guarantee: fixed statistics and UE reflection layouts
still require matching ABI, and runtime validation cannot prove semantic identity.
When using an unknown layout with death penalty enabled, explicitly set GOG or
STEAM or EOS in DCR_platform.txt; the reader will not guess even if a single save
file is present. Restart the game after changing platform.

No change to XP balance, rank thresholds, UI or MCM behavior on known builds.
Both editions use the same DLL. Restart the game between editions.
