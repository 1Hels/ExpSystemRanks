#!/usr/bin/env python3
"""Pin the historical authoring evidence and cooked asset identities.
This is source/byte provenance, not proof of Blueprint compilation or invocation."""
from pathlib import Path
import csv
import hashlib
import re

root = Path(__file__).resolve().parents[1]
historical = root / "ExpSystemRanks_2.0_and_2.1"
archive = historical / "ExpSystemRanks_2.1"
source = root / "ExpSystemRanks_ASI_2.4" / "Source"

def blob(path):
    data = path.read_bytes()
    return hashlib.sha1(f"blob {len(data)}\0".encode() + data).hexdigest()

graph = archive / "MCM_Blueprint.txt"
assert blob(graph) == "d89272cd15a9e86d67474d3935f11e8d21930892"
assert blob(historical / "ExpSystemRanks_2.0" / graph.name) == blob(graph)
csv_path = archive / "MCM_Settings.csv"
assert blob(csv_path) == "6490be7101519214fe07967ee335f41f63304e7e"
assert blob(historical / "ExpSystemRanks_2.0" / csv_path.name) == blob(csv_path)
text = graph.read_text(encoding="utf-8-sig")
with csv_path.open(encoding="utf-8-sig", newline="") as stream:
    rows = list(csv.DictReader(stream))
assert len(rows) == 47 and len({r["Setting ID"] for r in rows}) == 47
commands = re.findall(r'DefaultValue="([^"]*(?:ESRSetXP|ESRSetRankThreshold|ESRSetDeathPenalty)[^"]*)"', text)
commands = [s.strip() for s in commands]
assert len(re.findall(r'MemberName="ExecuteConsoleCommand"', text)) == 47
assert len(commands) == len(set(commands)) == 47
assert set(commands) == {row["Command prefix"].strip() for row in rows}
assert sum(s.startswith("ESRSetRankThreshold ") for s in commands) == 7
assert sum(s.startswith("ESRSetXP ") for s in commands) == 39
assert commands.count("ESRSetDeathPenalty") == 1
native = (source / "mcm_policy.inc").read_text()
ids = re.findall(r'"([^"]+)"', re.search(r'mcm_ids\[\]\s*=\s*\{([^}]+)\}', native).group(1))
rates = [int(x) for x in re.search(r'rates\[\]\s*=\s*\{([^}]+)\}', native).group(1).split(",")]
assert len(ids) == len(set(ids)) == len(rates) == 47
assert dict(zip(ids, rates)) == {row["Setting ID"]: int(row["Default"]) for row in rows}
print("PASS historical 2.0/2.1 exact graph + CSV; 47 distinct command prefixes, 47 native IDs/defaults agree")
assets = {
    "NewContent.pak": "9fd40d7de1bdf862ea81743d66ab443ab793a8a1",
    "NewContent.ucas": "8313eba7abc7e41eedaa7000ddec8edc5f33b596",
    "NewContent.utoc": "077ee8557e60acaf700a42547607c660bbe27da5",
    "OverrideContent.pak": "168dfdc97420dca338a3d73fa20010bf77e46ddc",
    "OverrideContent.ucas": "e91688786b61964e23776742666192c1453a5055",
    "OverrideContent.utoc": "5f78d48cca155c0c9a85b506e316e3ff275117d0",
}
editions = [historical / "ExpSystemRanks_2.0", archive,
            root / "ExpSystemRanks_ASI_2.4", root / "ExpSystemRanks_UE4SS_2.4"]
for edition in editions:
    for suffix, expected in assets.items():
        path = edition / "Stalker2" / "Content" / "Paks" / "~mods" / ("ExpSystemRanksMCMStalker2-Windows-" + suffix)
        assert blob(path) == expected, str(path)
print("PASS all 24 cooked resource blob identities against pinned 2.0/2.1 assets")
print("BLOCKED: actual authored-to-cooked chain and in-game Blueprint command behavior; static equality is not runtime proof")
