#include "evaluation.h"
#include "graph.h"
#include "input.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

const std::filesystem::path fixtureRoot = "tests/data/input_graph";
int passedTests = 0;
int failedTests = 0;

void expect(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

template <typename Function>
void expectThrowsContaining(Function operation, const std::string& expectedText) {
    try {
        operation();
    } catch (const std::exception& error) {
        if (std::string(error.what()).find(expectedText) == std::string::npos) {
            throw std::runtime_error("expected error containing '" + expectedText +
                                     "', received '" + error.what() + "'");
        }
        return;
    }
    throw std::runtime_error("expected exception containing '" + expectedText + "'");
}

void runTest(const std::string& name, const std::function<void()>& test) {
    try {
        test();
        ++passedTests;
        std::cout << "[PASS] " << name << '\n';
    } catch (const std::exception& error) {
        ++failedTests;
        std::cout << "[FAIL] " << name << ": " << error.what() << '\n';
    }
}

std::string fixture(const std::string& name) {
    return (fixtureRoot / name).string();
}

bool containsError(const EvaluationResult& evaluation,
                   const std::string& expectedText) {
    for (const std::string& error : evaluation.errors) {
        if (error.find(expectedText) != std::string::npos) {
            return true;
        }
    }
    return false;
}

Task task(const std::string& id,
          SimTime duration,
          ResourceAmount cpu,
          ResourceAmount memory,
          std::vector<std::string> dependencies,
          std::size_t order) {
    return {id, duration, cpu, memory, std::move(dependencies), order};
}

Server server(const std::string& id,
              ResourceAmount cpu,
              ResourceAmount memory,
              std::size_t order) {
    return {id, cpu, memory, order};
}

void testValidInputAndGraph() {
    const std::vector<Task> tasks = loadTasks(fixture("valid_tasks.csv"));
    const std::vector<Server> servers = loadServers(fixture("valid_servers.csv"));
    validateInput(tasks, servers);
    const DependencyGraph graph = buildDependencyGraph(tasks);
    validateGraph(tasks, graph);
    const std::vector<std::size_t> order = topologicalSort(graph);

    expect(tasks.size() == 5, "expected five tasks");
    expect(servers.size() == 2, "expected two servers");
    expect(order == std::vector<std::size_t>({0, 1, 2, 3, 4}),
           "unexpected deterministic topological order");
    expect(graph.initialInDegree ==
               std::vector<std::size_t>({0, 0, 1, 2, 2}),
           "incorrect initial in-degrees");
}

void testForwardDependency() {
    const std::vector<Task> tasks = loadTasks(fixture("forward_dependency.csv"));
    const std::vector<Server> servers = loadServers(fixture("valid_servers.csv"));
    validateInput(tasks, servers);
    const DependencyGraph graph = buildDependencyGraph(tasks);
    expect(topologicalSort(graph) == std::vector<std::size_t>({2, 0, 1}),
           "forward reference produced the wrong topological order");
}

void testWhitespaceAndCrLf() {
    const auto suffix =
        std::chrono::steady_clock::now().time_since_epoch().count();
    const std::filesystem::path path =
        std::filesystem::temp_directory_path() /
        ("cloud_scheduler_crlf_" + std::to_string(suffix) + ".csv");

    {
        std::ofstream output(path, std::ios::binary);
        output << "task_id, duration, cpu, memory, dependencies\r\n";
        output << " T1 , 2 , 1 , 1 , \r\n";
        output << " T2 , 3 , 1 , 1 , T1 \r\n";
    }

    try {
        const std::vector<Task> tasks = loadTasks(path.string());
        expect(tasks.size() == 2, "CRLF input did not load two tasks");
        expect(tasks[0].id == "T1" && tasks[1].dependencyIds[0] == "T1",
               "whitespace was not trimmed correctly");
    } catch (...) {
        std::filesystem::remove(path);
        throw;
    }
    std::filesystem::remove(path);
}

void testTrulyEmptyFile() {
    const auto suffix =
        std::chrono::steady_clock::now().time_since_epoch().count();
    const std::filesystem::path path =
        std::filesystem::temp_directory_path() /
        ("cloud_scheduler_empty_" + std::to_string(suffix) + ".csv");
    std::ofstream(path).close();

    try {
        expectThrowsContaining([&path] { loadTasks(path.string()); }, "is empty");
    } catch (...) {
        std::filesystem::remove(path);
        throw;
    }
    std::filesystem::remove(path);
}

void testLargeGraph() {
    std::vector<Task> tasks;
    tasks.reserve(100);
    for (std::size_t index = 0; index < 100; ++index) {
        std::vector<std::string> dependencies;
        if (index > 0) {
            dependencies.push_back("T" + std::to_string(index - 1));
        }
        tasks.push_back(task("T" + std::to_string(index), 1, 1, 1,
                             dependencies, index));
    }

    const std::vector<Server> servers = {server("S1", 4, 4, 0)};
    validateInput(tasks, servers);
    const DependencyGraph graph = buildDependencyGraph(tasks);
    const std::vector<std::size_t> order = topologicalSort(graph);
    expect(order.size() == 100, "100-task graph was not fully sorted");
    for (std::size_t index = 0; index < order.size(); ++index) {
        expect(order[index] == index, "dependency chain order is incorrect");
    }
}

void testValidEvaluation() {
    const std::vector<Task> tasks = loadTasks(fixture("valid_tasks.csv"));
    const std::vector<Server> servers = loadServers(fixture("valid_servers.csv"));
    const DependencyGraph graph = buildDependencyGraph(tasks);
    const ScheduleResult schedule{
        SchedulingAlgorithm::FIFO,
        {{0, 0, 0, 4}, {1, 0, 0, 3}, {2, 0, 4, 9},
         {3, 1, 4, 6}, {4, 0, 9, 12}},
        12,
        1000};

    const EvaluationResult evaluation =
        evaluateSchedule(tasks, servers, graph, schedule);
    expect(evaluation.feasible, "manually verified sample schedule was rejected");
    expect(evaluation.makespan == 12, "sample makespan should be 12");
}

void testHalfOpenResourceReuse() {
    const std::vector<Task> tasks = {
        task("A", 5, 2, 2, {}, 0), task("B", 5, 2, 2, {}, 1)};
    const std::vector<Server> servers = {server("S1", 2, 2, 0)};
    const DependencyGraph graph = buildDependencyGraph(tasks);
    const ScheduleResult schedule{SchedulingAlgorithm::FIFO,
                                  {{0, 0, 0, 5}, {1, 0, 5, 10}}, 10, 1};
    expect(evaluateSchedule(tasks, servers, graph, schedule).feasible,
           "resources should be reusable at the exact completion time");
}

std::vector<Task> twoIndependentTasks() {
    return {task("A", 5, 2, 2, {}, 0), task("B", 5, 2, 2, {}, 1)};
}

}  // namespace

