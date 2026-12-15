#!/usr/bin/env python3
"""Separate cppcheck source screen; raw findings require human triage.
Not equivalent to Windows execution, UE ABI verification or malware certification.
Run against exact build translation units, including bundled C++ decoder.
"""
from pathlib import Path
import json
import subprocess
import tempfile
import xml.etree.ElementTree as ET
import sys

root=Path(__file__).resolve().parents[1]
src=root/"ExpSystemRanks_ASI_2.4"/"Source"
report={"commit":subprocess.check_output(["git","rev-parse","HEAD"],cwd=root,text=True).strip(),
        "scanner":subprocess.check_output(["cppcheck","--version"],text=True).strip(),
        "scope":"eight build translation units; Cppcheck Windows x64 model, not compiler or native runtime",
        "units":{}}
common=["cppcheck","--quiet","--xml","--xml-version=2","--error-exitcode=2",
        "--platform=win64","--enable=warning,performance,portability",
        "-D_WIN32","-D_WIN64","-D_MSC_VER=1930","-I"+str(src)]
units={
    "probe.c":("c","c11",[]),
    "death_reader.c":("c","c11",["-DDCR_BUILD_DLL"]),
    "asi_loader.c":("c","c11",[]),
    "ue4ss_loader.c":("c","c11",[]),
    "EmbeddedOozC.cpp":("c++","c++17",["-DDCR_FREESTANDING","-DNDEBUG"]),
    "ooz/kraken.cpp":("c++","c++17",["-DDCR_FREESTANDING","-DNDEBUG"]),
    "ooz/bitknit.cpp":("c++","c++17",["-DDCR_FREESTANDING","-DNDEBUG"]),
    "ooz/lzna.cpp":("c++","c++17",["-DDCR_FREESTANDING","-DNDEBUG"]),
}
def scan(path,language,standard,flags):
    cmd=common+["--language="+language,"--std="+standard]+flags+[str(path)]
    result=subprocess.run(cmd,cwd=src,capture_output=True,text=True,timeout=100)
    try:
        tree=ET.fromstring(result.stderr)
        findings=[{**e.attrib,"locations":[l.attrib for l in e.findall("location")]} for e in tree.findall("./errors/error")]
        valid=True
    except ET.ParseError:
        findings=[]
        valid=False
    return {"returncode":result.returncode,"xml_valid":valid,"findings":findings,
            "stdout":result.stdout,"stderr":result.stderr}
with tempfile.TemporaryDirectory() as tmp:
    control=Path(tmp)/"control.c"
    control.write_text("void f(void){int a[2];a[2]=1;}\n")
    report["control"]=scan(control,"c","c11",[])
    report["control_pass"]=report["control"]["xml_valid"] and report["control"]["returncode"]==2 and any(e.get("id")=="arrayIndexOutOfBounds" for e in report["control"]["findings"])
print("CPPCHECK_CONTROL",report["control_pass"],flush=True)
for path,(language,standard,flags) in units.items():
    try:
        v=scan(src/path,language,standard,flags)
    except subprocess.TimeoutExpired as e:
        v={"returncode":None,"xml_valid":False,"findings":[],"error":"analyzer timeout"}
    report["units"][path]=v
    print("CPPCHECK_UNIT",path,"exit",v["returncode"],"XML",v["xml_valid"],"findings",len(v["findings"]),flush=True)
    for finding in v["findings"]:
        print("CPPCHECK_FINDING",path,finding.get("severity"),finding.get("id"),finding.get("msg"),finding.get("locations"),flush=True)
    if not v["xml_valid"]:
        print(v.get("stderr",v.get("error","invalid XML")),flush=True)
report["screen_pass"]=report["control_pass"] and all(v["xml_valid"] and v["returncode"]==0 and not [f for f in v["findings"] if f.get("severity")!="information"] for v in report["units"].values())
(root/"quality/external-source-screen.json").write_text(json.dumps(report,indent=2)+"\n")
if not report["screen_pass"]:
    sys.exit("Separate source screening is not clean or incomplete; triage required.")
print("PASS bounded separate source screen; not an independent expert verdict.")
