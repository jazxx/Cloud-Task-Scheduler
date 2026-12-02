# Scheduler fixtures

Small DAG and resource fixtures are constructed in `tests/scheduler_tests.cpp`.
Each successful fixture lists its manually calculated dispatch rows as
(task index, server index, start time, finish time). The tests can run
without a CSV parser. The benchmark constructs larger DAGs from seed 7205.
