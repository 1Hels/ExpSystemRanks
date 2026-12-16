#!/usr/bin/env python3
"""Verify staged release directories exactly as GitHub artifact upload will zip them.

`actions/upload-artifact` with a directory path uploads the directory's contents
as the ZIP root.  This helper packs a staged directory with that layout and
runs the reviewed archive verifiers on it, so the release workflow checks the
same bytes and member list it is about to publish.

No archive is published, no release permission is implied, and the check does
not replace real-game validation.
"""
import argparse
import hashlib
import json
import sys
import tempfile
import zipfile
from pathlib import Path

import verify_source_archive as vsa
import verify_vortex_archive as vva

ROOT = Path(__file__).resolve().parents[1]


def require(ok, message):
    if not ok:
        raise ValueError(message)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def zip_from_stage(stage, archive):
    stage = Path(stage)
    require(stage.is_dir(), f"stage directory not found: {stage}")
    entries = []
    for path in sorted(stage.rglob("*")):
        if path.is_symlink():
            raise ValueError(f"symlink is not allowed in stage: {path}")
        if path.is_dir():
            continue
        require(path.is_file(), f"non-regular stage entry: {path}")
        entries.append((path.relative_to(stage).as_posix(), path))
    require(entries, f"stage directory is empty: {stage}")
    with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as z:
        for name, path in entries:
            z.write(path, name)
    return len(entries)


def verify_runtime_stage(stage, edition, inventory, commit):
    with tempfile.TemporaryDirectory() as tmp:
        archive = Path(tmp) / "stage.zip"
        count = zip_from_stage(stage, archive)
        report = vva.verify(archive, edition, inventory, commit)
    return {"edition": edition,
            "stage": str(stage),
            "staged_files": count,
            "upload_layout": "stage contents are the archive root",
            "structure_and_hashes": report["structure_and_hashes"],
            "archive_sha256": report["archive_sha256"],
            "audited_binaries": report["audited_binaries"],
            "release_permission": report["release_permission"]}


def verify_source_stage(stage, commit, root=ROOT):
    expected = vsa.source_inventory(root, commit)
    with tempfile.TemporaryDirectory() as tmp:
        archive = Path(tmp) / "stage.zip"
        count = zip_from_stage(stage, archive)
        verified = vsa.verify(archive, expected)
    return {"stage": str(stage),
            "commit": commit,
            "staged_files": count,
            "verified_source_members": verified,
            "upload_layout": "stage contents are the archive root",
            "structure_and_hashes": "PASS"}


