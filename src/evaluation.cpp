#include "evaluation.h"

#include <algorithm>
#include <limits>
#include <string>
#include <vector>

namespace {

struct ResourceEvent {
    SimTime time = 0;
    bool allocation = false;
    std::size_t taskIndex = 0;
};

void addError(EvaluationResult& result, const std::string& message) {
    result.errors.push_back(message);
}

bool hasValidDimensions(const std::vector<Task>& tasks,
                        const DependencyGraph& graph) {
    return graph.dependents.size() == tasks.size() &&
           graph.prerequisites.size() == tasks.size() &&
           graph.initialInDegree.size() == tasks.size();
}

}  // namespace

EvaluationResult evaluateSchedule(const std::vector<Task>& tasks,
                                  const std::vector<Server>& servers,
                                  const DependencyGraph& graph,
                                  const ScheduleResult& schedule) {
    EvaluationResult result;

    if (tasks.empty()) {
        addError(result, "cannot evaluate a schedule for an empty task list");
    }
    if (servers.empty()) {
        addError(result, "cannot evaluate a schedule without servers");
    }
    if (!hasValidDimensions(tasks, graph)) {
        addError(result, "dependency graph dimensions do not match the task list");
    }
    if (schedule.schedulingRuntimeNanoseconds < 0) {
        addError(result, "scheduling runtime cannot be negative");
    }
    if (schedule.entries.size() != tasks.size()) {
        addError(result, "schedule contains " +
                             std::to_string(schedule.entries.size()) +
                             " entries for " + std::to_string(tasks.size()) +
                             " tasks");
    }

    std::vector<std::size_t> occurrenceCount(tasks.size(), 0);
    std::vector<const ScheduleEntry*> entryByTask(tasks.size(), nullptr);
    std::vector<std::vector<ResourceEvent>> serverEvents(servers.size());
    SimTime calculatedMakespan = 0;

    for (const ScheduleEntry& entry : schedule.entries) {
        if (entry.taskIndex >= tasks.size()) {
            addError(result, "schedule entry references an unknown task index " +
                                 std::to_string(entry.taskIndex));
            continue;
        }

        const Task& task = tasks[entry.taskIndex];
        ++occurrenceCount[entry.taskIndex];
        if (entryByTask[entry.taskIndex] == nullptr) {
            entryByTask[entry.taskIndex] = &entry;
        }

        if (entry.serverIndex >= servers.size()) {
            addError(result, "task '" + task.id +
                                 "' references an unknown server index " +
                                 std::to_string(entry.serverIndex));
        }

        bool validInterval = true;
        if (entry.startTime < 0) {
            addError(result, "task '" + task.id + "' has a negative start time");
            validInterval = false;
        }
        if (task.duration <= 0) {
            addError(result, "task '" + task.id + "' has a nonpositive duration");
            validInterval = false;
        }

        if (validInterval &&
            entry.startTime > std::numeric_limits<SimTime>::max() - task.duration) {
            addError(result, "task '" + task.id + "' finish time overflows");
            validInterval = false;
        } else if (validInterval &&
                   entry.finishTime != entry.startTime + task.duration) {
            addError(result, "task '" + task.id +
                                 "' finish time does not equal start plus duration");
            validInterval = false;
        }

        if (entry.finishTime < entry.startTime) {
            addError(result, "task '" + task.id + "' finishes before it starts");
            validInterval = false;
        }

        if (entry.finishTime >= 0) {
            calculatedMakespan = std::max(calculatedMakespan, entry.finishTime);
        }

        if (entry.serverIndex < servers.size() && entry.startTime >= 0 &&
            entry.finishTime > entry.startTime) {
            serverEvents[entry.serverIndex].push_back(
                {entry.startTime, true, entry.taskIndex});
            serverEvents[entry.serverIndex].push_back(
                {entry.finishTime, false, entry.taskIndex});
        }
    }

    for (std::size_t taskIndex = 0; taskIndex < tasks.size(); ++taskIndex) {
        if (occurrenceCount[taskIndex] == 0) {
            addError(result, "task '" + tasks[taskIndex].id +
                                 "' is missing from the schedule");
        } else if (occurrenceCount[taskIndex] > 1) {
            addError(result, "task '" + tasks[taskIndex].id +
                                 "' appears more than once in the schedule");
        }
    }

    if (hasValidDimensions(tasks, graph)) {
        for (std::size_t taskIndex = 0; taskIndex < tasks.size(); ++taskIndex) {
            const ScheduleEntry* const taskEntry = entryByTask[taskIndex];
            if (taskEntry == nullptr) {
                continue;
            }

            for (const std::size_t prerequisite : graph.prerequisites[taskIndex]) {
                if (prerequisite >= tasks.size()) {
                    addError(result, "dependency graph contains an invalid prerequisite "
                                     "index");
                    continue;
                }

                const ScheduleEntry* const prerequisiteEntry =
                    entryByTask[prerequisite];
                if (prerequisiteEntry == nullptr) {
                    continue;
                }
                if (prerequisiteEntry->finishTime > taskEntry->startTime) {
                    addError(result, "task '" + tasks[taskIndex].id +
                                         "' starts before prerequisite '" +
                                         tasks[prerequisite].id + "' finishes");
                }
            }
        }
    }

    for (std::size_t serverIndex = 0; serverIndex < servers.size(); ++serverIndex) {
        std::vector<ResourceEvent>& events = serverEvents[serverIndex];
        std::sort(events.begin(), events.end(),
                  [](const ResourceEvent& left, const ResourceEvent& right) {
                      if (left.time != right.time) {
                          return left.time < right.time;
                      }
                      if (left.allocation != right.allocation) {
                          return !left.allocation;
                      }
                      return left.taskIndex < right.taskIndex;
                  });

        ResourceAmount usedCpu = 0;
        ResourceAmount usedMemory = 0;

        for (const ResourceEvent& event : events) {
            const Task& task = tasks[event.taskIndex];
            if (task.cpu <= 0 || task.memory <= 0) {
                addError(result, "task '" + task.id +
                                     "' has invalid resource requirements");
                continue;
            }

            if (!event.allocation) {
                if (usedCpu < task.cpu || usedMemory < task.memory) {
                    addError(result, "resource accounting became negative on server '" +
                                         servers[serverIndex].id + "'");
                    usedCpu = std::max<ResourceAmount>(0, usedCpu - task.cpu);
                    usedMemory =
                        std::max<ResourceAmount>(0, usedMemory - task.memory);
                } else {
                    usedCpu -= task.cpu;
                    usedMemory -= task.memory;
                }
                continue;
            }

            if (usedCpu > std::numeric_limits<ResourceAmount>::max() - task.cpu ||
                usedMemory >
                    std::numeric_limits<ResourceAmount>::max() - task.memory) {
                addError(result, "resource arithmetic overflow on server '" +
                                     servers[serverIndex].id + "'");
                continue;
            }

            usedCpu += task.cpu;
            usedMemory += task.memory;

            if (usedCpu > servers[serverIndex].cpuCapacity) {
                addError(result, "CPU capacity exceeded on server '" +
                                     servers[serverIndex].id + "' at time " +
                                     std::to_string(event.time));
            }
            if (usedMemory > servers[serverIndex].memoryCapacity) {
                addError(result, "memory capacity exceeded on server '" +
                                     servers[serverIndex].id + "' at time " +
                                     std::to_string(event.time));
            }
        }

        if (usedCpu != 0 || usedMemory != 0) {
            addError(result, "resources were not fully released on server '" +
                                 servers[serverIndex].id + "'");
        }
    }

    result.makespan = calculatedMakespan;
    if (schedule.makespan != calculatedMakespan) {
        addError(result, "reported makespan " + std::to_string(schedule.makespan) +
                             " does not match calculated makespan " +
                             std::to_string(calculatedMakespan));
    }

    result.feasible = result.errors.empty();
    return result;
}
