#include "scheduler.h"

#ifdef USE_SHARED_EVALUATOR
#include "evaluation.h"
#endif

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>
#include <tuple>

namespace {
using Index = std::size_t;
using Scheduler = decltype(&scheduleFIFO);
constexpr unsigned seed = 7205;
constexpr int repeats = 30;
const std::vector<Server> servers{
    {"s0", 8, 16, 0}, {"s1", 4, 12, 1}, {"s2", 6, 10, 2}, {"s3", 12, 24, 3}
};

struct Workload {
    std::vector<Task> tasks;
    DependencyGraph graph;
};

Workload generate(Index size) {
    Workload workload;
    workload.graph.dependents.resize(size);
    workload.graph.prerequisites.resize(size);
    workload.graph.initialInDegree.resize(size);
    std::mt19937 random(seed);
    for (Index i = 0; i < size; ++i) {
        Task task;
        task.id = std::to_string(i);
        task.inputOrder = i;
        task.duration = 10 + random() % 191;
        task.cpu = 1 + random() % 4;
        task.memory = 1 + random() % 8;
        workload.graph.taskIndexById.emplace(task.id, i);
        if (i >= 8 && random() % 4 != 0) {
            const Index from = random() % i;
            task.dependencyIds.push_back(workload.tasks[from].id);
            workload.graph.dependents[from].push_back(i);
            workload.graph.prerequisites[i].push_back(from);
            ++workload.graph.initialInDegree[i];
        }
        workload.tasks.push_back(std::move(task));
    }
    return workload;
}

void verify(const Workload& workload, const ScheduleResult& result) {
#ifdef USE_SHARED_EVALUATOR
    if (!evaluateSchedule(workload.tasks, servers, workload.graph, result).feasible) {
        throw std::runtime_error("Shared evaluator rejected a schedule");
    }
#else
    const auto& tasks = workload.tasks;
    if (result.entries.size() != tasks.size()) {
        throw std::runtime_error("Wrong number of scheduled tasks");
    }
    std::vector<const ScheduleEntry*> byTask(tasks.size());
    // Positive capacities are recovered from the signed resource deltas.
    using Event = std::tuple<SimTime, bool, ResourceAmount, ResourceAmount>;
    std::vector<std::vector<Event>> events(servers.size());
    SimTime end = 0;
    for (const auto& entry : result.entries) {
        if (entry.taskIndex >= tasks.size() || entry.serverIndex >= servers.size() ||
            byTask[entry.taskIndex] || entry.startTime < 0 ||
            entry.finishTime < entry.startTime ||
            entry.finishTime - entry.startTime != tasks[entry.taskIndex].duration) {
            throw std::runtime_error("Invalid schedule entry");
        }
        byTask[entry.taskIndex] = &entry;
        end = std::max(end, entry.finishTime);
        const auto& task = tasks[entry.taskIndex];
        events[entry.serverIndex].emplace_back(entry.startTime, true, task.cpu, task.memory);
        events[entry.serverIndex].emplace_back(entry.finishTime, false, -task.cpu, -task.memory);
    }
    for (Index i = 0; i < tasks.size(); ++i) {
        for (Index prerequisite : workload.graph.prerequisites[i]) {
            if (byTask[prerequisite]->finishTime > byTask[i]->startTime) {
                throw std::runtime_error("Dependency violated");
            }
        }
    }
    for (Index i = 0; i < servers.size(); ++i) {
        std::sort(events[i].begin(), events[i].end());
        ResourceAmount cpu = 0;
        ResourceAmount memory = 0;
        for (const auto& event : events[i]) {
            cpu += std::get<2>(event);
            memory += std::get<3>(event);
            if (cpu < 0 || cpu > servers[i].cpuCapacity ||
                memory < 0 || memory > servers[i].memoryCapacity) {
                throw std::runtime_error("Server capacity violated");
            }
        }
    }
    if (end != result.makespan) {
        throw std::runtime_error("Incorrect makespan");
    }
#endif
}

struct Measurements {
    SimTime makespan = 0;
    std::vector<double> micros;

    void add(const ScheduleResult& result) {
        if (!micros.empty() && result.makespan != makespan) {
            throw std::runtime_error("Nondeterministic makespan");
        }
        makespan = result.makespan;
        micros.push_back(result.schedulingRuntimeNanoseconds / 1000.0);
    }

    void print(Index size, const char* name) const {
        double mean = 0;
        for (double value : micros) {
            mean += value;
        }
        mean /= micros.size();
        double squared = 0;
        for (double value : micros) {
            squared += (value - mean) * (value - mean);
        }
        std::cout << size << ',' << name << ',' << mean << ','
                  << std::sqrt(squared / (micros.size() - 1)) << ',' << makespan << '\n';
    }
};
}

int main() {
    std::cout << "tasks,algorithm,mean_us,sample_sd_us,makespan\n"
              << std::fixed << std::setprecision(2);
    for (Index size : {500, 2500, 10000}) {
        const Workload workload = generate(size);
        const Scheduler schedulers[]{&scheduleFIFO, &schedulePriorityLPT};
        Measurements measurements[2];
        for (int repetition = -2; repetition < repeats; ++repetition) {
            for (int offset = 0; offset < 2; ++offset) {
                const int index = (repetition + 2 + offset) % 2;
                const auto result = schedulers[index](workload.tasks, servers, workload.graph);
                verify(workload, result);
                if (repetition >= 0) {
                    measurements[index].add(result);
                }
            }
        }
        measurements[0].print(size, "FIFO");
        measurements[1].print(size, "LPT");
    }
}
