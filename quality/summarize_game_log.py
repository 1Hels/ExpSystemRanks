#!/usr/bin/env python3
"""Local, read-only ESR log summary. No network, raw log lines or paths in output.

Markers are observations, not a game acceptance verdict. An absent marker may
mean a different version, an incomplete log, or an event that did not occur.
"""
import argparse
import collections
import json
import re

PROFILES = {"PROFILE GOG 2.1 layout": "GOG", "PROFILE GOG 2.1": "GOG",
            "PROFILE STEAM 2.1 layout": "Steam", "PROFILE STEAM 2.1": "Steam"}
EVENTS = {
    "XP_STABLE_COMMIT", "XP_COMBINED", "XP_REBASE_CONFIRMED",
    "ANALYTICS_LAYOUT_AMBIGUOUS", "ANALYTICS_KNOWN_REFERENCE_PINNED",
    "MCM_MANAGER_PENDING", "MCM_SETTINGS_READY", "MCM_INVALID_SETTINGS",
    "UI_PDA_ACTIVE_PAGE_BOUND", "UI_NATIVE_OK", "UI_NATIVE_21_ROW_OK",
    "RANK_SYNC_OK", "RANK_SYNC_PENDING", "RANK_PROBE_TIMEOUT no confirmed tick callback",
    "XP_CALLBACK_OVERRUN_READ_ONLY", "XP_CALLBACK_OVERRUN_RECOVERED",
}
REJECTIONS = {
    "tick slot missing or ambiguous", "tick signature", "unverified tick chain",
    "native prologue", "unverified native slot", "slot swap", "module pin",
}
NUMERIC = re.compile(r"^(total_xp_candidate|XP_HOLD_AT_MS|XP_COMMIT_AT_MS)=(\d{1,20})$")


def summarize(lines):
    sessions = []
    def fresh(profile):
        return {"profile": profile, "events": collections.Counter(),
                "rank_rejections": collections.Counter(), "xp_candidate_count": 0,
                "first_xp_candidate": None, "last_xp_candidate": None,
                "candidate_changes": 0, "last_hold_to_commit_ms": [],
                "unpaired_commit_timestamps": 0}
    current = fresh("unknown")
    hold = None
    def flush():
        if current["events"] or current["rank_rejections"] or current["xp_candidate_count"] or current["profile"] != "unknown" or current["last_hold_to_commit_ms"] or current["unpaired_commit_timestamps"]:
            sessions.append(current)
    for raw in lines:
        # Only exact allow-listed observations and bounded integer fields.
        line = raw.strip()
        if line in PROFILES:
            flush()
            current = fresh(PROFILES[line])
            hold = None
            continue
        if line in EVENTS:
            current["events"][line] += 1
        elif line.startswith("TICK_CHAIN_EXTERNAL"):
            current["events"]["TICK_CHAIN_EXTERNAL"] += 1
        elif line.startswith("RANK_PROBE_REJECT "):
            reason = line[len("RANK_PROBE_REJECT "):]
            current["rank_rejections"][reason if reason in REJECTIONS else "other"] += 1
        elif line.startswith("XP_HOLD "):
            current["events"]["XP_HOLD"] += 1
            hold = None
        elif line.startswith("XP_PENDING "):
            current["events"]["XP_PENDING"] += 1
        elif line.startswith("MCM_SETTINGS_APPLIED="):
            current["events"]["MCM_SETTINGS_APPLIED"] += 1
        else:
            match = NUMERIC.fullmatch(line)
            if not match:
                continue
            key, value = match.group(1), int(match.group(2))
            if key == "total_xp_candidate":
                if current["xp_candidate_count"] == 0:
                    current["first_xp_candidate"] = value
                elif current["last_xp_candidate"] != value:
                    current["candidate_changes"] += 1
                current["last_xp_candidate"] = value
                current["xp_candidate_count"] += 1
            elif key == "XP_HOLD_AT_MS":
                hold = value
            elif key == "XP_COMMIT_AT_MS":
                if hold is not None and value >= hold:
                    current["last_hold_to_commit_ms"].append(value - hold)
                else:
                    current["unpaired_commit_timestamps"] += 1
                hold = None
    flush()
    return {"sessions": sessions, "interpretation": "Observed log markers in profile-delimited blocks, not necessarily independent game launches. Absence is not failure; candidate XP is not proof of game state; no automatic acceptance verdict."}


