#!/usr/bin/env python3
"""Verify normal legacy suite invocation inventory via the actual Bash trace.

Checks command admissions and script exit, not internal assertion coverage.
Compiler invocations are not tests. The optional CLI corpus test is covered
by the independent mandatory run_save_audit.sh step, not counted here.
"""
from pathlib import Path
from collections import Counter
import json
import os
import shlex
import subprocess
import tempfile

root=Path(__file__).resolve().parents[1]
suite=root/"ExpSystemRanks_ASI_2.4/Source/run_tests.sh"
contract=json.loads((root/"quality/legacy_execution_manifest.json").read_text())
expected=Counter(contract["executions"])
if sum(expected.values())!=contract["total"]:
    raise RuntimeError("invalid legacy execution manifest")

def inventory(trace):
    observed=[]
    build_dir=None
    for line in trace.splitlines():
        # Top-level commands only; ignore command substitutions.
        if not line.startswith("+ "):
            continue
        words=shlex.split(line[2:])
        if not words:
            continue
        if words[0].startswith("b=/"):
            build_dir=Path(words[0][2:])
        elif len(words)==2 and words[0]=="python3" and words[1].startswith("test_") and words[1].endswith(".py"):
            observed.append(words[1])
        elif len(words)==1 and build_dir is not None:
            path=Path(words[0])
            if path.parent==build_dir and path.name.startswith("test_"):
                observed.append(path.name)
    return observed

def differences(observed):
    actual=Counter(observed)
    return {"missing":dict(expected-actual),"extra":dict(actual-expected)}

def rejected(observed):
    return any(differences(observed).values())

with tempfile.TemporaryFile(mode="w+") as trace:
    env=os.environ.copy()
    env["BASH_XTRACEFD"]=str(trace.fileno())
    # Bash uses its default '+ ' prefix in the noninteractive child.
    run=subprocess.run(["bash","-x",str(suite)],cwd=root,env=env,pass_fds=(trace.fileno(),))
    trace.seek(0)
    observed=inventory(trace.read())

errors=differences(observed)
controls=False
if len(observed)>1:
    other=next((x for x in observed if x!=observed[0]),None)
    controls=other is not None and all(rejected(v) for v in (
        observed[1:],observed[1:]+[other],observed+observed[:1],[]))
report={
    "commit":subprocess.check_output(["git","rev-parse","HEAD"],cwd=root,text=True).strip(),
    "returncode":run.returncode,"observed":observed,"coverage_errors":errors,
    "negative_controls_pass":controls
}
(root/"quality/legacy-coverage-report.json").write_text(json.dumps(report,indent=2)+"\n")
if run.returncode or any(errors.values()) or not controls:
    raise RuntimeError("legacy suite or reviewed execution inventory failed: "+json.dumps(errors))
print(f"PASS legacy execution inventory: {len(observed)} reviewed top-level test invocations; omitted, replaced, duplicated and empty streams rejected",flush=True)
