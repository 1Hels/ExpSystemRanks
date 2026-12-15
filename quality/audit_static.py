#!/usr/bin/env python3
"""Compiler path-sensitive diagnostics for the actual four own C units.
No game execution, third-party decoder analysis or independent security verdict."""
from pathlib import Path
import json
import re
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[1]
src = root / "ExpSystemRanks_ASI_2.4" / "Source"
commit = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=root, text=True).strip()
units = {
    "probe.c": ["-funwind-tables"],
    "death_reader.c": ["-funwind-tables", "-DDCR_BUILD_DLL"],
    "asi_loader.c": [],
    "ue4ss_loader.c": [],
}
report = {"commit": commit, "scope": "own C translation units only",
          "toolchain": subprocess.check_output(["clang", "--version"], text=True).strip(),
          "units": {}, "limitations": ["no real Unreal or Windows execution",
          "no independent malware review", "third-party OOZ C++ not covered"]}
with tempfile.TemporaryDirectory() as tmp:
    for unit, flags in units.items():
        cmd = ["clang", "--analyze", "--target=x86_64-pc-windows-msvc",
               "-ffreestanding", "-fno-stack-protector",
               "-Wall", "-Wextra", "-Xanalyzer", "-analyzer-output=text",
               *flags, str(src / unit), "-o", str(Path(tmp) / (unit + ".txt"))]
        result = subprocess.run(cmd, cwd=src, text=True, capture_output=True)
        diagnostic = result.stdout + result.stderr
        findings = [line for line in diagnostic.splitlines()
                    if re.search(r":\s*(warning|error|fatal error):", line)]
        report["units"][unit] = {"returncode": result.returncode, "findings": findings,
                                 "diagnostics": diagnostic}
        print(f"STATIC_ANALYSIS {unit}: exit={result.returncode} findings={len(findings)}", flush=True)
        if diagnostic:
            print(diagnostic, flush=True)
report["pass"] = all(not v["returncode"] and not v["findings"] for v in report["units"].values())
(root / "quality/static-analysis-report.json").write_text(json.dumps(report, indent=2) + "\n")
if not report["pass"]:
    sys.exit("Static diagnostics require review; do not treat as accepted.")
print("PASS compiler static diagnostics for four own C translation units; not independent security review")
