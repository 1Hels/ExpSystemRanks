# ExpSystemRanks 2.5 — release preparation

Status: release baseline selected by owner; public publication pending security review and final platform validation.

Runtime source: 68844c48f0956e019b2a2b7229880d0dbe6fc77a (Alpha 24.1).
CI: https://github.com/1Hels/ExpSystemRanks/actions/runs/48426596294 (success).
No runtime changes or recompilation in this promotion. The internal log banner remains Alpha 24.1. The original archive bytes and filenames are retained for provenance.

| Edition | Original artifact | ZIP SHA-256 |
| --- | --- | --- |
| ASI | ESR-ASI-2.5-Alpha-24.1-Vortex.zip (16344178688) | 27fb1e57d11dd2d6159865c43a3ca95347ab9d5093c10a2f3c25ef6e27f082a3 |
| UE4SS | ESR-UE4SS-2.5-Alpha-24.1-Vortex.zip (16344223645) | 88fae949592591bd17c0ad5ed6d9d50c176241a31f20346b591c177fb34394b5 |

Shared ESRNativeCore.dll SHA-256: 372b00977dad1cf93140dc57b0fa84e3820058bee041aee9e8cc6d65478661c0.
Shared DCRNativeMultiASI.dll SHA-256: 7ba3ab6d0d947004b9a0007ffcf06a4ff0517f4f4e202e6f093f0556741adee4.

Original ZIPs independently checked against CI digests: CRC, per-file SHA-256 manifest, Vortex root, native PE x64, identical shared core. This is an integrity check, not an antivirus verdict.

GOG ASI Alpha 24.1 tested in game, including reloads and rank recovery. Owner confirmed acceptable PDA recovery speed. Previous iterations were tested on Steam and GOG; final exact-build four-configuration matrix is incomplete. Unknown game layouts remain unsupported.

RC1 was separately rebuilt from the same runtime logic with a different banner. Chrome Safe Browsing classified both RC1 archives DANGEROUS. Exact detection reason is unknown; independent malware assessment remains pending. Do not equate the absence of a warning for another build with security certification. Do not bypass security warnings. No RC1 binaries are included in this baseline selection. No public release or Nexus publication has been performed.
