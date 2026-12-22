#!/usr/bin/env python3
"""Offline build/asset provenance inventory. No runtime package created.

PASS here is not an independent malware review, permission to distribute,
or proof of cooked Blueprint execution. License approval remains a separate
owner gate; no license is assigned by this script.
"""
from pathlib import Path
from verify_build_marker import verify as verify_build_marker
import subprocess, hashlib, re, json, tempfile, time
root=Path(__file__).resolve().parents[1]
project=root/"ExpSystemRanks_ASI_2.4"
src=project/"Source"
win=project/"Stalker2/Binaries/Win64"
binaries=[
    win/"ExpSystemRanksASI.asi",
    win/"ESRNativeCore.dll",
    win/"DCRNativeMultiASI.dll",
    win/"ue4ss/Mods/ExpSystemRanks/Scripts/ESRBootstrap.dll",
]
def command(*args):
    return subprocess.check_output(args,cwd=root,text=True)
def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()
expected_exports={
    "ExpSystemRanksASI.asi":set(),
    "ESRNativeCore.dll":{"ESR_Start","ESR_StartWithEdition","ESR_Status"},
    "DCRNativeMultiASI.dll":{"esr_death_read","esr_death_error","esr_death_reset","esr_death_set_platform"},
    "ESRBootstrap.dll":{"luaopen_ESRBootstrap"},
}
# Compare to declared build inputs, not an arbitrary DLL allowlist alone.
imports={}
for name in ("kernel32","user32","ntdll","msvcrt"):
    lines=(src/(name+".def")).read_text().splitlines()
    imports[name+".dll"]={l.strip().split()[0] for l in lines[lines.index("EXPORTS")+1:] if l.strip()}
imports["esrnativecore.dll"]=expected_exports["ESRNativeCore.dll"]
imports["dcrnativemultiasi.dll"]=expected_exports["DCRNativeMultiASI.dll"]
report={"commit":command("git","rev-parse","HEAD").strip(),"binaries":{},"assets":{}}
for path in binaries:
    assert path.is_file() and path.stat().st_size>0,path
    assert "PE32+" in command("file",str(path)) and "x86-64" in command("file",str(path)),path
    export_text=command("llvm-readobj","--coff-exports",str(path))
    exports=set(re.findall(r"^\s*Name:\s*(\S+)",export_text,re.M))
    assert exports==expected_exports[path.name],(path.name,exports)
    imported={}
    library=None
    for line in command("llvm-readobj","--coff-imports",str(path)).splitlines():
        m=re.match(r"\s*Name:\s*(\S+)",line)
        if m:
            library=m.group(1).lower()
            assert library in imports,(path.name,library)
            imported[library]=[]
        m=re.match(r"\s*Symbol:\s*(\S+)",line)
        if m:
            symbol=m.group(1)
            assert library and symbol in imports[library],(path.name,library,symbol)
            imported[library].append(symbol)
    assert imported,path
    report["binaries"][path.name]={"sha256":digest(path),"exports":sorted(exports),"imports":imported}
assert "ESR_StartWithEdition" in report["binaries"]["ExpSystemRanksASI.asi"]["imports"]["esrnativecore.dll"]
assert "dcrnativemultiasi.dll" in report["binaries"]["ESRNativeCore.dll"]["imports"]
reader_imports=set(sum(report["binaries"]["DCRNativeMultiASI.dll"]["imports"].values(),[]))
assert not reader_imports.intersection({"WriteFile","MoveFileExW","VirtualProtect","ReadProcessMemory","CreateThread","LoadLibraryExW","GetProcAddress"})
verify_build_marker(win/"ESRNativeCore.dll", src/"adapter_provenance.h")
core=(win/"ESRNativeCore.dll").read_bytes()
assert b"ESR_LOG_FILE=ExpSystemRanks.log" in core
assert "Win64/ExpSystemRanks.log" in (src/"main.lua").read_text()
print("PASS four x64 binaries, exact exports, declared import set, read-only reader import restriction, version/log markers",flush=True)
# Production is dynamic-only: known executable profiles and exact FText bodies
# are test fixtures only and must not be compiled into the runtime core.
known_markers=[
    b"PROFILE GOG 2.1 layout", b"PROFILE STEAM 2.1 layout", b"PROFILE STEAM 2.1.1 layout",
    b"TIME_LAYOUT_REFERENCE_FALLBACK", b"ANALYTICS_KNOWN_REFERENCE_PINNED",
    b"ANALYTICS_REFERENCE_CORROBORATED_AMBIGUITY", b"ANALYTICS_REFERENCE_FALLBACK",
    b"OPAQUE_CHAIN_REFERENCE_CONFIRMED", b"TABLE_LAYOUT_REFERENCE_FALLBACK",
]
for marker in known_markers:
    assert marker not in core, marker
