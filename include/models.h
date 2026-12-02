#ifndef CLOUD_TASK_SCHEDULER_MODELS_H
#define CLOUD_TASK_SCHEDULER_MODELS_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

using SimTime = std::int64_t;
using ResourceAmount = std::int64_t;

struct Task {
    std::string id;
    SimTime duration = 0;
    ResourceAmount cpu = 0;
    ResourceAmount memory = 0;
    std::vector<std::string> dependencyIds;
    std::size_t inputOrder = 0;
};

struct Server {
    std::string id;
    ResourceAmount cpuCapacity = 0;
    ResourceAmount memoryCapacity = 0;
    std::size_t inputOrder = 0;
};

struct DependencyGraph {
    std::unordered_map<std::string, std::size_t> taskIndexById;
    std::vector<std::vector<std::size_t>> dependents;
    std::vector<std::vector<std::size_t>> prerequisites;
    std::vector<std::size_t> initialInDegree;
};

struct ScheduleEntry {
    std::size_t taskIndex = 0;
    std::size_t serverIndex = 0;
    SimTime startTime = 0;
    SimTime finishTime = 0;
};

enum class SchedulingAlgorithm {
    FIFO,
    PriorityLPT
};

struct ScheduleResult {
    SchedulingAlgorithm algorithm = SchedulingAlgorithm::FIFO;
    std::vector<ScheduleEntry> entries;
    SimTime makespan = 0;
    std::int64_t schedulingRuntimeNanoseconds = 0;
};

struct EvaluationResult {
    bool feasible = false;
    SimTime makespan = 0;
    std::vector<std::string> errors;
};

#endif
