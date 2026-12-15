"""Protect the reviewed acceptance suite against silent case disappearance.
A count contract is not a substitute for checking each assertion's semantics."""
from collections import Counter
import json
from pathlib import Path

def coverage_errors(results, expected):
    actual = Counter(r["id"] for r in results if r["status"] in ("PASS", "FAIL"))
    missing = Counter(expected) - actual
    extra = actual - Counter(expected)
    return {"missing": dict(missing), "extra": dict(extra)} if missing or extra else {}

def verify_coverage(results):
    contract = json.loads((Path(__file__).parent / "audit_case_manifest.json").read_text())
    expected = contract["cases"]
    if sum(expected.values()) != contract["total"]:
        raise RuntimeError("invalid pinned acceptance coverage contract")
    errors = coverage_errors(results, expected)
    if errors:
        raise RuntimeError("acceptance case inventory differs: " + json.dumps(errors, sort_keys=True))
    # Negative controls derived from the exact current run, not a second set
    # of fabricated production results. The legacy summary accepted omission
    # and duplication when no emitted case was marked FAIL/ERROR.
    emitted = [r for r in results if r["status"] in ("PASS", "FAIL")]
    first = emitted[0]
    other = next(r for r in emitted if r["id"] != first["id"])
    missing = emitted[1:]
    replaced = missing + [other]
    duplicate = emitted + [other]
    if not all(coverage_errors(v, expected) for v in (missing, replaced, duplicate, [])):
        raise RuntimeError("coverage negative controls were not rejected")
    print(f"PASS acceptance inventory: {len(emitted)} observed cases (reviewed multiplicities); omitted, replaced, duplicated and empty streams rejected", flush=True)
