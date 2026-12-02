# Scheduler debugging log

- Checked blocking with separate fixtures for CPU and memory. Each fixture
  verifies that an otherwise runnable task waits behind the selected task.
- Checked simultaneous completion handling with reverse edge discovery
  order. The expected dispatch rows require release before allocation and
  original CSV order for the newly eligible tasks.
- Exercised impossible requests, cyclic no-progress states, and simulated
  time overflow. Each produced its expected exception.
- The first executed standard and sanitizer test suites passed. No
  scheduler test failure was observed during these runs.
- The benchmark was verified first with its standalone checks, then with
  the shared evaluator in a temporary integration build.
