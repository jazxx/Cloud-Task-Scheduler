#include "scheduler.h"

#include <algorithm>
#include <chrono>
#include <deque>
#include <limits>
#include <numeric>
#include <queue>
#include <stdexcept>

namespace {
using Index = std::size_t;

struct Capacity {
    ResourceAmount cpu;
    ResourceAmount memory;

    bool fits(const Task& task) const {
        return cpu >= task.cpu && memory >= task.memory;
    }
};

struct FIFO {
    std::deque<Index> tasks;

    bool empty() const { return tasks.empty(); }
    Index top() const { return tasks.front(); }
    void push(Index index) { tasks.push_back(index); }
    void pop() { tasks.pop_front(); }
};

struct LptOrder {
    const std::vector<Task>& tasks;

    bool operator()(Index left, Index right) const {
        if (tasks[left].duration != tasks[right].duration) {
            return tasks[left].duration < tasks[right].duration;
        }
        if (tasks[left].inputOrder != tasks[right].inputOrder) {
            return tasks[left].inputOrder > tasks[right].inputOrder;
        }
        return left > right;
    }
};

struct LaterFinish {
    bool operator()(const ScheduleEntry& left, const ScheduleEntry& right) const {
        return left.finishTime > right.finishTime;
    }
};

template <typename ReadyQueue>
ScheduleResult schedule(const std::vector<Task>& tasks,
                        const std::vector<Server>& servers,
                        const DependencyGraph& graph,
                        SchedulingAlgorithm algorithm,
                        ReadyQueue ready) {
    const auto start = std::chrono::steady_clock::now();
    if (graph.initialInDegree.size() != tasks.size() ||
        graph.dependents.size() != tasks.size()) {
        throw std::invalid_argument("Dependency graph size does not match the tasks");
    }

    std::vector<Capacity> available;
    available.reserve(servers.size());
    for (const Server& server : servers) {
        if (server.cpuCapacity <= 0 || server.memoryCapacity <= 0) {
            throw std::invalid_argument("Nonpositive capacity for server " + server.id);
        }
        available.push_back({server.cpuCapacity, server.memoryCapacity});
    }
    std::vector<Index> serverOrder(servers.size());
    std::iota(serverOrder.begin(), serverOrder.end(), Index{0});
    std::stable_sort(serverOrder.begin(), serverOrder.end(), [&](Index a, Index b) {
        return servers[a].inputOrder < servers[b].inputOrder;
    });

    auto byInputOrder = [&](Index a, Index b) {
        if (tasks[a].inputOrder != tasks[b].inputOrder) {
            return tasks[a].inputOrder < tasks[b].inputOrder;
        }
        return a < b;
    };
    auto remaining = graph.initialInDegree;
    std::vector<Index> newlyReady;
    auto publishReady = [&] {
        std::sort(newlyReady.begin(), newlyReady.end(), byInputOrder);
        for (Index index : newlyReady) {
            ready.push(index);
        }
        newlyReady.clear();
    };

    for (Index index = 0; index < tasks.size(); ++index) {
        const Task& task = tasks[index];
        if (task.duration <= 0 || task.cpu <= 0 || task.memory <= 0) {
            throw std::invalid_argument("Nonpositive duration or requirement for task " + task.id);
        }
        if (std::none_of(available.begin(), available.end(), [&](const Capacity& capacity) {
                return capacity.fits(task);
            })) {
            throw std::runtime_error("Task " + task.id + " cannot fit on any server");
        }
        if (remaining[index] == 0) {
            newlyReady.push_back(index);
        }
    }
    publishReady();

    ScheduleResult result;
    result.algorithm = algorithm;
    result.entries.reserve(tasks.size());
    std::priority_queue<ScheduleEntry, std::vector<ScheduleEntry>, LaterFinish> running;
    SimTime now = 0;
    Index completed = 0;
    while (completed < tasks.size()) {
        while (!ready.empty()) {
            const Index index = ready.top();
            const Task& task = tasks[index];
            const auto server = std::find_if(serverOrder.begin(), serverOrder.end(), [&](Index s) {
                return available[s].fits(task);
            });
            if (server == serverOrder.end()) {
                break;
            }
            if (task.duration > std::numeric_limits<SimTime>::max() - now) {
                throw std::overflow_error("Finish time overflows for task " + task.id);
            }
            available[*server].cpu -= task.cpu;
            available[*server].memory -= task.memory;
            ready.pop();
            const ScheduleEntry entry{index, *server, now, now + task.duration};
            result.entries.push_back(entry);
            running.push(entry);
        }

        if (running.empty()) {
            throw std::runtime_error("Scheduling made no progress with unfinished tasks");
        }

        now = running.top().finishTime;
        do {
            const ScheduleEntry entry = running.top();
            running.pop();
            const Task& task = tasks[entry.taskIndex];
            available[entry.serverIndex].cpu += task.cpu;
            available[entry.serverIndex].memory += task.memory;
            ++completed;
            for (Index dependent : graph.dependents[entry.taskIndex]) {
                if (dependent >= tasks.size() || remaining[dependent] == 0) {
                    throw std::invalid_argument("Invalid dependency graph edge");
                }
                if (--remaining[dependent] == 0) {
                    newlyReady.push_back(dependent);
                }
            }
        } while (!running.empty() && running.top().finishTime == now);
        publishReady();
    }

    result.makespan = now;
    result.schedulingRuntimeNanoseconds = std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now() - start).count();
    return result;
}
} // namespace

ScheduleResult scheduleFIFO(const std::vector<Task>& tasks,
                            const std::vector<Server>& servers,
                            const DependencyGraph& graph) {
    return schedule(tasks, servers, graph, SchedulingAlgorithm::FIFO, FIFO{});
}

ScheduleResult schedulePriorityLPT(const std::vector<Task>& tasks,
                                   const std::vector<Server>& servers,
                                   const DependencyGraph& graph) {
    std::priority_queue<Index, std::vector<Index>, LptOrder> ready(LptOrder{tasks});
    return schedule(tasks, servers, graph, SchedulingAlgorithm::PriorityLPT, std::move(ready));
}