def self_test():
    # Synthetic marker sequences, no actual user logs or private identifiers.
    old = ["PROFILE STEAM 2.1 layout", "XP_STABLE_COMMIT", "total_xp_candidate=1449",
           "RANK_PROBE_REJECT tick slot missing or ambiguous", "UI_PDA_ACTIVE_PAGE_BOUND",
           "RANK_PROBE_REJECT tick slot missing or ambiguous", "MCM_MANAGER_PENDING"]
    later = ["PROFILE STEAM 2.1", "XP_HOLD new binding", "XP_HOLD_AT_MS=1000",
             "XP_STABLE_COMMIT", "total_xp_candidate=0", "XP_COMMIT_AT_MS=2500",
             "total_xp_candidate=3", "total_xp_candidate=3", "MCM_SETTINGS_READY",
             "UI_NATIVE_OK", "UI_NATIVE_OK", "TICK_CHAIN_EXTERNAL (existing jump)",
             "RANK_SYNC_OK", "RANK_PROBE_REJECT private detail",
             "arbitrary path C:\\private\\secret", "XP_HOLD_AT_MS=9999",
             "PROFILE GOG 2.1 layout", "XP_COMMIT_AT_MS=100", "total_xp_candidate=bad"]
    result = summarize(old + later)
    a, b, c = result["sessions"]
    assert a["profile"] == b["profile"] == "Steam" and c["profile"] == "GOG"
    assert a["rank_rejections"]["tick slot missing or ambiguous"] == 2
    assert a["events"]["XP_STABLE_COMMIT"] == 1 and a["events"]["MCM_SETTINGS_READY"] == 0
    assert a["events"]["UI_NATIVE_OK"] == 0 and a["last_xp_candidate"] == 1449
    assert b["first_xp_candidate"] == 0 and b["last_xp_candidate"] == 3
    assert b["xp_candidate_count"] == 3 and b["candidate_changes"] == 1
    assert b["last_hold_to_commit_ms"] == [1500] and b["rank_rejections"]["other"] == 1
    assert b["events"]["UI_NATIVE_OK"] == 2 and b["events"]["TICK_CHAIN_EXTERNAL"] == 1
    assert c["unpaired_commit_timestamps"] == 1 and c["last_hold_to_commit_ms"] == []
    assert c["first_xp_candidate"] is None and summarize([])["sessions"] == []
    assert "private" not in json.dumps(result)
    assert summarize(["XP_HOLD_AT_MS=50", "XP_COMMIT_AT_MS=49"])["sessions"][0]["unpaired_commit_timestamps"] == 1
    d = summarize(["PROFILE GOG 2.1 layout", "XP_HOLD_AT_MS=50", "XP_COMMIT_AT_MS=49"])["sessions"][0]
    assert d["unpaired_commit_timestamps"] == 1
    print("PASS log summary: missing markers, profile separation, candidate changes, latency, privacy allowlist")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("logs", nargs="*")
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    if args.self_test:
        self_test()
    if not args.logs and not args.self_test:
        parser.error("provide one or more log files or --self-test")
    reports = []
    for i, path in enumerate(args.logs, 1):
        with open(path, encoding="utf-8-sig", errors="replace") as stream:
            reports.append({"input_index": i, **summarize(stream)})
    if reports:
        print(json.dumps(reports, indent=2, ensure_ascii=True))


if __name__ == "__main__":
    main()
