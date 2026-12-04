from pathlib import Path
import shutil, hashlib
root=Path("ExpSystemRanks_UE4SS_2.2/ExpSystemRanks_UE4SS_2.2")
out=Path("vortex-package")
names=["CHANGELOG_2.0.1.txt","CHANGELOG_2.0.2.txt","CHANGELOG_2.2.txt","OOZ_COPYING.txt","README_RELEASE.txt","TEST_RESULTS_2.2.txt","THIRD_PARTY_NOTICES.md"]
for name in names:
    out.mkdir(exist_ok=True)
    shutil.copy2(root/name,out/name)
shutil.copytree(root/"Stalker2",out/"Stalker2")
dll=Path("Stalker2/Binaries/Win64/ue4ss/Mods/ExpSystemRanks/ESRLive.dll")
assert hashlib.sha1(b"blob "+str((root/dll).stat().st_size).encode()+b"\0"+(root/dll).read_bytes()).hexdigest()=="451f4f8d327e7b0edaac3fb1f67ea9586bb64385"
shutil.copy2("Compatibility_22_Steam/ESRLive.dll",out/dll)
files=[p.relative_to(out) for p in out.rglob("*") if p.is_file()]
assert len(files)==27,files
assert [p for p in files if (out/p).read_bytes()!=(root/p).read_bytes()]==[dll]
print("Verified 27 original paths; only ESRLive.dll changed.")
(out/"COMPATIBILITY_TEST_2.2.1.txt").write_text("Experimental Steam/GOG compatibility build based on UE4SS 2.2. Runtime not yet verified. Original changelogs and test results describe baseline only. Install in Vortex instead of 2.2, not alongside it.\n")
