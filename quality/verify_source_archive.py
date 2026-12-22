#!/usr/bin/env python3
"""Check corresponding-source archive against exact tracked Git inputs.

No archive is created except inert self-test fixtures. This is a byte and
layout comparison, not a conclusion about licensing or source completeness.
"""
import argparse
import hashlib
import json
import re
import subprocess
import tempfile
import zipfile
from pathlib import Path

PROJECT = "ExpSystemRanks_ASI_2.4/"
ROOT_FILES = {"RELEASE-2.5.md", "CHANGELOG-2.5.md",
              "RELEASE-2.6.md", "CHANGELOG-2.6.md",
              "RELEASE-2.6.1.md", "CHANGELOG-2.6.1.md",
              "RELEASE-2.6.2.md", "CHANGELOG-2.6.2.md", "AGENTS.md"}
PROJECT_FILES = {"OOZ_COPYING.txt", "THIRD_PARTY_NOTICES.md", "README_RELEASE.txt",
                 "Stalker2/Binaries/Win64/DCR_platform.txt"}
PREFIXES = ("Source/", "Stalker2/Binaries/Win64/ESRIcons/",
            "Stalker2/Content/Paks/")
REQUIRED = ROOT_FILES | PROJECT_FILES | {
    "Source/build.sh", "Source/ooz/COPYING", "Source/main.lua",
    "Source/THIRD_PARTY_NOTICES.md", "Source/run_tests.sh",
}
FORBIDDEN = {".dll", ".asi", ".obj", ".exe", ".log", ".zip", ".7z",
             ".sav", ".pdb", ".pyc"}
COMMIT = re.compile(r"[0-9a-f]{40}")


def require(ok, message):
    if not ok:
        raise ValueError(message)


def archive_name(path):
    if path in ROOT_FILES:
        return path
    if path.startswith(PROJECT):
        relative = path[len(PROJECT):]
        if relative in PROJECT_FILES or relative.startswith(PREFIXES):
            return relative
    return None


def source_inventory(root, commit):
    require(bool(COMMIT.fullmatch(commit)), "full expected SHA required")
    resolved = subprocess.check_output(
        ["git", "-C", str(root), "rev-parse", "--verify", commit + "^{commit}"],
        text=True).strip()
    require(resolved == commit, "commit mismatch")
    raw = subprocess.check_output(
        ["git", "-C", str(root), "ls-tree", "-r", "-z", "-l", commit])
    expected = {}
    seen = set()
    for entry in raw.split(b"\0"):
        if not entry:
            continue
        header, path = entry.split(b"\t", 1)
        mode, kind, oid, size = header.decode("ascii").split()
        name = archive_name(path.decode("utf-8"))
        if name is None:
            continue
        require(kind == "blob" and mode in ("100644", "100755"),
                "non-regular source member")
        require(Path(name).suffix.lower() not in FORBIDDEN,
                "unexpected compiled or generated source input")
        require(name.casefold() not in seen, "duplicate source mapping")
        seen.add(name.casefold())
        expected[name] = {"git_blob": oid, "size": int(size)}
    require(REQUIRED <= expected.keys(), "required source input missing")
    require(any(n.startswith(PREFIXES[1]) for n in expected), "icons missing")
    require(any(n.startswith(PREFIXES[2]) for n in expected), "cooked assets missing")
    return expected


def blob_hash(data):
    return hashlib.sha1(f"blob {len(data)}\0".encode() + data).hexdigest()


def verify(path, expected):
    with zipfile.ZipFile(path) as z:
        names = set()
        seen = set()
        for member in z.infolist():
            name = member.filename
            clean = name.rstrip("/")
            require(clean and all(p not in ("", ".", "..") for p in clean.split("/"))
                    and "\\" not in name and ":" not in name,
                    "invalid archive member")
            require(clean.casefold() not in seen, "duplicate archive member")
            seen.add(clean.casefold())
            if member.is_dir():
                require(any(n.startswith(clean + "/") for n in expected),
                        "unexpected directory")
                continue
            require(name in expected, "unexpected file in source archive")
            record = expected[name]
            require(member.file_size == record["size"], "source size mismatch")
            digest = hashlib.sha1(f"blob {member.file_size}\0".encode())
            with z.open(member) as stream:
                for chunk in iter(lambda: stream.read(1024 * 1024), b""):
                    digest.update(chunk)
            require(digest.hexdigest() == record["git_blob"], "source bytes differ")
            names.add(name)
        require(names == expected.keys(), "required source file missing")
    return len(names)


def self_test():
    data = {"Source/build.sh": b"fixture", "OOZ_COPYING.txt": b"notice",
            "Source/empty.txt": b""}
    expected = {name: {"git_blob": blob_hash(value), "size": len(value)}
                for name, value in data.items()}
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp) / "inert.zip"

        def write(entries):
            with zipfile.ZipFile(path, "w") as z:
                for name, value in entries.items():
                    z.writestr(name, value)

        write(data)
        assert verify(path, expected) == len(data)

        def reject(entries):
            write(entries)
            try:
                verify(path, expected)
            except ValueError:
                return
            raise AssertionError("incorrect source fixture accepted")

        reject({**data, "Source/build.sh": b"changed"})
        reject({**data, "Source/build.sh": b"short"})
        reject({**data, "Source/extra.txt": b"unexpected"})
        reject({k: v for k, v in data.items() if k != "OOZ_COPYING.txt"})
        reject({"outer/" + k: v for k, v in data.items()})
        assert archive_name(PROJECT + "Source/build.sh") == "Source/build.sh"
        assert archive_name(PROJECT + "Stalker2/Binaries/Win64/ESRNativeCore.dll") is None
        assert archive_name("unrelated/Source/build.sh") is None
    print("PASS corresponding-source ZIP fixture: exact layout, sizes and Git blob identity")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument("--commit")
    parser.add_argument("--archive", type=Path)
    args = parser.parse_args()
    if args.self_test:
        self_test()
        if not args.commit:
            return
    if not args.commit:
        parser.error("exact commit required for source inventory")
    try:
        expected = source_inventory(args.root, args.commit)
        result = {"commit": args.commit, "expected_source_members": len(expected),
                  "expected_bytes": sum(x["size"] for x in expected.values()),
                  "inventory": "PASS", "downloaded_archive": "NOT RUN"}
        if args.archive:
            result["verified_source_members"] = verify(args.archive, expected)
            result["downloaded_archive"] = "PASS"
        print(json.dumps(result, indent=2))
    except (ValueError, OSError, RuntimeError, subprocess.CalledProcessError,
            zipfile.BadZipFile) as err:
        parser.exit(1, f"FAIL source verification: {err}\n")


if __name__ == "__main__":
    main()