def self_test():
    commit = "a" * 40
    notice = b"fixture notice"
    attribution = b"fixture attribution"
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        shared = {name: ("fixture:" + name).encode() for name in sorted(vva.SHARED)}
        editions = {"asi": {name: b"fixture loader" for name in vva.EDITIONS["asi"]},
                    "ue4ss": {name: b"fixture loader" for name in vva.EDITIONS["ue4ss"]}}
        editions["ue4ss"][vva.MOD + "enabled.txt"] = b""
        all_files = dict(shared)
        for extra in editions.values():
            all_files.update(extra)
        inventory = {
            "commit": commit,
            "binaries": {name.rsplit("/", 1)[-1]: {"sha256": sha(data)}
                         for name, data in all_files.items()
                         if name.endswith((".dll", ".asi"))},
            "assets": {name: sha(data) for name, data in all_files.items()
                       if name.startswith(vva.WIN + "ESRIcons/")
                       or name.startswith(vva.PAKS)},
        }
        inventory["support_files"] = {
            **{name: sha(data) for name, data in all_files.items()
               if name not in inventory["assets"]
               and name.rsplit("/", 1)[-1] not in inventory["binaries"]},
            "OOZ_COPYING.txt": sha(notice),
            "THIRD_PARTY_NOTICES.md": sha(attribution),
        }

        def build_stage(name, extra_files, prefix=""):
            stage = tmp / name
            files = dict(shared)
            files.update(extra_files)
            required = sorted(set(extra_files) | set(shared))
            manifest = "".join(f"{sha(files[n])}  {n}\n"
                               for n in required).encode()
            files.update({"OOZ_COPYING.txt": notice,
                          "THIRD_PARTY_NOTICES.md": attribution,
                          "SHA256SUMS_RUNTIME.txt": manifest})
            for rel, data in files.items():
                path = stage / prefix / rel
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(data)
            return stage

        stages = {}
        for edition, extra in editions.items():
            stage = build_stage("stage-" + edition, extra)
            stages[edition] = stage
            report = verify_runtime_stage(stage, edition, inventory, commit)
            assert report["structure_and_hashes"] == "PASS"
            assert report["staged_files"] == len(shared) + len(extra) + 3

        def reject_runtime(stage, edition, inv=inventory, rev=commit):
            try:
                verify_runtime_stage(stage, edition, inv, rev)
            except (ValueError, OSError, zipfile.BadZipFile):
                return
            raise AssertionError("invalid staged runtime fixture accepted")

        asi = stages["asi"]
        extra_file = asi / vva.WIN / "unreviewed.txt"
        extra_file.write_bytes(b"extra")
        reject_runtime(asi, "asi")
        extra_file.unlink()
        core = asi / vva.WIN / "ESRNativeCore.dll"
        original = core.read_bytes()
        core.write_bytes(b"changed")
        reject_runtime(asi, "asi")
        core.write_bytes(original)
        reject_runtime(asi, "asi", rev="b" * 40)
        reject_runtime(tmp / "missing-stage", "asi")
        wrapped = build_stage("wrapped", editions["asi"], prefix="outer")
        reject_runtime(wrapped, "asi")
        missing = build_stage("missing", editions["asi"])
        (missing / vva.WIN / "ESRNativeCore.dll").unlink()
        reject_runtime(missing, "asi")
        empty = tmp / "empty-stage"
        empty.mkdir()
        reject_runtime(empty, "asi")

        source_data = {"Source/build.sh": b"fixture script",
                       "OOZ_COPYING.txt": notice,
                       "Stalker2/Binaries/Win64/ESRIcons/1.png": b"png"}
        expected = {name: {"git_blob": vsa.blob_hash(data), "size": len(data)}
                    for name, data in source_data.items()}
        source_stage = tmp / "source-stage"
        for rel, data in source_data.items():
            path = source_stage / rel
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
        with tempfile.TemporaryDirectory() as work:
            archive = Path(work) / "source.zip"
            assert zip_from_stage(source_stage, archive) == len(source_data)
            assert vsa.verify(archive, expected) == len(source_data)
            extra = source_stage / "Source" / "unreviewed_note.tmp"
            extra.write_bytes(b"extra")
            zip_from_stage(source_stage, archive)
            try:
                vsa.verify(archive, expected)
            except ValueError:
                pass
            else:
                raise AssertionError("extra source stage file accepted")
            extra.unlink()
            (source_stage / "Source" / "build.sh").unlink()
            zip_from_stage(source_stage, archive)
            try:
                vsa.verify(archive, expected)
            except ValueError:
                pass
            else:
                raise AssertionError("missing source stage file accepted")
    print("PASS staged release verification: upload-layout ZIP from real stage dirs; "
          "ASI/UE4SS/source positive fixtures and extra/missing/changed/wrapped/empty "
          "negative controls")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("--root", type=Path, default=ROOT)
    parser.add_argument("--commit")
    parser.add_argument("--inventory", type=Path)
    parser.add_argument("--asi-stage", type=Path)
    parser.add_argument("--ue4ss-stage", type=Path)
    parser.add_argument("--source-stage", type=Path)
    args = parser.parse_args()
    if args.self_test:
        try:
            self_test()
        except (ValueError, OSError, AssertionError, zipfile.BadZipFile) as err:
            parser.exit(1, f"FAIL staged release fixture: {err}\n")
        return
    if not (args.asi_stage or args.ue4ss_stage or args.source_stage):
        parser.error("at least one of --asi-stage/--ue4ss-stage/--source-stage required")
    if not args.commit:
        parser.error("--commit is required")
    if (args.asi_stage or args.ue4ss_stage) and not args.inventory:
        parser.error("--inventory is required for runtime stages")
    try:
        results = {}
        if args.asi_stage or args.ue4ss_stage:
            inventory = json.loads(args.inventory.read_text(encoding="utf-8"))
            if args.asi_stage:
                results["asi"] = verify_runtime_stage(
                    args.asi_stage, "asi", inventory, args.commit)
            if args.ue4ss_stage:
                results["ue4ss"] = verify_runtime_stage(
                    args.ue4ss_stage, "ue4ss", inventory, args.commit)
        if args.source_stage:
            results["source"] = verify_source_stage(
                args.source_stage, args.commit, args.root)
        print(json.dumps(results, indent=2, ensure_ascii=False))
    except (ValueError, OSError, RuntimeError, zipfile.BadZipFile) as err:
        parser.exit(1, f"FAIL staged release verification: {err}\n")


if __name__ == "__main__":
    sys.exit(main())
