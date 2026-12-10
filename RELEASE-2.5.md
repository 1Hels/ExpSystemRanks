# ExpSystemRanks 2.5 — release build

Owner approved release after RC2 smoke testing. Runtime baseline: 6924f5b1ffed07cc04da6eae27710ef9f6a9619d. Final runtime source changes: common log filename ExpSystemRanks.log, UE4SS message referring to it, and version banner. No change to XP, UI, discovery, synchronization or death logic.

| Platform | ASI | UE4SS |
| --- | --- | --- |
| GOG 2.1 | RC2 startup/reload passed | RC2 startup/reload passed |
| Steam 2.1 | RC2 startup/reload passed | RC2 startup/reload passed |

GOG ASI and Steam ASI ABI preflight 128/128, UE4SS preflight unverified but known layout accepted. Steam small saves use reference statistics fallback when semantic discovery is ambiguous. XP restored 24835 GOG and 534 Steam. Last Steam ASI: 2.28s retry intervals, Pawn detected to XP commit 3.64s; both UI rows mounted and 47 MCM settings detected. Prior alpha tests covered MCM recalculation, rank changes and death penalty. Fresh kills and active death penalty were not exercised in RC2 matrix. Final renamed-log build needs startup smoke verification. Unknown layouts remain inactive.

RC1 received Chrome Safe Browsing DANGEROUS verdict; precise reason unknown. RC2 game tests are not independent antivirus verification. Final binary hashes differ after compilation. Do not ignore security warnings. Independent security review and licensing confirmation remain pending for public distribution. No Nexus publication performed.

Historical Alpha 6 experimental opt-in documentation is obsolete: unknown address vectors are blocked in 2.5.
