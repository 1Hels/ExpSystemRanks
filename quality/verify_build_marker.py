#!/usr/bin/env python3
"""Verify the compiled core marker against its source provenance header.

The release workflow used to grep a hard-coded marker string.  That string can
silently drift from `adapter_provenance.h`, leaving either a broken release
check or a binary whose label disagrees with the artifact name.  This module
reads the version/stage from the single source header, verifies the bytes in
the built core, and can explicitly refuse packaging an `audit` stage build.

This is a build-label consistency check, not an ABI, game or release approval.
"""
import argparse
import json
import re
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_HEADER = ROOT / "ExpSystemRanks_ASI_2.4/Source/adapter_provenance.h"
MARKER = "ESR Native Core {version} {stage}"
VERSION_RE = re.compile(r'^#define\s+ESR_RUNTIME_VERSION\s+"([^"\r\n]+)"\s*$', re.M)
STAGE_RE = re.compile(r'^#define\s+ESR_BUILD_STAGE\s+"([^"\r\n]+)"\s*$', re.M)


def require(ok, message):
    if not ok:
        raise ValueError(message)


def read_provenance(header=DEFAULT_HEADER):
    path = Path(header)
    require(path.is_file(), f"provenance header not found: {path}")
    text = path.read_text(encoding="utf-8")
    versions = VERSION_RE.findall(text)
    stages = STAGE_RE.findall(text)
    require(len(versions) == 1,
            f"expected exactly one ESR_RUNTIME_VERSION, found {len(versions)}")
    require(len(stages) == 1,
            f"expected exactly one ESR_BUILD_STAGE, found {len(stages)}")
    version, stage = versions[0], stages[0]
    require(version, "empty ESR_RUNTIME_VERSION")
    require(stage, "empty ESR_BUILD_STAGE")
    return version, stage


def expected_marker(header=DEFAULT_HEADER):
    version, stage = read_provenance(header)
    return MARKER.format(version=version, stage=stage).encode(), version, stage


def verify(binary, header=DEFAULT_HEADER, forbid_stage=None):
    marker, version, stage = expected_marker(header)
    binary_path = Path(binary)
    require(binary_path.is_file(), f"binary not found: {binary_path}")
    data = binary_path.read_bytes()
    require(len(data) > 0, "binary is empty")
    require(marker in data,
            f"binary does not contain source marker {marker.decode()!r}")
    if forbid_stage is not None:
        require(stage.casefold() != forbid_stage.casefold(),
                f"build stage {stage!r} is not packageable for release")
    return {"binary": str(binary_path),
            "version": version,
            "stage": stage,
            "marker": marker.decode(),
            "marker_found": True}


def self_test():
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        header = tmp / "adapter_provenance.h"
        binary = tmp / "ESRNativeCore.dll"
        header.write_text(
            '#define ESR_RUNTIME_VERSION "9.9.9"\n'
            '#define ESR_BUILD_STAGE "Release Fixture"\n',
            encoding="utf-8")

        marker, version, stage = expected_marker(header)
        assert version == "9.9.9" and stage == "Release Fixture"
        binary.write_bytes(b"prefix\0" + marker + b"\0suffix")
        result = verify(binary, header)
        assert result["marker_found"] and result["stage"] == "Release Fixture"

        def reject(data=None, header_text=None, forbid_stage=None):
            if header_text is not None:
                header.write_text(header_text, encoding="utf-8")
            if data is not None:
                binary.write_bytes(data)
            try:
                verify(binary, header, forbid_stage=forbid_stage)
            except ValueError:
                return
            raise AssertionError("invalid build marker fixture accepted")

        reject(data=b"prefix\0ESR Native Core 9.9.9 Other\0suffix")
        reject(data=b"prefix\0ESR Native Core 9.9.8 Release Fixture\0suffix")
        reject(header_text='#define ESR_RUNTIME_VERSION "9.9.9"\n')
        reject(header_text='#define ESR_RUNTIME_VERSION "9.9.9"\n'
                           '#define ESR_BUILD_STAGE "Release Fixture"\n'
                           '#define ESR_BUILD_STAGE "Other"\n')
        header.write_text(
            '#define ESR_RUNTIME_VERSION "9.9.9"\n'
            '#define ESR_BUILD_STAGE "audit"\n',
            encoding="utf-8")
        audit_marker, _, _ = expected_marker(header)
        binary.write_bytes(audit_marker)
        reject(forbid_stage="audit")
        verify(binary, header)  # audit marker is valid for audit-only checks
    print("PASS build marker checker: source-derived version/stage, binary bytes, "
          "missing/mismatched/duplicate/forbidden-stage controls")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("--binary", type=Path)
    parser.add_argument("--header", type=Path, default=DEFAULT_HEADER)
    parser.add_argument("--forbid-stage")
    parser.add_argument("--github-output", type=Path)
    args = parser.parse_args()
    if args.self_test:
        try:
            self_test()
        except (ValueError, OSError, AssertionError) as err:
            parser.exit(1, f"FAIL build marker fixture: {err}\n")
        return
    if not args.binary:
        parser.error("--binary is required unless --self-test is used")
    try:
        report = verify(args.binary, args.header, forbid_stage=args.forbid_stage)
        if args.github_output:
            with open(args.github_output, "a", encoding="utf-8", newline="\n") as out:
                out.write(f"version={report['version']}\n")
                out.write(f"stage={report['stage']}\n")
    except (ValueError, OSError) as err:
        parser.exit(1, f"FAIL build marker: {err}\n")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    sys.exit(main())
