#!/usr/bin/env python3
"""Guard the acceptance and build workflow trigger allowlists against their inputs.

`esr-quality-audit.yml` and `build-esr-asi.yml` run only when a push matches
their `on.push.paths`.  An omitted packaged asset, evidence input, acceptance
fixture or source-archive document silently bypasses the corresponding job.
This check evaluates the checked-in workflow patterns directly; it does not
simulate GitHub event delivery and does not prove runtime behavior.
"""
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
WORKFLOW = ROOT / ".github/workflows/esr-quality-audit.yml"
BUILD_WORKFLOW = ROOT / ".github/workflows/build-esr-asi.yml"

REQUIRED = {
    "acceptance harness": [
        "quality/audit_runtime.py",
        "quality/audit_coverage.py",
        "quality/audit_case_manifest.json",
        "quality/fixtures/dispatch_alpha2_admission.c",
    ],
    "legacy suite": [
        "ExpSystemRanks_ASI_2.4/Source/run_tests.sh",
        "ExpSystemRanks_ASI_2.4/Source/test_dispatch_publish.py",
        "quality/legacy_execution_manifest.json",
    ],
    "historical Lua": [
        "ExpSystemRanks_UE4SS_2.4/Stalker2/Binaries/Win64/ue4ss/Mods/ExpSystemRanks/Scripts/main.lua",
        "quality/lua_history_case_manifest.json",
    ],
    "MCM assets": [
        "ExpSystemRanks_2.0_and_2.1/ExpSystemRanks_2.1/MCM_Blueprint.txt",
        "ExpSystemRanks_2.0_and_2.1/ExpSystemRanks_2.1/MCM_Settings.csv",
        "ExpSystemRanks_ASI_2.4/Stalker2/Content/Paks/~mods/ExpSystemRanksMCMStalker2-Windows-NewContent.pak",
        "ExpSystemRanks_UE4SS_2.4/Stalker2/Content/Paks/~mods/ExpSystemRanksMCMStalker2-Windows-NewContent.pak",
    ],
    "distribution assets": [
        "ExpSystemRanks_ASI_2.4/Stalker2/Binaries/Win64/ESRIcons/1.png",
        "ExpSystemRanks_ASI_2.4/Stalker2/Binaries/Win64/DCR_platform.txt",
        "ExpSystemRanks_ASI_2.4/Stalker2/Binaries/Win64/ue4ss/Mods/ExpSystemRanks/Scripts/main.lua",
        "ExpSystemRanks_ASI_2.4/Stalker2/Content/Paks/~mods/ExpSystemRanksMCMStalker2-Windows-NewContent.utoc",
        "ExpSystemRanks_ASI_2.4/OOZ_COPYING.txt",
        "ExpSystemRanks_ASI_2.4/THIRD_PARTY_NOTICES.md",
    ],
    "source and policy": [
        "ExpSystemRanks_ASI_2.4/Source/probe.c",
        "ExpSystemRanks_ASI_2.4/Source/death_reader.c",
        "ExpSystemRanks_ASI_2.4/Source/asi_loader.c",
        "ExpSystemRanks_ASI_2.4/Source/ue4ss_loader.c",
        "ExpSystemRanks_ASI_2.4/Source/mcm_policy.inc",
    ],
    "release packaging": [
        "ExpSystemRanks_ASI_2.4/Source/package_alpha5.sh",
        "ExpSystemRanks_ASI_2.4/Source/package_source.sh",
        "quality/verify_staged_release.py",
    ],
    "release source documents": [
        "RELEASE-2.5.md",
        "CHANGELOG-2.5.md",
        "RELEASE-2.6.md",
        "CHANGELOG-2.6.md",
        "RELEASE-2.6.1.md",
        "CHANGELOG-2.6.1.md",
        "RELEASE-2.6.2.md",
        "CHANGELOG-2.6.2.md",
        "AGENTS.md",
    ],
    "evidence tools": [
        "quality/audit_legacy_coverage.py",
        "quality/audit_lua_history.py",
        "quality/audit_mcm_asset.py",
        "quality/audit_ownership.py",
        "quality/audit_static.py",
        "quality/audit_distribution.py",
        "quality/verify_vortex_archive.py",
        "quality/verify_source_archive.py",
        "quality/verify_build_marker.py",
        "quality/summarize_game_log.py",
        "quality/summarize_perf_log.py",
        "quality/Measure-ESRProcess.ps1",
        "quality/verify_ci_triggers.py",
        ".github/workflows/esr-quality-audit.yml",
    ],
}

