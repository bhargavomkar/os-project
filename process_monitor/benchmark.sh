#!/usr/bin/env bash
set -euo pipefail

if [[ $EUID -ne 0 ]]; then
    echo "Run with sudo: sudo ./benchmark.sh [rounds]" >&2
    exit 1
fi

rounds=${1:-5}
if ! [[ $rounds =~ ^[1-9][0-9]*$ ]]; then
    echo "Rounds must be a positive integer." >&2
    exit 1
fi
module="$(dirname "$0")/process_monitor.ko"
results=$(mktemp)
trap 'rm -f "$results"' EXIT

if [[ ! -f $module ]]; then
    echo "Build the module first with: make" >&2
    exit 1
fi

run_case() {
    local scenario=$1
    shift
    local iteration run_id line scan_ns

    for ((iteration = 1; iteration <= rounds; iteration++)); do
        run_id="${scenario}_${iteration}_$$"
        insmod "$module" benchmark=1 "run_id=$run_id" "$@"
        line=$(dmesg | grep -F "run_id=$run_id " | tail -n 1 || true)
        rmmod process_monitor

        if [[ -z $line ]]; then
            echo "Could not find benchmark log for $run_id (check dmesg permissions)." >&2
            exit 1
        fi
        scan_ns=$(sed -n 's/.*scan_ns=\([0-9][0-9]*\).*/\1/p' <<<"$line")
        if [[ -z $scan_ns ]]; then
            echo "Could not parse scan time: $line" >&2
            exit 1
        fi
        printf '%s\t%s\n' "$scenario" "$scan_ns" >>"$results"
        echo "$scenario round $iteration: ${scan_ns} ns"
    done
}

run_case all
run_case pid1 pid_filter=1
run_case running state_filter=0

python3 - "$results" <<'PY'
import statistics
import sys
from collections import defaultdict

samples = defaultdict(list)
with open(sys.argv[1], encoding="utf-8") as result_file:
    for line in result_file:
        scenario, nanoseconds = line.rstrip().split("\t")
        samples[scenario].append(int(nanoseconds))

print("\nMedian process-list scan time:")
for scenario, values in samples.items():
    print(f"{scenario}: {statistics.median(values):g} ns ({len(values)} runs)")
PY
