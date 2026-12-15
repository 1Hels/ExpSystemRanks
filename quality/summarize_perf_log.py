#!/usr/bin/env python3
"""Summarize ESR's existing performance windows from a local game log.

Read-only, offline. Never emit raw lines or paths. Individual job durations
are elapsed timings, not CPU utilization, game frame times, or percentiles.
Do not compare different versions without matching test conditions.
"""
import argparse
import collections
import json
import re

OPERATIONS = {
    "stats", "aux_layout", "object_scan", "reflection", "death_reader",
    "ui_search", "tick_search", "rank_job", "mcm_job", "language_job", "pda_job",
}
COUNTERS = {
    "PERF_TICK_CACHE_HITS", "PERF_TICK_CACHE_MISSES", "PERF_TICK_FULL_SCANS",
    "PERF_DISPATCH_QUEUED", "PERF_DISPATCH_NO_WORK",
}
WINDOW = re.compile(r"PERF_WINDOW_MS=([0-9]{1,20})")
OP = re.compile(r"PERF ([a-z_]+) calls=([0-9]{1,20}) total_us=([0-9]{1,20}) max_us=([0-9]{1,20})")
COUNTER = re.compile(r"(PERF_[A-Z_]+)=([0-9]{1,20})")
U64_MAX = (1 << 64) - 1


def summarize(lines):
    durations = 0
    complete = incomplete = rejected = orphan_ends = 0
    operations = collections.defaultdict(lambda: [0, 0, 0, 0])
    counters = collections.defaultdict(lambda: [0, 0, 0])
    window = None
    for raw in lines:
        line = raw.strip()
        if line.startswith("PROFILE ") or line.startswith("PERF_QPC_HZ="):
            if window is not None:
                incomplete += 1
                window = None
            continue
        if line.startswith("PERF_WINDOW_MS="):
            if window is not None:
                incomplete += 1
            match = WINDOW.fullmatch(line)
            ms = int(match[1]) if match else 0
            window = {"ms": ms, "ops": {}, "counters": {},
                      "bad": not (0 < ms <= U64_MAX)}
            continue
        if line == "PERF_WINDOW_END":
            if window is None:
                orphan_ends += 1
            elif window["bad"]:
                rejected += 1
            else:
                complete += 1
                durations += window["ms"]
                for name, (calls, total, peak) in window["ops"].items():
                    v = operations[name]
                    v[0] += calls
                    v[1] += total
                    v[2] = max(v[2], peak)
                    v[3] += 1
                for name, value in window["counters"].items():
                    v = counters[name]
                    v[0] += value
                    v[1] += 1
                    v[2] += window["ms"]
            window = None
            continue
        if window is None:
            continue
        if line.startswith("PERF "):
            match = OP.fullmatch(line)
            if not match or match[1] not in OPERATIONS:
                window["bad"] = True
                continue
            name = match[1]
            calls, total, peak = map(int, match.groups()[1:])
            if (name in window["ops"] or not 0 < calls <= U64_MAX
                    or not 0 <= peak <= total <= U64_MAX or total > calls * peak):
                window["bad"] = True
            else:
                window["ops"][name] = calls, total, peak
        elif line.split("=", 1)[0] in COUNTERS:
            match = COUNTER.fullmatch(line)
            if not match or match[1] in window["counters"] or int(match[2]) > U64_MAX:
                window["bad"] = True
            else:
                window["counters"][match[1]] = int(match[2])
    if window is not None:
        incomplete += 1
    return {
        "complete_windows": complete,
        "duration_ms": durations,
        "incomplete_windows": incomplete,
        "rejected_windows": rejected,
        "orphan_end_markers": orphan_ends,
        "operations": {name: {
            "calls": v[0], "total_elapsed_us": v[1], "max_elapsed_us": v[2],
            "weighted_mean_elapsed_us": round(v[1] / v[0], 3),
            "windows_reporting_operation": v[3],
        } for name, v in sorted(operations.items())},
        "counters": {name: {
            "total": v[0], "windows_reporting_counter": v[1],
            "reporting_duration_ms": v[2],
            "per_minute": round(v[0] * 60000 / v[2], 3),
        } for name, v in sorted(counters.items())},
        "interpretation": (
            "Complete logged windows only; older counters may be missing, not zero. "
            "Multiple launches may be included in a file. Job elapsed timings are "
            "not CPU usage, FPS, frame-time percentiles or memory-growth evidence. "
            "No automatic acceptance verdict."
        ),
    }


def self_test():
    # Synthetic timing samples; no original player logs.
    lines = [
        "PERF_WINDOW_END", "PROFILE STEAM 2.1 layout",
        "PERF_WINDOW_MS=60000", "PERF stats calls=2 total_us=30 max_us=20",
        "PERF_TICK_FULL_SCANS=2", "PERF_WINDOW_END",
        "PERF_WINDOW_MS=30000", "PERF stats calls=1 total_us=60 max_us=60",
        "PERF death_reader calls=3 total_us=0 max_us=0", "PERF_WINDOW_END",
        "PERF_WINDOW_MS=100", "PERF stats calls=2 total_us=100 max_us=20",
        "PERF_WINDOW_END",  # impossible total
        "PERF_WINDOW_MS=200", "PERF_TICK_FULL_SCANS=1", "PERF_TICK_FULL_SCANS=2",
        "PERF_WINDOW_END",  # duplicate counter
        "PERF_WINDOW_MS=300", "PERF stats calls=1 total_us=10 max_us=10",
        "PROFILE GOG 2.1",  # boundary discards partial window
        "PERF_WINDOW_MS=400", "PERF_DISPATCH_QUEUED=3",  # truncated at EOF
    ]
    r = summarize(lines)
    assert (r["complete_windows"], r["duration_ms"]) == (2, 90000)
    assert (r["incomplete_windows"], r["rejected_windows"], r["orphan_end_markers"]) == (2, 2, 1)
    assert r["operations"]["stats"] == {
        "calls": 3, "total_elapsed_us": 90, "max_elapsed_us": 60,
        "weighted_mean_elapsed_us": 30, "windows_reporting_operation": 2,
    }
    assert r["operations"]["death_reader"]["weighted_mean_elapsed_us"] == 0
    assert r["counters"]["PERF_TICK_FULL_SCANS"] == {
        "total": 2, "windows_reporting_counter": 1,
        "reporting_duration_ms": 60000, "per_minute": 2,
    }
    assert "PERF_DISPATCH_QUEUED" not in r["counters"]
    assert summarize([])["complete_windows"] == 0
    assert summarize(["PERF_WINDOW_MS=0", "PERF_WINDOW_END"])["rejected_windows"] == 1
    assert summarize(["PERF_WINDOW_MS=1", "PERF unexpected_private calls=1 total_us=1 max_us=1",
                      "PERF_WINDOW_END"])["rejected_windows"] == 1
    assert "unexpected_private" not in json.dumps(summarize([
        "PERF_WINDOW_MS=1", "PERF unexpected_private calls=1 total_us=1 max_us=1", "PERF_WINDOW_END"]))
    print("PASS performance summary: weighted timing, missing counters, invalid and incomplete windows, privacy")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("logs", nargs="*")
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    if args.self_test:
        self_test()
    if not args.logs and not args.self_test:
        parser.error("provide log files or --self-test")
    reports = []
    for i, path in enumerate(args.logs, 1):
        with open(path, encoding="utf-8-sig", errors="replace") as stream:
            reports.append({"input_index": i, **summarize(stream)})
    if reports:
        print(json.dumps(reports, indent=2, ensure_ascii=True))


if __name__ == "__main__":
    main()
