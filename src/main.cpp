#include "evaluation.h"
#include "graph.h"
#include "input.h"
#include "output.h"
#include "scheduler.h"

#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

enum class RequestedAlgorithms {
    FIFO,
    Priority,
    Both
};

void printUsage(const char* programName) {
    std::cerr << "Usage: " << programName
              << " <tasks.csv> <servers.csv> "
                 "[--algorithm fifo|priority|both]\n";
}

RequestedAlgorithms parseArguments(int argc, char* argv[]) {
    if (argc == 3) {
        return RequestedAlgorithms::Both;
    }
    if (argc != 5 || std::string(argv[3]) != "--algorithm") {
        throw std::invalid_argument("invalid command-line arguments");
    }

    const std::string selection = argv[4];
    if (selection == "fifo") {
        return RequestedAlgorithms::FIFO;
    }
    if (selection == "priority") {
        return RequestedAlgorithms::Priority;
    }
    if (selection == "both") {
        return RequestedAlgorithms::Both;
    }

    throw std::invalid_argument("unknown algorithm '" + selection + "'");
}

bool runAndPrint(SchedulingAlgorithm algorithm,
                 const std::vector<Task>& tasks,
                 const std::vector<Server>& servers,
                 const DependencyGraph& graph) {
    const ScheduleResult schedule =
        algorithm == SchedulingAlgorithm::FIFO
            ? scheduleFIFO(tasks, servers, graph)
            : schedulePriorityLPT(tasks, servers, graph);

    const EvaluationResult evaluation =
        evaluateSchedule(tasks, servers, graph, schedule);
    printResults(tasks, servers, schedule, evaluation, std::cout);
    return evaluation.feasible;
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc != 3 && argc != 5) {
        printUsage(argv[0]);
        return 2;
    }

    try {
        const RequestedAlgorithms requested = parseArguments(argc, argv);
        const std::vector<Task> tasks = loadTasks(argv[1]);
        const std::vector<Server> servers = loadServers(argv[2]);
        validateInput(tasks, servers);

        const DependencyGraph graph = buildDependencyGraph(tasks);
        validateGraph(tasks, graph);

        bool allFeasible = true;
        if (requested == RequestedAlgorithms::FIFO ||
            requested == RequestedAlgorithms::Both) {
            allFeasible =
                runAndPrint(SchedulingAlgorithm::FIFO, tasks, servers, graph) &&
                allFeasible;
        }
        if (requested == RequestedAlgorithms::Priority ||
            requested == RequestedAlgorithms::Both) {
            allFeasible = runAndPrint(SchedulingAlgorithm::PriorityLPT, tasks,
                                      servers, graph) &&
                          allFeasible;
        }

        return allFeasible ? 0 : 3;
    } catch (const std::invalid_argument& error) {
        std::cerr << "Error: " << error.what() << '\n';
        printUsage(argv[0]);
        return 2;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
