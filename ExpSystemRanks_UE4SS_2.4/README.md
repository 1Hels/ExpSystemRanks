# ExpSystemRanks UE4SS 2.4

Public release 2.4 = tested internal 2.2.3 Auto Platform. No gameplay changes have been made for this source package.

## Contents
- `Stalker2/`: exact release Lua, icons, settings and cooked MCM resources.
- `Source/DeathReader/`: current native death reader, OOZ sources, build scripts and notices.
- `Source/ESRLive/`: source restoration manifest, build instructions and kernel32 import definition. The exact native.c is stored in the repository at commit c079e2c92c6ce7ab2de70574e82cff60c6f5bcbd, path Compatibility_22_Steam/native.c, blob d11178699b1a4ec7eeefa05ae3262bb2fff8d21a.
- `Source/Icons/`: original SVGs and generation script.

## Restore source files before uploading
Run `python Source/ESRLive/restore_sources.py --repo PATH_TO_LOCAL_GIT_CHECKOUT --online` from this folder. For a private repository set GH_TOKEN or GITHUB_TOKEN in the environment. The script verifies every file by Git blob SHA-1 and refuses mismatches. It does not modify the remote repository. Alternatively obtain native.c from the pinned commit URL below.

https://github.com/1Hels/ExpSystemRanks/blob/c079e2c92c6ce7ab2de70574e82cff60c6f5bcbd/Compatibility_22_Steam/native.c

The ESRLive source and unchanged catalogs/tests are not embedded in this ZIP except the kernel32 definition. Network access from the packaging environment was unavailable. The cooked MCM assets are included as shipped; editable Zone Kit Blueprint assets are not available in the local source archives.

## Build
Requires Python 3 and LLVM clang/lld-link. After restoring, run `python Source/ESRLive/build_native.py` and `python Source/DeathReader/build_native.py`. Copy their resulting DLLs into `Stalker2/Binaries/Win64/ue4ss/Mods/ExpSystemRanks/`. No fresh in-game test or full rebuild was performed for this source-only package. The SHA256 manifest describes original shipped files, not a guarantee of byte-identical compiler output.

Known issue: NPC categories may fall back to Unclassified NPC; this is unchanged from the release.
