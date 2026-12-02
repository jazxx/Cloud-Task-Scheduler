#include "scheduler.h"

#include <functional>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <tuple>

namespace {
using Index = std::size_t;
using Row = std::tuple<Index, Index, SimTime, SimTime>;
using Scheduler = decltype(&scheduleFIFO);

DependencyGraph graphFor(const std::vector<Task>& tasks,
                         const std::vector<std::pair<Index, Index>>& edges) {
    DependencyGraph graph;
    graph.dependents.resize(tasks.size());
    graph.prerequisites.resize(tasks.size());
    graph.initialInDegree.resize(tasks.size());
    for (Index i = 0; i < tasks.size(); ++i) {
        graph.taskIndexById.emplace(tasks[i].id, i);
    }
    for (const auto& [from, to] : edges) {
        graph.dependents[from].push_back(to);
        graph.prerequisites[to].push_back(from);
        ++graph.initialInDegree[to];
    }
    return graph;
}

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

std::vector<Row> rows(const ScheduleResult& result) {
    std::vector<Row> output;
    for (const auto& entry : result.entries) {
        output.emplace_back(entry.taskIndex, entry.serverIndex, entry.startTime, entry.finishTime);
    }
    return output;
}

void expect(Scheduler run, const std::vector<Task>& tasks, const std::vector<Server>& servers,
            const std::vector<std::pair<Index, Index>>& edges, const std::vector<Row>& expected) {
    const auto result = run(tasks, servers, graphFor(tasks, edges));
    require(rows(result) == expected, "dispatch rows differ");
    SimTime makespan = 0;
    for (const auto& row : expected) {
        if (std::get<3>(row) > makespan) {
            makespan = std::get<3>(row);
        }
    }
    require(result.makespan == makespan, "makespan differs");
    require(result.algorithm == (run == &scheduleFIFO ? SchedulingAlgorithm::FIFO
                                                     : SchedulingAlgorithm::PriorityLPT),
            "algorithm differs");
}

void expectError(const std::function<void()>& action, const std::string& message) {
    try {
        action();
    } catch (const std::exception& error) {
        require(std::string(error.what()).find(message) != std::string::npos, error.what());
        return;
    }
    throw std::runtime_error("Expected an exception containing " + message);
}

Task task(Index i, SimTime duration, ResourceAmount cpu = 1, ResourceAmount memory = 1) {
    return {std::to_string(i), duration, cpu, memory, {}, i};
}
}

int main() {
    int passed = 0;
    int failed = 0;
    auto test = [&](const std::string& name, const std::function<void()>& action) {
        try {
            action();
            ++passed;
        } catch (const std::exception& error) {
            std::cerr << name << ": " << error.what() << '\n';
            ++failed;
        }
    };

    const std::vector<Server> one{{"s", 1, 1, 0}};
    for (Scheduler run : {&scheduleFIFO, &schedulePriorityLPT}) {
        test("empty", [&] { expect(run, {}, {}, {}, {}); });
        test("one task", [&] { expect(run, {task(0, 3)}, one, {}, {{0, 0, 0, 3}}); });
        test("chain", [&] {
            expect(run, {task(0, 3), task(1, 2), task(2, 1)}, one, {{0, 1}, {1, 2}},
                   {{0, 0, 0, 3}, {1, 0, 3, 5}, {2, 0, 5, 6}});
        });
        test("branch, join and simultaneous reuse", [&] {
            const std::vector<Server> servers{{"second", 1, 1, 1}, {"first", 1, 1, 0}};
            expect(run, {task(0, 1), task(1, 2), task(2, 2), task(3, 1)}, servers,
                   {{0, 2}, {0, 1}, {2, 3}, {1, 3}},
                   {{0, 1, 0, 1}, {1, 1, 1, 3}, {2, 0, 1, 3}, {3, 1, 3, 4}});
        });
        test("strict CPU blocking", [&] {
            expect(run, {task(0, 5), task(1, 4, 2), task(2, 1)}, {{"s", 2, 4, 0}}, {},
                   {{0, 0, 0, 5}, {1, 0, 5, 9}, {2, 0, 9, 10}});
        });
        test("strict memory blocking", [&] {
            expect(run, {task(0, 5), task(1, 4, 1, 2), task(2, 1)}, {{"s", 4, 2, 0}}, {},
                   {{0, 0, 0, 5}, {1, 0, 5, 9}, {2, 0, 9, 10}});
        });
        test("CSV order across simultaneous releases", [&] {
            expect(run, {task(0, 3), task(1, 3), task(2, 2), task(3, 2)},
                   {{"s", 2, 2, 0}}, {{0, 3}, {1, 2}},
                   {{0, 0, 0, 3}, {1, 0, 0, 3}, {2, 0, 3, 5}, {3, 0, 3, 5}});
        });
        test("impossible resource", [&] {
            const std::vector<Task> tasks{task(0, 1, 2)};
            expectError([&] { run(tasks, one, graphFor(tasks, {})); }, "cannot fit");
        });
        test("no progress after completing independent work", [&] {
            const std::vector<Task> tasks{task(0, 1), task(1, 1), task(2, 1)};
            expectError([&] { run(tasks, one, graphFor(tasks, {{1, 2}, {2, 1}})); }, "no progress");
        });
        test("overflow", [&] {
            const std::vector<Task> tasks{task(0, std::numeric_limits<SimTime>::max()), task(1, 1)};
            expectError([&] { run(tasks, one, graphFor(tasks, {{0, 1}})); }, "overflows");
        });
        test("100 and 5000 task deterministic workloads", [&] {
            for (Index size : {100, 5000}) {
                std::vector<Task> tasks;
                std::vector<Row> expected;
                for (Index i = 0; i < size; ++i) {
                    tasks.push_back(task(i, 1));
                    expected.emplace_back(i, 0, i / 4, i / 4 + 1);
                }
                for (int repeat = 0; repeat < 3; ++repeat) {
                    expect(run, tasks, {{"s", 4, 4, 0}}, {}, expected);
                }
            }
        });
    }
    test("FIFO order and LPT order with reordered storage", [&] {
        const std::vector<Task> tasks{task(2, 4), task(0, 1), task(1, 4)};
        expect(&scheduleFIFO, tasks, one, {}, {{1, 0, 0, 1}, {2, 0, 1, 5}, {0, 0, 5, 9}});
        expect(&schedulePriorityLPT, tasks, one, {},
               {{2, 0, 0, 4}, {0, 0, 4, 8}, {1, 0, 8, 9}});
    });
    std::cout << passed << " passed, " << failed << " failed\n";
    return failed != 0;
}
