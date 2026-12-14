#!/usr/bin/env python3
"""Verify the ZIP actually served by GitHub, not merely a local staging ZIP."""
import hashlib
from pathlib import Path, PurePosixPath
import struct
import sys
import zipfile

archive, stage, edition, digest = sys.argv[1:]
archive, stage = Path(archive), Path(stage)
def sha(stream):
    h = hashlib.sha256()
    for chunk in iter(lambda: stream.read(1024 * 1024), b""):
        h.update(chunk)
    return h.hexdigest()
with archive.open("rb") as f:
    actual_digest = sha(f)
if digest:
    assert actual_digest == digest.removeprefix("sha256:").lower(), "uploaded archive SHA256 mismatch"
expected = {}
for path in stage.rglob("*"):
    assert not path.is_symlink(), path
    if path.is_file():
        expected[path.relative_to(stage).as_posix()] = path

with zipfile.ZipFile(archive) as z:
    seen = set()
    actual = set()
    for info in z.infolist():
        name = info.filename
        p = PurePosixPath(name)
        assert name and "\\" not in name and not p.is_absolute() and ".." not in p.parts, name
        assert name not in seen, ("duplicate", name)
        seen.add(name)
        if info.is_dir():
            continue
        assert name in expected, ("unexpected", name)
        actual.add(name)
        assert info.file_size == expected[name].stat().st_size, name
        with z.open(info) as a, expected[name].open("rb") as b:
            assert sha(a) == sha(b), ("content mismatch", name)
    assert actual == set(expected), ("missing", sorted(set(expected)-actual))
    assert z.testzip() is None
    if edition != "source":
        win = "Stalker2/Binaries/Win64/"
        required = {win+"ESRNativeCore.dll",win+"DCRNativeMultiASI.dll"}
        required.add(win+"ExpSystemRanksASI.asi" if edition=="asi" else win+"ue4ss/Mods/ExpSystemRanks/Scripts/ESRBootstrap.dll")
        native = {n for n in actual if n.lower().endswith((".dll",".asi"))}
        assert native == required, ("incorrect native files",native)
        for n in required:
            data=z.read(n)
            assert len(data)>64 and data[:2]==b"MZ", n
            offset=struct.unpack_from("<I",data,0x3c)[0]
            assert offset+26<=len(data) and data[offset:offset+4]==b"PE\0\0", n
            assert struct.unpack_from("<H",data,offset+4)[0]==0x8664, n
            assert struct.unpack_from("<H",data,offset+24)[0]==0x20b, n
            assert struct.unpack_from("<H",data,offset+22)[0]&0x2000, n
        assert b"ESR Native Core 2.6.1 Battle Test 1; audited recovery" in z.read(win+"ESRNativeCore.dll")
        assert any(n.startswith(win+"ESRIcons/") for n in actual)
        assert any(n.startswith("Stalker2/Content/Paks/") and n.endswith(".pak") for n in actual)
        assert {"SHA256SUMS_RUNTIME.txt","BUILD_PROVENANCE.txt","OOZ_COPYING.txt","THIRD_PARTY_NOTICES.md"} <= actual
        assert all(not n.lower().endswith((".zip",".log",".obj",".c",".cpp",".h")) for n in actual)
        if edition=="ue4ss":
            assert win+"ue4ss/Mods/ExpSystemRanks/Scripts/main.lua" in actual
            assert win+"ue4ss/Mods/ExpSystemRanks/enabled.txt" in actual
        else:
            assert not any(n.startswith(win+"ue4ss/") for n in actual)
    else:
        assert all(not n.lower().endswith((".dll",".asi",".obj",".log",".zip")) for n in actual)
        assert {"Source/probe.c","quality/DEFECT_REGISTER.md","quality/TEST_MATRIX.md","quality/ACCEPTANCE.md"} <= actual
print(f"ARTIFACT ZIP VERIFIED {edition}: files={len(actual)} SHA256={actual_digest}")
