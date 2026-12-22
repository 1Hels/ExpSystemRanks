#!/usr/bin/env python3
"""Guard the production runtime include graph against known-profile payload.

The build is dynamic-only. Known executable vectors and exact FText reference
bodies are kept only in test fixtures under Source/ for future host tests.
This test follows actual #include "..." closure from probe.c and verifies the
runtime never sees those fixtures or their data. Synthetic negative controls
mutate the same inputs to prove the check rejects known-profile regressions.
"""
from pathlib import Path
import re

root = Path(__file__).parent

FORBIDDEN_IDENTIFIERS = [
    "game_profiles",
    "GAME_PROFILE_COUNT",
    "select_profile",
    "ed_known_layout",
    "profile_platform",
    "profile_log_label",
    "text_abis",
    "text_init_bytes_",
    "text_convert_bytes_",
    "text_destroy_bytes",
]
FORBIDDEN_INCLUDES = {"game_profiles.h", "test_known_text_profiles.h"}

def include_closure(start, overrides):
    seen, todo = set(), [start]
    while todo:
        name = todo.pop()
        if name in seen:
            continue
        text = overrides.get(name)
        if text is None:
            path = root / name
            if not path.is_file():
                raise RuntimeError("missing runtime include: " + name)
            text = path.read_text(encoding="utf-8")
        seen.add(name)
        for inc in re.findall(r'^\s*#\s*include\s+"([^"]+)"', text, re.M):
            todo.append(inc)
    return sorted(seen)

def errors_for(probe_text, overrides=None):
    overrides = dict(overrides or {})
    overrides["probe.c"] = probe_text
    errors = []
    try:
        files = include_closure("probe.c", overrides)
    except RuntimeError as exc:
        return [str(exc)]
    for name in files:
        if name in FORBIDDEN_INCLUDES:
            errors.append("runtime includes test fixture: " + name)
        text = overrides.get(name)
        if text is None:
            text = (root / name).read_text(encoding="utf-8")
        for token in FORBIDDEN_IDENTIFIERS:
            if re.search(r"\b" + re.escape(token), text):
                errors.append(f"{name} contains forbidden known-profile token {token}")
    if '#define layout_known_mode() 0' not in probe_text:
        errors.append("probe.c must compile known-layout mode out as constant 0")
    if "esr_death_set_platform(0);" not in probe_text:
        errors.append("probe.c must not derive a platform hint from known profiles")
    if "layout_activation(" in probe_text or "layout_known_mode(void)" in probe_text:
        errors.append("probe.c still exposes a known-profile activation/mode helper")
    if errors:
        return errors
    # The fixtures must remain in sources for future tests.
    profiles = (root / "game_profiles.h").read_text(encoding="utf-8")
    for marker in ["0xb972000u", "0xb954000u", "0xb95c000u", "ed_known_layout", "profile_log_label"]:
        if marker not in profiles:
            errors.append("test fixture game_profiles.h lost marker " + marker)
    text_ref = (root / "test_known_text_profiles.h").read_text(encoding="utf-8")
    for marker in ["text_init_bytes_0", "text_convert_bytes_2", "text_destroy_bytes", "text_abis[3]"]:
        if marker not in text_ref:
            errors.append("test fixture test_known_text_profiles.h lost marker " + marker)
    for test_name, fixture in [
        ("test_game_profiles.c", "game_profiles.h"),
        ("test_native_entry.py", "game_profiles.h"),
        ("test_text_lifecycle.py", "test_known_text_profiles.h"),
    ]:
        if fixture not in (root / test_name).read_text(encoding="utf-8"):
            errors.append(f"{test_name} no longer references fixture {fixture}")
    audit = root.parent.parent / "quality" / "audit_runtime.py"
    if audit.exists() and "test_known_text_profiles.h" not in audit.read_text(encoding="utf-8"):
        errors.append("quality/audit_runtime.py no longer uses the known text ABI fixture")
    return errors

probe = (root / "probe.c").read_text(encoding="utf-8")
current = errors_for(probe)
assert not current, current

# Negative controls: the historical known-profile patterns must be rejected.
assert errors_for('#include "game_profiles.h"\n' + probe)
assert errors_for(probe.replace("esr_death_set_platform(0);", "esr_death_set_platform(profile_platform(ed_known_layout(&dynamic_profile)));"))
assert errors_for(probe.replace("#define layout_known_mode() 0", "static int layout_known_mode(void){return layout_profile!=&dynamic_profile;}"))
life = (root / "text_lifecycle.inc").read_text(encoding="utf-8")
assert errors_for(probe, {"text_lifecycle.inc": life + "\nstatic const TextAbi *a = text_abis[0];\n"})
abi = (root / "text_abi.h").read_text(encoding="utf-8")
assert errors_for(probe, {"text_abi.h": abi + "\nstatic const unsigned char text_destroy_bytes[] = {0};\n"})

print("PASS runtime include graph excludes known-profile fixtures and payload; fixtures remain test-only; negative controls rejected")
