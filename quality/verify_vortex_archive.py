#!/usr/bin/env python3
"""Verify a downloaded ESR Vortex ZIP without installing or extracting it.

Requires exact audit inventory and expected commit; no release authorization,
game acceptance or independent security verdict is inferred from this check.
"""
import argparse
import hashlib
import json
import re
import tempfile
import zipfile
from pathlib import Path

WIN = "Stalker2/Binaries/Win64/"
MOD = WIN + "ue4ss/Mods/ExpSystemRanks/"
PAKS = "Stalker2/Content/Paks/~mods/"
META = {"OOZ_COPYING.txt", "THIRD_PARTY_NOTICES.md", "SHA256SUMS_RUNTIME.txt"}
SHARED = {WIN + "ESRNativeCore.dll", WIN + "DCRNativeMultiASI.dll",
          WIN + "DCR_platform.txt"}
SHARED |= {WIN + f"ESRIcons/{i}.png" for i in range(1, 10)}
SHARED |= {PAKS + f"ExpSystemRanksMCMStalker2-Windows-{kind}Content.{ext}"
           for kind in ("New", "Override") for ext in ("pak", "ucas", "utoc")}
EDITIONS = {"asi": {WIN + "ExpSystemRanksASI.asi"},
            "ue4ss": {MOD + "Scripts/ESRBootstrap.dll",
                      MOD + "Scripts/main.lua", MOD + "enabled.txt"}}
COMMIT = re.compile(r"[0-9a-f]{40}")


def require(ok, message):
    if not ok:
        raise ValueError(message)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def read_hash(z, name):
    h = hashlib.sha256()
    with z.open(name) as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def verify(path, edition, inventory, commit):
    require(bool(COMMIT.fullmatch(commit)), "expected full commit SHA required")
    require(inventory.get("commit") == commit, "audit inventory revision differs")
    required = SHARED | EDITIONS[edition]
    allowed = required | META
    bins = {name for name in required if name.endswith((".dll", ".asi"))}
    with zipfile.ZipFile(path) as z:
        names = set()
        seen = set()
        for entry in z.infolist():
            name = entry.filename
            clean = name.rstrip("/")
            require(clean and all(p not in ("", ".", "..") for p in clean.split("/"))
                    and "\\" not in name and ":" not in name,
                    "invalid archive member name")
            require(clean.casefold() not in seen, "duplicate archive member")
            seen.add(clean.casefold())
            if entry.is_dir():
                require(any(n.startswith(clean + "/") for n in allowed),
                        "unexpected archive directory")
                continue
            require(name in allowed, "unexpected file in runtime archive")
            require(entry.file_size > 0 or name == MOD + "enabled.txt",
                    "unexpected empty runtime file")
            names.add(name)
        require(names == allowed, "required file missing")
        require(z.getinfo("SHA256SUMS_RUNTIME.txt").file_size <= 32768,
                "unexpected manifest size")
        manifest = {}
        for line in z.read("SHA256SUMS_RUNTIME.txt").decode("ascii").splitlines():
            match = re.fullmatch(r"([0-9a-f]{64}) [ *](.+)", line)
            require(match is not None, "invalid manifest line")
            digest, name = match.groups()
            require(name in required and name not in manifest,
                    "unexpected or repeated manifest entry")
            manifest[name] = digest
        require(set(manifest) == required, "manifest does not cover exact runtime")
        for name in sorted(required):
            actual = read_hash(z, name)
            require(actual == manifest[name], "runtime manifest mismatch")
            if name in bins:
                record = inventory.get("binaries", {}).get(name.rsplit("/", 1)[-1], {})
                require(record.get("sha256") == actual, "binary differs from audited bytes")
            elif name.startswith(WIN + "ESRIcons/") or name.startswith(PAKS):
                require(inventory.get("assets", {}).get(name) == actual,
                        "asset differs from audited bytes")
            else:
                require(inventory.get("support_files", {}).get(name) == actual,
                        "support file differs from audited bytes")
        for name in sorted(META - {"SHA256SUMS_RUNTIME.txt"}):
            require(inventory.get("support_files", {}).get(name) == read_hash(z, name),
                    "notice differs from audited bytes")
        # These are required provenance files, not proof of license clearance.
        require(z.testzip() is None, "archive CRC check failed")
    return {"edition": edition, "audit_commit": commit,
            "runtime_files": len(required), "audited_binaries": len(bins),
            "archive_sha256": archive_hash(path),
            "structure_and_hashes": "PASS",
            "release_permission": "not established by this check"}