fixture=(src/"test_known_text_profiles.h").read_text(encoding="utf-8")
bodies=re.findall(r'static const unsigned char (text_(?:init|convert|destroy)_bytes(?:_[0-2])?)\[\]=\{([^}]+)\}',fixture)
assert len(bodies)==7, len(bodies)
for name, body in bodies:
    data=bytes(int(x,16) for x in body.split(","))
    assert len(data) in (67,192,270) and data not in core, name
print("PASS production core contains no known-profile labels, legacy known-layout markers or exact FText reference bodies",flush=True)
# Confirm required installation inputs are present, without staging any ZIP.
for i in range(1,10):
    path=win/"ESRIcons"/(str(i)+".png")
    assert path.is_file() and path.read_bytes().startswith(b"\x89PNG\r\n\x1a\n"),path
    report["assets"][str(path.relative_to(project))]=digest(path)
paks=project/"Stalker2/Content/Paks"
files=[p for p in paks.rglob("*") if p.is_file()]
for ext in (".pak",".utoc",".ucas"):
    assert any(p.suffix.lower()==ext and p.stat().st_size for p in files),ext
for path in files:
    assert path.stat().st_size,path
    report["assets"][str(path.relative_to(project))]=digest(path)
print("PASS nine PNG icon inputs and cooked package components present (not asset execution)",flush=True)
copying=(project/"OOZ_COPYING.txt").read_text()
notices=(project/"THIRD_PARTY_NOTICES.md").read_text()
kraken=(src/"ooz/kraken.cpp").read_text()
assert "GNU GENERAL PUBLIC LICENSE" in copying and "Version 3" in copying
assert "Powzix" in notices and "GPL" in notices and "Copyright (C) 2016, Powzix" in kraken
assert (project/"THIRD_PARTY_NOTICES.md").read_bytes() == (src/"THIRD_PARTY_NOTICES.md").read_bytes(), "notice copies differ"
support=[project/"OOZ_COPYING.txt", project/"THIRD_PARTY_NOTICES.md", win/"DCR_platform.txt",
         win/"ue4ss/Mods/ExpSystemRanks/Scripts/main.lua", win/"ue4ss/Mods/ExpSystemRanks/enabled.txt"]
assert all(p.is_file() for p in support)
assert (win/"ue4ss/Mods/ExpSystemRanks/Scripts/main.lua").read_bytes() == (src/"main.lua").read_bytes()
assert all(p.stat().st_size for p in support if p.name != "enabled.txt")
report["support_files"]={str(p.relative_to(project)):digest(p) for p in support}
print("PASS exact support file and notice provenance inventory",flush=True)
report["license"]={"ooz_text_and_notice_present":True,"combined_work_approval":"BLOCKED_NOT_ESTABLISHED","independent_security_review":"BLOCKED_NOT_ESTABLISHED"}
# Inventory names only; cooked package tokens do not establish Blueprint control flow.
tracked=command("git","ls-files").splitlines()
report["mcm_authoring_candidates"]=[x for x in tracked if "mcm" in x.lower() and x.lower().endswith((".uasset",".uproject",".umap",".json",".lua"))]
print("MCM_AUTHORING_CANDIDATES",json.dumps(report["mcm_authoring_candidates"],ensure_ascii=False),flush=True)
print("LICENSE_BLOCKED combined-work licensing/permissions; SECURITY_BLOCKED independent review",flush=True)
# Two clean builds in one toolchain environment. This tests deterministic
# output within this CI job, not cross-toolchain reproducibility.
first={p.name:digest(p) for p in binaries}
for path in binaries:
    path.unlink()
time.sleep(2)
subprocess.run(["bash",str(src/"build.sh")],cwd=root,check=True)
second={p.name:digest(p) for p in binaries}
report["clean_rebuild"]={"first":first,"second":second,"identical":first==second}
(root/"quality/distribution-inventory.json").write_text(json.dumps(report,indent=2,ensure_ascii=False)+"\n")
for name in first:
    print("BINARY_SHA256",name,first[name],second[name],flush=True)
assert first==second,"two clean builds differ; investigate before distribution"
print("PASS same-toolchain clean rebuild byte identity (no runtime package)",flush=True)
