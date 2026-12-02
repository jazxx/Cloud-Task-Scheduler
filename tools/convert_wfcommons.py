#!/usr/bin/env python3
"""Convert a WfCommons WfFormat instance into scheduler CSV inputs."""

from __future__ import annotations

import argparse
import csv
import json
import math
import sys
from pathlib import Path
from typing import Any

BYTES_PER_GIB = 1024**3


def positive_integer(value: str) -> int:
    parsed = int(value)
    if parsed <= 0:
        raise argparse.ArgumentTypeError("value must be a positive integer")
    return parsed


def load_instance(path: Path) -> dict[str, Any]:
    try:
        with path.open("r", encoding="utf-8") as stream:
            instance = json.load(stream)
    except OSError as error:
        raise ValueError(f"cannot read {path}: {error}") from error
    except json.JSONDecodeError as error:
        raise ValueError(f"invalid JSON in {path}: {error}") from error

    if not isinstance(instance, dict):
        raise ValueError("WfCommons instance root must be a JSON object")
    return instance


def require_list(parent: dict[str, Any], key: str, location: str) -> list[Any]:
    value = parent.get(key)
    if not isinstance(value, list):
        raise ValueError(f"{location}.{key} must be a JSON array")
    return value


def safe_identifier(value: Any, location: str) -> str:
    if not isinstance(value, str) or not value.strip():
        raise ValueError(f"{location} must be a nonempty string")
    identifier = value.strip()
    if any(character in identifier for character in ',;"\r\n'):
        raise ValueError(
            f"{location} contains a character unsupported by the scheduler CSV format"
        )
    return identifier


def positive_number(value: Any, fallback: int, location: str) -> int:
    if value is None:
        return fallback
    if isinstance(value, bool) or not isinstance(value, (int, float)):
        raise ValueError(f"{location} must be numeric")
    if not math.isfinite(value) or value <= 0:
        raise ValueError(f"{location} must be positive and finite")
    return max(1, math.ceil(value))


def nonnegative_duration(value: Any, fallback: int, location: str) -> int:
    if value is None:
        return fallback
    if isinstance(value, bool) or not isinstance(value, (int, float)):
        raise ValueError(f"{location} must be numeric")
    if not math.isfinite(value) or value < 0:
        raise ValueError(f"{location} must be nonnegative and finite")
    return max(1, math.ceil(value))


def workflow_sections(instance: dict[str, Any]) -> tuple[dict[str, Any], dict[str, Any]]:
    workflow = instance.get("workflow")
    if not isinstance(workflow, dict):
        raise ValueError("workflow must be a JSON object")

    specification = workflow.get("specification")
    if not isinstance(specification, dict):
        raise ValueError("workflow.specification must be a JSON object")

    execution = workflow.get("execution", {})
    if execution is None:
        execution = {}
    if not isinstance(execution, dict):
        raise ValueError("workflow.execution must be a JSON object when present")

    return specification, execution


def build_execution_lookup(execution: dict[str, Any]) -> dict[str, dict[str, Any]]:
    execution_tasks = execution.get("tasks", [])
    if not isinstance(execution_tasks, list):
        raise ValueError("workflow.execution.tasks must be a JSON array")

    lookup: dict[str, dict[str, Any]] = {}
    for index, record in enumerate(execution_tasks):
        if not isinstance(record, dict):
            raise ValueError(f"workflow.execution.tasks[{index}] must be an object")
        task_id = safe_identifier(
            record.get("id"), f"workflow.execution.tasks[{index}].id"
        )
        if task_id in lookup:
            raise ValueError(f"duplicate execution task ID '{task_id}'")
        lookup[task_id] = record
    return lookup


