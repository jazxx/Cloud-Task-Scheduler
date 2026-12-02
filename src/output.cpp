#include "output.h"

#include <iomanip>
#include <ostream>
#include <string>

std::string schedulingAlgorithmName(SchedulingAlgorithm algorithm) {
    switch (algorithm) {
        case SchedulingAlgorithm::FIFO:
            return "FIFO";
        case SchedulingAlgorithm::PriorityLPT:
            return "Priority LPT";
    }
    return "Unknown";
}

void printResults(const std::vector<Task>& tasks,
                  const std::vector<Server>& servers,
                  const ScheduleResult& schedule,
                  const EvaluationResult& evaluation,
                  std::ostream& output) {
    output << "\nScheduling strategy: "
           << schedulingAlgorithmName(schedule.algorithm) << '\n';
    output << "Tasks: " << tasks.size() << '\n';
    output << "Servers: " << servers.size() << "\n\n";

    output << std::left << std::setw(18) << "Task" << std::setw(18) << "Server"
           << std::right << std::setw(14) << "Start" << std::setw(14) << "Finish"
           << '\n';
    output << std::string(64, '-') << '\n';

    for (const ScheduleEntry& entry : schedule.entries) {
        const std::string taskId =
            entry.taskIndex < tasks.size() ? tasks[entry.taskIndex].id : "<invalid>";
        const std::string serverId = entry.serverIndex < servers.size()
                                         ? servers[entry.serverIndex].id
                                         : "<invalid>";

        output << std::left << std::setw(18) << taskId << std::setw(18) << serverId
               << std::right << std::setw(14) << entry.startTime << std::setw(14)
               << entry.finishTime << '\n';
    }

    output << "\nSchedule feasibility: "
           << (evaluation.feasible ? "valid" : "invalid") << '\n';
    output << "Total tasks scheduled: " << schedule.entries.size() << " out of "
           << tasks.size() << '\n';
    output << "Makespan: " << evaluation.makespan << " time units\n";
    output << "Scheduling runtime: " << std::fixed << std::setprecision(3)
           << static_cast<double>(schedule.schedulingRuntimeNanoseconds) / 1000.0
           << " microseconds\n";

    if (!evaluation.errors.empty()) {
        output << "Validation errors:\n";
        for (const std::string& error : evaluation.errors) {
            output << "  - " << error << '\n';
        }
    }
}