# Inputs actually executed or packaged by build-esr-asi.yml.
BUILD_REQUIRED = {
    "acceptance harness": [
        "quality/audit_runtime.py",
        "quality/audit_coverage.py",
        "quality/audit_case_manifest.json",
        "quality/fixtures/dispatch_alpha2_admission.c",
        "quality/fixtures/progression_before_frame_recheck.c",
        "quality/fixtures/mutant_sid_weights.json",
    ],
    "provenance": [
        "quality/audit_distribution.py",
        "quality/verify_build_marker.py",
        "ExpSystemRanks_ASI_2.4/Source/adapter_provenance.h",
        "ExpSystemRanks_ASI_2.4/Source/probe.c",
    ],
    "staging": [
        "quality/verify_vortex_archive.py",
        "quality/verify_source_archive.py",
        "quality/verify_staged_release.py",
    ],
    "release source documents": [
        "RELEASE-2.5.md",
        "CHANGELOG-2.5.md",
        "RELEASE-2.6.md",
        "CHANGELOG-2.6.md",
        "RELEASE-2.6.1.md",
        "CHANGELOG-2.6.1.md",
        "RELEASE-2.6.2.md",
        "CHANGELOG-2.6.2.md",
        "AGENTS.md",
    ],
    "packaging inputs": [
        "ExpSystemRanks_ASI_2.4/Source/build.sh",
        "ExpSystemRanks_ASI_2.4/Source/run_tests.sh",
        "ExpSystemRanks_ASI_2.4/Source/package_alpha5.sh",
        "ExpSystemRanks_ASI_2.4/Source/package_source.sh",
        "ExpSystemRanks_ASI_2.4/Source/main.lua",
        "ExpSystemRanks_ASI_2.4/OOZ_COPYING.txt",
        "ExpSystemRanks_ASI_2.4/THIRD_PARTY_NOTICES.md",
        "ExpSystemRanks_ASI_2.4/README_RELEASE.txt",
        "ExpSystemRanks_ASI_2.4/Stalker2/Binaries/Win64/DCR_platform.txt",
        "ExpSystemRanks_ASI_2.4/Stalker2/Binaries/Win64/ESRIcons/1.png",
        "ExpSystemRanks_ASI_2.4/Stalker2/Content/Paks/~mods/ExpSystemRanksMCMStalker2-Windows-NewContent.pak",
        ".github/workflows/build-esr-asi.yml",
    ],
}


def parse_paths(text):
    start = text.index("  push:")
    block = text[start:text.index("permissions:", start)]
    return re.findall(r"^\s*-\s*'([^']+)'\s*$", block, re.M)


def glob_to_regex(pattern):
    out = []
    i = 0
    while i < len(pattern):
        ch = pattern[i]
        if ch == "*":
            if i + 1 < len(pattern) and pattern[i + 1] == "*":
                out.append(".*")
                i += 2
                if i < len(pattern) and pattern[i] == "/":
                    i += 1
            else:
                out.append("[^/]*")
                i += 1
        elif ch == "?":
            out.append("[^/]")
            i += 1
        else:
            out.append(re.escape(ch))
            i += 1
    return re.compile("^" + "".join(out) + "$")


def missing(patterns, required):
    compiled = [glob_to_regex(p) for p in patterns]
    return [entry for entry in required if not any(rx.match(entry[1]) for rx in compiled)]


def check(text, required):
    patterns = parse_paths(text)
    if not patterns:
        raise ValueError("workflow has no quoted on.push.paths entries")
    return patterns, missing(patterns, required)


def check_workflow(label, workflow_path, required):
    entries = [(group, path) for group, paths in required.items() for path in paths]
    actual_text = workflow_path.read_text(encoding="utf-8")
    try:
        patterns, absent = check(actual_text, entries)
    except ValueError as err:
        print(f"FAIL CI trigger coverage ({label}): {err}", flush=True)
        return 1
    if absent:
        print(f"FAIL CI trigger coverage ({label}): {len(absent)} inputs are not matched", flush=True)
        for group, path in absent:
            print(f"  MISSING {path} ({group})", flush=True)
        return 1

    # Positive control for the matcher itself, independent of the real list.
    exact = list(dict.fromkeys(path for _, path in entries))
    if missing(exact, entries):
        print(f"FAIL CI trigger coverage ({label}): exact-path positive control was not matched", flush=True)
        return 1

    # Negative control: a workflow with only one narrow path must be rejected.
    narrow = "on:\n  push:\n    paths:\n      - 'quality/audit_runtime.py'\npermissions:\n  contents: read\n"
    _, rejected = check(narrow, entries)
    if not rejected:
        print(f"FAIL CI trigger coverage ({label}): negative control was not rejected", flush=True)
        return 1

    print(
        f"PASS CI trigger coverage ({label}): {len(entries)} inputs matched by "
        f"{len(patterns)} patterns; exact-path positive control and narrow-path negative "
        f"control ({len(rejected)} missing) behaved as required",
        flush=True,
    )
    return 0


def main():
    status = check_workflow("quality-audit", WORKFLOW, REQUIRED)
    status |= check_workflow("build-release", BUILD_WORKFLOW, BUILD_REQUIRED)
    return 1 if status else 0


if __name__ == "__main__":
    sys.exit(main())