def write_tasks(
    specification: dict[str, Any],
    execution: dict[str, Any],
    output_path: Path,
    default_duration: int,
    default_cpu: int,
    default_memory_gb: int,
) -> int:
    specification_tasks = require_list(
        specification, "tasks", "workflow.specification"
    )
    if not specification_tasks:
        raise ValueError("workflow.specification.tasks must not be empty")

    execution_by_id = build_execution_lookup(execution)
    identifiers: set[str] = set()
    rows: list[list[Any]] = []

    for index, record in enumerate(specification_tasks):
        if not isinstance(record, dict):
            raise ValueError(f"workflow.specification.tasks[{index}] must be an object")

        task_id = safe_identifier(
            record.get("id"), f"workflow.specification.tasks[{index}].id"
        )
        if task_id in identifiers:
            raise ValueError(f"duplicate specification task ID '{task_id}'")
        identifiers.add(task_id)

        parents = record.get("parents", [])
        if not isinstance(parents, list):
            raise ValueError(
                f"workflow.specification.tasks[{index}].parents must be an array"
            )
        dependency_ids = [
            safe_identifier(
                parent, f"workflow.specification.tasks[{index}].parents"
            )
            for parent in parents
        ]
        if len(dependency_ids) != len(set(dependency_ids)):
            raise ValueError(f"task '{task_id}' contains duplicate parents")

        execution_record = execution_by_id.get(task_id, {})
        duration = nonnegative_duration(
            execution_record.get("runtimeInSeconds"),
            default_duration,
            f"execution task '{task_id}' runtimeInSeconds",
        )
        cpu = positive_number(
            execution_record.get("coreCount"),
            default_cpu,
            f"execution task '{task_id}' coreCount",
        )

        memory_bytes = execution_record.get("memoryInBytes")
        if memory_bytes is None:
            memory_gb = default_memory_gb
        else:
            memory_gb = positive_number(
                memory_bytes / BYTES_PER_GIB
                if isinstance(memory_bytes, (int, float))
                and not isinstance(memory_bytes, bool)
                else memory_bytes,
                default_memory_gb,
                f"execution task '{task_id}' memoryInBytes",
            )

        rows.append([task_id, duration, cpu, memory_gb, ";".join(dependency_ids)])

    for row in rows:
        for dependency in str(row[4]).split(";") if row[4] else []:
            if dependency not in identifiers:
                raise ValueError(
                    f"task '{row[0]}' references unknown parent '{dependency}'"
                )

    output_path.parent.mkdir(parents=True, exist_ok=True)
    with output_path.open("w", encoding="utf-8", newline="") as stream:
        writer = csv.writer(stream, lineterminator="\n")
        writer.writerow(["task_id", "duration", "cpu", "memory", "dependencies"])
        writer.writerows(rows)
    return len(rows)


def write_servers(
    execution: dict[str, Any],
    output_path: Path,
    synthetic_server_count: int,
    synthetic_cpu: int,
    synthetic_memory_gb: int,
) -> int:
    machines = execution.get("machines", [])
    if not isinstance(machines, list):
        raise ValueError("workflow.execution.machines must be a JSON array")

    rows: list[list[Any]] = []
    identifiers: set[str] = set()
    for index, machine in enumerate(machines):
        if not isinstance(machine, dict):
            raise ValueError(f"workflow.execution.machines[{index}] must be an object")
        server_id = safe_identifier(
            machine.get("nodeName"), f"workflow.execution.machines[{index}].nodeName"
        )
        if server_id in identifiers:
            raise ValueError(f"duplicate machine nodeName '{server_id}'")
        identifiers.add(server_id)

        cpu_record = machine.get("cpu", {})
        if not isinstance(cpu_record, dict):
            raise ValueError(f"machine '{server_id}' cpu must be an object")
        cpu = positive_number(
            cpu_record.get("coreCount"),
            synthetic_cpu,
            f"machine '{server_id}' cpu.coreCount",
        )

        memory_bytes = machine.get("memoryInBytes")
        if memory_bytes is None:
            memory_gb = synthetic_memory_gb
        else:
            memory_gb = positive_number(
                memory_bytes / BYTES_PER_GIB
                if isinstance(memory_bytes, (int, float))
                and not isinstance(memory_bytes, bool)
                else memory_bytes,
                synthetic_memory_gb,
                f"machine '{server_id}' memoryInBytes",
            )
        rows.append([server_id, cpu, memory_gb])

    if not rows:
        rows = [
            [f"S{index + 1}", synthetic_cpu, synthetic_memory_gb]
            for index in range(synthetic_server_count)
        ]

    output_path.parent.mkdir(parents=True, exist_ok=True)
    with output_path.open("w", encoding="utf-8", newline="") as stream:
        writer = csv.writer(stream, lineterminator="\n")
        writer.writerow(["server_id", "cpu_capacity", "memory_capacity"])
        writer.writerows(rows)
    return len(rows)


def parse_arguments() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Convert a WfCommons WfFormat JSON instance to scheduler CSV files"
    )
    parser.add_argument("instance", type=Path, help="input WfCommons JSON instance")
    parser.add_argument("tasks_csv", type=Path, help="output task CSV path")
    parser.add_argument("servers_csv", type=Path, help="output server CSV path")
    parser.add_argument("--default-duration", type=positive_integer, default=1)
    parser.add_argument("--default-cpu", type=positive_integer, default=1)
    parser.add_argument("--default-memory-gb", type=positive_integer, default=1)
    parser.add_argument("--server-count", type=positive_integer, default=2)
    parser.add_argument("--server-cpu", type=positive_integer, default=8)
    parser.add_argument("--server-memory-gb", type=positive_integer, default=16)
    return parser.parse_args()


def main() -> int:
    arguments = parse_arguments()
    try:
        instance = load_instance(arguments.instance)
        specification, execution = workflow_sections(instance)
        task_count = write_tasks(
            specification,
            execution,
            arguments.tasks_csv,
            arguments.default_duration,
            arguments.default_cpu,
            arguments.default_memory_gb,
        )
        server_count = write_servers(
            execution,
            arguments.servers_csv,
            arguments.server_count,
            arguments.server_cpu,
            arguments.server_memory_gb,
        )
    except ValueError as error:
        print(f"Error: {error}", file=sys.stderr)
        return 1

    print(
        f"Converted {task_count} tasks and {server_count} servers from "
        f"{arguments.instance}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