def archive_hash(path):
    with open(path, "rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def self_test():
    commit = "a" * 40
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp) / "fixture.zip"
        for edition, extra in EDITIONS.items():
            files = {name: ("fixture:" + name).encode() for name in SHARED | extra}
            if MOD + "enabled.txt" in files:
                files[MOD + "enabled.txt"] = b""
            inventory = {"commit": commit,
                         "binaries": {name.rsplit("/", 1)[-1]: {"sha256": sha(data)}
                                      for name, data in files.items() if name.endswith((".dll", ".asi"))},
                         "assets": {name: sha(data) for name, data in files.items()
                                    if name.startswith(WIN + "ESRIcons/") or name.startswith(PAKS)}}
            manifest = "".join(f"{sha(data)}  {name}\n" for name, data in sorted(files.items())).encode()
            files.update({"OOZ_COPYING.txt": b"fixture notice",
                          "THIRD_PARTY_NOTICES.md": b"fixture attribution",
                          "SHA256SUMS_RUNTIME.txt": manifest})
            inventory["support_files"] = {name: sha(data) for name, data in files.items()
                                          if name != "SHA256SUMS_RUNTIME.txt"
                                          and name not in inventory["assets"]
                                          and name.rsplit("/", 1)[-1] not in inventory["binaries"]}
            def write(entries):
                with zipfile.ZipFile(path, "w") as z:
                    for name, data in entries.items():
                        z.writestr(name, data)
            write(files)
            assert verify(path, edition, inventory, commit)["structure_and_hashes"] == "PASS"
            def reject(entries, inv=inventory, rev=commit):
                write(entries)
                try:
                    verify(path, edition, inv, rev)
                except ValueError:
                    return
                raise AssertionError("invalid fixture accepted")
            bad = dict(files)
            del bad[WIN + "ESRNativeCore.dll"]
            reject(bad)
            reject({**files, "Stalker2/Source/test.c": b"extra"})
            reject({**files, next(iter(EDITIONS["ue4ss" if edition == "asi" else "asi"])): b"extra loader"})
            reject({"outer/" + k: v for k, v in files.items()})
            reject({**files, WIN + "ESRNativeCore.dll": b"changed"})
            reject({**files, "SHA256SUMS_RUNTIME.txt": manifest + manifest})
            reject(files, rev="b" * 40)
            bad = dict(files)
            key = WIN + "ESRNativeCore.dll"
            bad[key] = b"different build"
            bad["SHA256SUMS_RUNTIME.txt"] = manifest.replace(sha(files[key]).encode(), sha(bad[key]).encode(), 1)
            reject(bad)  # internally consistent but not audited binary
            reject({**files, "THIRD_PARTY_NOTICES.md": b"wrong notice"})
            bad = dict(files)
            key = WIN + "DCR_platform.txt"
            bad[key] = b"different support file"
            bad["SHA256SUMS_RUNTIME.txt"] = manifest.replace(sha(files[key]).encode(), sha(bad[key]).encode(), 1)
            reject(bad)
            reject(files, inv={**inventory, "support_files": {}})
        print("PASS Vortex archive checker: both editions, exact members, manifest, audited bytes, revision; synthetic files only")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("--archive", type=Path)
    parser.add_argument("--edition", choices=EDITIONS)
    parser.add_argument("--inventory", type=Path)
    parser.add_argument("--commit")
    args = parser.parse_args()
    if args.self_test:
        self_test()
        return
    if not all((args.archive, args.edition, args.inventory, args.commit)):
        parser.error("archive, edition, inventory and exact commit required")
    try:
        report = verify(args.archive, args.edition,
                        json.loads(args.inventory.read_text(encoding="utf-8")), args.commit)
    except (ValueError, OSError, zipfile.BadZipFile, RuntimeError) as err:
        parser.exit(1, f"FAIL archive verification: {err}\n")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
