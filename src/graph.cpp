#include "graph.h"

#include <queue>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <vector>

DependencyGraph buildDependencyGraph(const std::vector<Task>& tasks) {
    if (tasks.empty()) {
        throw std::runtime_error("cannot build a dependency graph for an empty task list");
    }

    DependencyGraph graph;
    graph.dependents.resize(tasks.size());
    graph.prerequisites.resize(tasks.size());
    graph.initialInDegree.assign(tasks.size(), 0);

    for (std::size_t index = 0; index < tasks.size(); ++index) {
        if (tasks[index].id.empty()) {
            throw std::runtime_error("task identifier must not be empty");
        }
        if (!graph.taskIndexById.emplace(tasks[index].id, index).second) {
            throw std::runtime_error("duplicate task identifier '" + tasks[index].id +
                                     "'");
        }
    }

    for (std::size_t taskIndex = 0; taskIndex < tasks.size(); ++taskIndex) {
        std::unordered_set<std::size_t> resolvedDependencies;

        for (const std::string& dependencyId : tasks[taskIndex].dependencyIds) {
            const auto dependency = graph.taskIndexById.find(dependencyId);
            if (dependency == graph.taskIndexById.end()) {
                throw std::runtime_error("task '" + tasks[taskIndex].id +
                                         "' references unknown dependency '" +
                                         dependencyId + "'");
            }

            const std::size_t dependencyIndex = dependency->second;
            if (dependencyIndex == taskIndex) {
                throw std::runtime_error("task '" + tasks[taskIndex].id +
                                         "' cannot depend on itself");
            }
            if (!resolvedDependencies.insert(dependencyIndex).second) {
                throw std::runtime_error("task '" + tasks[taskIndex].id +
                                         "' repeats dependency '" + dependencyId + "'");
            }

            graph.prerequisites[taskIndex].push_back(dependencyIndex);
            graph.dependents[dependencyIndex].push_back(taskIndex);
            ++graph.initialInDegree[taskIndex];
        }
    }

    return graph;
}

std::vector<std::size_t> topologicalSort(const DependencyGraph& graph) {
    const std::size_t taskCount = graph.initialInDegree.size();
    if (graph.dependents.size() != taskCount ||
        graph.prerequisites.size() != taskCount) {
        throw std::runtime_error("dependency graph dimensions are inconsistent");
    }

    std::vector<std::size_t> workingInDegree = graph.initialInDegree;
    std::queue<std::size_t> ready;
    std::vector<std::size_t> ordering;
    ordering.reserve(taskCount);

    for (std::size_t taskIndex = 0; taskIndex < taskCount; ++taskIndex) {
        if (workingInDegree[taskIndex] == 0) {
            ready.push(taskIndex);
        }
    }

    while (!ready.empty()) {
        const std::size_t taskIndex = ready.front();
        ready.pop();
        ordering.push_back(taskIndex);

        for (const std::size_t dependent : graph.dependents[taskIndex]) {
            if (dependent >= taskCount) {
                throw std::runtime_error("dependency graph contains an invalid task index");
            }
            if (workingInDegree[dependent] == 0) {
                throw std::runtime_error("dependency graph contains inconsistent in-degrees");
            }

            --workingInDegree[dependent];
            if (workingInDegree[dependent] == 0) {
                ready.push(dependent);
            }
        }
    }

    if (ordering.size() != taskCount) {
        throw std::runtime_error("dependency graph contains a cycle");
    }

    return ordering;
}

void validateGraph(const std::vector<Task>& tasks,
                   const DependencyGraph& graph) {
    if (graph.initialInDegree.size() != tasks.size() ||
        graph.dependents.size() != tasks.size() ||
        graph.prerequisites.size() != tasks.size() ||
        graph.taskIndexById.size() != tasks.size()) {
        throw std::runtime_error("dependency graph does not match the task list");
    }

    for (std::size_t index = 0; index < tasks.size(); ++index) {
        const auto mappedIndex = graph.taskIndexById.find(tasks[index].id);
        if (mappedIndex == graph.taskIndexById.end() || mappedIndex->second != index) {
            throw std::runtime_error("dependency graph task lookup is inconsistent for '" +
                                     tasks[index].id + "'");
        }
        if (graph.initialInDegree[index] != graph.prerequisites[index].size()) {
            throw std::runtime_error("dependency graph in-degree is inconsistent for '" +
                                     tasks[index].id + "'");
        }
    }

    static_cast<void>(topologicalSort(graph));
}
