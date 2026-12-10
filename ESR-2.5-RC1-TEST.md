# ExpSystemRanks 2.5 RC1 — release validation
Baseline: Alpha 24.1, commit 68844c48f0956e019b2a2b7229880d0dbe6fc77a. Owner confirmed acceptable PDA recovery speed. RC1 changes the version marker and CI packaging labels only; gameplay and runtime scheduling are unchanged.

Supported test targets: S.T.A.L.K.E.R. 2 patch 2.1, Steam and GOG. Other executable layouts are not certified; unknown address vectors stop active ESR. Native structure offsets remain partially fixed. ASI and UE4SS editions are alternatives, not simultaneous installations. Their core and death-reader DLLs must match.

## Test matrix
| Platform | ASI | UE4SS |
| --- | --- | --- |
| GOG | pending | pending |
| Steam | pending | pending |

Use an existing save and back up saves/settings. Install one edition at a time through Vortex. A compatible loader and MCM are external prerequisites. Test at least one full event sequence on GOG ASI: note XP, kill a mutant of known reward, observe increment, verify a rank threshold change in MCM, reload a save, reopen PDA, verify death penalty against an actual death on a disposable save and reset temporary settings. Check the other three configurations for startup, XP, icons/layout, one MCM change and reload. Record log per configuration. An optional actual artifact or quest reward test is useful if readily available; earlier historical XP recomputations are not proof of new event capture. Never require deaths on an ironman save.

Acceptance: no unexpected XP drift, correct rank and PDA recovery, no crashes attributable to ESR, no unexplained errors, expected loader behavior. Capture ESR Native Core 2.5 RC1 banner, discovery and ABI outcomes, XP and rank results, UI row/layout success, and reload timing. Confirm browser download behavior separately; no claim of antivirus certification. Do not publish until owner approves.
