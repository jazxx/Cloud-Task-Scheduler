#ifndef CLOUD_TASK_SCHEDULER_GRAPH_H
#define CLOUD_TASK_SCHEDULER_GRAPH_H

#include "models.h"

#include <cstddef>
#include <vector>

DependencyGraph buildDependencyGraph(const std::vector<Task>& tasks);

std::vector<std::size_t> topologicalSort(const DependencyGraph& graph);

void validateGraph(const std::vector<Task>& tasks,
                   const DependencyGraph& graph);

#endif
