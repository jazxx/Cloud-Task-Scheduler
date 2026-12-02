# WfCommons Conversion

`tools/convert_wfcommons.py` converts a WfCommons WfFormat JSON instance into the two
CSV files accepted by the scheduler. It uses only the Python standard library.

## Usage

```bash
python3 tools/convert_wfcommons.py \
  path/to/montage-instance.json \
  data/montage_tasks.csv \
  data/montage_servers.csv
```

The converter reads task identifiers and parent relationships from
`workflow.specification.tasks`. It matches task execution records by identifier and
converts:

- `runtimeInSeconds` to an integer duration by rounding up (a recorded zero becomes one
  simulated time unit because scheduler durations must be positive);
- `coreCount` to integer CPU cores by rounding up; and
- `memoryInBytes` to integer GiB by rounding up.

Some WfCommons traces omit per-task CPU or memory measurements. Missing values use the
documented command-line defaults (`1` CPU and `1` GiB unless overridden). If execution
machines exist, their core counts and memory sizes become server capacities. Otherwise,
the converter creates deterministic synthetic servers using `--server-count`,
`--server-cpu`, and `--server-memory-gb`.

The converter validates identifiers, duplicate records, parent references, numeric
values, and the portions of the WfFormat structure it consumes. It does not replace the
official WfFormat schema validator.

## Reproducible smoke test

```bash
tmp_dir="$(mktemp -d)"
python3 tools/convert_wfcommons.py \
  tests/data/wfcommons/minimal_instance.json \
  "$tmp_dir/tasks.csv" \
  "$tmp_dir/servers.csv"
diff -u tests/data/wfcommons/expected_tasks.csv "$tmp_dir/tasks.csv"
diff -u tests/data/wfcommons/expected_servers.csv "$tmp_dir/servers.csv"
```

## Data attribution

The planned real-world workload source is the WfCommons `WfInstances` collection and its
Pegasus Montage instances. Converted files should retain the source instance filename and
repository URL in the experimental documentation.