int main() {
    runTest("valid task/server input and graph", testValidInputAndGraph);
    runTest("forward dependency references", testForwardDependency);
    runTest("whitespace and CRLF handling", testWhitespaceAndCrLf);
    runTest("truly empty task file", testTrulyEmptyFile);

    runTest("missing task file", [] {
        expectThrowsContaining([] { loadTasks("tests/data/input_graph/missing.csv"); },
                               "unable to open task file");
    });
    runTest("missing server file", [] {
        expectThrowsContaining([] { loadServers("tests/data/input_graph/missing.csv"); },
                               "unable to open server file");
    });
    runTest("header-only task file", [] {
        expectThrowsContaining(
            [] { loadTasks(fixture("header_only_tasks.csv")); },
            "contains no task records");
    });
    runTest("header-only server file", [] {
        expectThrowsContaining(
            [] { loadServers(fixture("header_only_servers.csv")); },
            "contains no server records");
    });
    runTest("incorrect task header", [] {
        expectThrowsContaining([] { loadTasks(fixture("bad_task_header.csv")); },
                               "unexpected CSV header");
    });
    runTest("malformed task row", [] {
        expectThrowsContaining([] { loadTasks(fixture("malformed_task.csv")); },
                               "expected 5 CSV columns");
    });
    runTest("quoted CSV rejection", [] {
        expectThrowsContaining([] { loadTasks(fixture("quoted_task.csv")); },
                               "quoted CSV fields are not supported");
    });
    runTest("invalid numeric value", [] {
        expectThrowsContaining([] { loadTasks(fixture("invalid_numeric.csv")); },
                               "invalid numeric value");
    });
    runTest("numeric overflow", [] {
        expectThrowsContaining([] { loadTasks(fixture("numeric_overflow.csv")); },
                               "outside the 64-bit integer range");
    });
    runTest("zero duration", [] {
        expectThrowsContaining([] { loadTasks(fixture("zero_duration.csv")); },
                               "must be a positive integer");
    });
    runTest("negative task resource", [] {
        expectThrowsContaining([] { loadTasks(fixture("negative_resource.csv")); },
                               "must be a positive integer");
    });
    runTest("duplicate task ID", [] {
        expectThrowsContaining([] { loadTasks(fixture("duplicate_task.csv")); },
                               "duplicate task_id");
    });
    runTest("duplicate server ID", [] {
        expectThrowsContaining([] { loadServers(fixture("duplicate_server.csv")); },
                               "duplicate server_id");
    });
    runTest("duplicate dependency", [] {
        expectThrowsContaining(
            [] { loadTasks(fixture("duplicate_dependency.csv")); },
            "duplicate dependency");
    });
    runTest("self dependency", [] {
        expectThrowsContaining([] { loadTasks(fixture("self_dependency.csv")); },
                               "cannot depend on itself");
    });
    runTest("unknown dependency", [] {
        const std::vector<Task> tasks =
            loadTasks(fixture("unknown_dependency.csv"));
        const std::vector<Server> servers =
            loadServers(fixture("valid_servers.csv"));
        expectThrowsContaining([&] { validateInput(tasks, servers); },
                               "unknown dependency");
    });
    runTest("cyclic dependency graph", [] {
        const std::vector<Task> tasks = loadTasks(fixture("cycle_tasks.csv"));
        const DependencyGraph graph = buildDependencyGraph(tasks);
        expectThrowsContaining([&] { validateGraph(tasks, graph); }, "cycle");
    });
    runTest("infeasible task resources", [] {
        const std::vector<Task> tasks =
            loadTasks(fixture("infeasible_task.csv"));
        const std::vector<Server> servers =
            loadServers(fixture("valid_servers.csv"));
        expectThrowsContaining([&] { validateInput(tasks, servers); },
                               "cannot fit on any available server");
    });
    runTest("100-task dependency graph", testLargeGraph);
    runTest("converted WfCommons CSV compatibility", [] {
        const std::vector<Task> tasks =
            loadTasks("tests/data/wfcommons/expected_tasks.csv");
        const std::vector<Server> servers =
            loadServers("tests/data/wfcommons/expected_servers.csv");
        validateInput(tasks, servers);
        const DependencyGraph graph = buildDependencyGraph(tasks);
        validateGraph(tasks, graph);
        expect(topologicalSort(graph) == std::vector<std::size_t>({0, 1}),
               "converted WfCommons dependency order is incorrect");
    });

    runTest("valid independent schedule evaluation", testValidEvaluation);
    runTest("half-open resource interval evaluation", testHalfOpenResourceReuse);
    runTest("missing scheduled task rejection", [] {
        const std::vector<Task> tasks = twoIndependentTasks();
        const std::vector<Server> servers = {server("S1", 4, 4, 0)};
        const DependencyGraph graph = buildDependencyGraph(tasks);
        const ScheduleResult schedule{SchedulingAlgorithm::FIFO,
                                      {{0, 0, 0, 5}}, 5, 1};
        const EvaluationResult result =
            evaluateSchedule(tasks, servers, graph, schedule);
        expect(!result.feasible && containsError(result, "is missing"),
               "missing task was not rejected");
    });
    runTest("duplicate scheduled task rejection", [] {
        const std::vector<Task> tasks = twoIndependentTasks();
        const std::vector<Server> servers = {server("S1", 4, 4, 0)};
        const DependencyGraph graph = buildDependencyGraph(tasks);
        const ScheduleResult schedule{SchedulingAlgorithm::FIFO,
                                      {{0, 0, 0, 5}, {0, 0, 5, 10}}, 10, 1};
        const EvaluationResult result =
            evaluateSchedule(tasks, servers, graph, schedule);
        expect(!result.feasible && containsError(result, "appears more than once"),
               "duplicate task was not rejected");
    });
    runTest("dependency timing rejection", [] {
        const std::vector<Task> tasks = {
            task("A", 5, 1, 1, {}, 0), task("B", 1, 1, 1, {"A"}, 1)};
        const std::vector<Server> servers = {server("S1", 2, 2, 0)};
        const DependencyGraph graph = buildDependencyGraph(tasks);
        const ScheduleResult schedule{SchedulingAlgorithm::FIFO,
                                      {{0, 0, 0, 5}, {1, 0, 4, 5}}, 5, 1};
        const EvaluationResult result =
            evaluateSchedule(tasks, servers, graph, schedule);
        expect(!result.feasible && containsError(result, "starts before prerequisite"),
               "dependency violation was not rejected");
    });
    runTest("CPU capacity rejection", [] {
        const std::vector<Task> tasks = twoIndependentTasks();
        const std::vector<Server> servers = {server("S1", 2, 4, 0)};
        const DependencyGraph graph = buildDependencyGraph(tasks);
        const ScheduleResult schedule{SchedulingAlgorithm::FIFO,
                                      {{0, 0, 0, 5}, {1, 0, 0, 5}}, 5, 1};
        const EvaluationResult result =
            evaluateSchedule(tasks, servers, graph, schedule);
        expect(!result.feasible && containsError(result, "CPU capacity exceeded"),
               "CPU over-allocation was not rejected");
    });
    runTest("memory capacity rejection", [] {
        const std::vector<Task> tasks = twoIndependentTasks();
        const std::vector<Server> servers = {server("S1", 4, 2, 0)};
        const DependencyGraph graph = buildDependencyGraph(tasks);
        const ScheduleResult schedule{SchedulingAlgorithm::FIFO,
                                      {{0, 0, 0, 5}, {1, 0, 0, 5}}, 5, 1};
        const EvaluationResult result =
            evaluateSchedule(tasks, servers, graph, schedule);
        expect(!result.feasible && containsError(result, "memory capacity exceeded"),
               "memory over-allocation was not rejected");
    });
    runTest("finish-time arithmetic rejection", [] {
        const std::vector<Task> tasks = {task("A", 5, 1, 1, {}, 0)};
        const std::vector<Server> servers = {server("S1", 1, 1, 0)};
        const DependencyGraph graph = buildDependencyGraph(tasks);
        const ScheduleResult schedule{SchedulingAlgorithm::FIFO,
                                      {{0, 0, 0, 4}}, 4, 1};
        const EvaluationResult result =
            evaluateSchedule(tasks, servers, graph, schedule);
        expect(!result.feasible && containsError(result, "start plus duration"),
               "incorrect finish time was not rejected");
    });
    runTest("unknown server rejection", [] {
        const std::vector<Task> tasks = {task("A", 5, 1, 1, {}, 0)};
        const std::vector<Server> servers = {server("S1", 1, 1, 0)};
        const DependencyGraph graph = buildDependencyGraph(tasks);
        const ScheduleResult schedule{SchedulingAlgorithm::FIFO,
                                      {{0, 1, 0, 5}}, 5, 1};
        const EvaluationResult result =
            evaluateSchedule(tasks, servers, graph, schedule);
        expect(!result.feasible && containsError(result, "unknown server index"),
               "unknown server was not rejected");
    });
    runTest("reported makespan rejection", [] {
        const std::vector<Task> tasks = {task("A", 5, 1, 1, {}, 0)};
        const std::vector<Server> servers = {server("S1", 1, 1, 0)};
        const DependencyGraph graph = buildDependencyGraph(tasks);
        const ScheduleResult schedule{SchedulingAlgorithm::FIFO,
                                      {{0, 0, 0, 5}}, 99, 1};
        const EvaluationResult result =
            evaluateSchedule(tasks, servers, graph, schedule);
        expect(!result.feasible && containsError(result, "reported makespan"),
               "incorrect makespan was not rejected");
    });

    std::cout << "\nInput/graph/evaluator tests: " << passedTests << " passed, "
              << failedTests << " failed\n";
    return failedTests == 0 ? 0 : 1;
}
