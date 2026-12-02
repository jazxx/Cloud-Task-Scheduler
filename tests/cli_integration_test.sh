#!/bin/sh

set -u

passed=0
failed=0
temporary_directory=$(mktemp -d "${TMPDIR:-/tmp}/cloud_scheduler_cli.XXXXXX") || exit 1
trap 'rm -rf "$temporary_directory"' EXIT HUP INT TERM

record_pass() {
    passed=$((passed + 1))
    printf '[PASS] %s\n' "$1"
}

record_fail() {
    failed=$((failed + 1))
    printf '[FAIL] %s\n' "$1"
}

sample_output="$temporary_directory/sample.out"
if ./cloud_scheduler data/samples/sample_tasks.csv \
        data/samples/sample_servers.csv --algorithm both >"$sample_output" 2>&1 &&
        [ "$(grep -c '^Schedule feasibility: valid$' "$sample_output")" -eq 2 ] &&
        [ "$(grep -c '^Total tasks scheduled: 5 out of 5$' "$sample_output")" -eq 2 ] &&
        [ "$(grep -c '^Makespan: 12 time units$' "$sample_output")" -eq 2 ]; then
    record_pass "complete sample workflow for both algorithms"
else
    record_fail "complete sample workflow for both algorithms"
fi

priority_output="$temporary_directory/priority.out"
if ./cloud_scheduler data/samples/priority_demo_tasks.csv \
        data/samples/priority_demo_servers.csv --algorithm both >"$priority_output" 2>&1 &&
        grep -q '^Scheduling strategy: FIFO$' "$priority_output" &&
        grep -q '^Scheduling strategy: Priority LPT$' "$priority_output" &&
        [ "$(grep -c '^Schedule feasibility: valid$' "$priority_output")" -eq 2 ] &&
        grep -q '^Makespan: 6 time units$' "$priority_output" &&
        grep -q '^Makespan: 4 time units$' "$priority_output"; then
    record_pass "FIFO and LPT comparison workflow"
else
    record_fail "FIFO and LPT comparison workflow"
fi

missing_output="$temporary_directory/missing.out"
if ./cloud_scheduler tests/data/input_graph/missing.csv \
        data/samples/sample_servers.csv --algorithm both >"$missing_output" 2>&1; then
    record_fail "missing input file handling"
elif grep -q "unable to open task file" "$missing_output"; then
    record_pass "missing input file handling"
else
    record_fail "missing input file handling"
fi

algorithm_output="$temporary_directory/algorithm.out"
if ./cloud_scheduler data/samples/sample_tasks.csv \
        data/samples/sample_servers.csv --algorithm unknown >"$algorithm_output" 2>&1; then
    record_fail "invalid algorithm handling"
elif grep -q "unknown algorithm 'unknown'" "$algorithm_output" &&
        grep -q '^Usage:' "$algorithm_output"; then
    record_pass "invalid algorithm handling"
else
    record_fail "invalid algorithm handling"
fi

printf 'CLI integration tests: %d passed, %d failed\n' "$passed" "$failed"
[ "$failed" -eq 0 ]
