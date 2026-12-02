#include "input.h"

#include <algorithm>
#include <charconv>
#include <cctype>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace {

std::string trim(const std::string& value) {
    std::size_t begin = 0;
    while (begin < value.size() &&
           std::isspace(static_cast<unsigned char>(value[begin])) != 0) {
        ++begin;
    }

    std::size_t end = value.size();
    while (end > begin &&
           std::isspace(static_cast<unsigned char>(value[end - 1])) != 0) {
        --end;
    }

    return value.substr(begin, end - begin);
}

std::vector<std::string> splitPreservingEmpty(const std::string& value,
                                               char delimiter) {
    std::vector<std::string> fields;
    std::size_t start = 0;

    while (true) {
        const std::size_t delimiterPosition = value.find(delimiter, start);
        if (delimiterPosition == std::string::npos) {
            fields.push_back(value.substr(start));
            break;
        }

        fields.push_back(value.substr(start, delimiterPosition - start));
        start = delimiterPosition + 1;
    }

    return fields;
}

[[noreturn]] void fileError(const std::string& path,
                            std::size_t lineNumber,
                            const std::string& message) {
    throw std::runtime_error(path + ":" + std::to_string(lineNumber) + ": " +
                             message);
}

void removeUtf8Bom(std::string& value) {
    static const std::string bom = "\xEF\xBB\xBF";
    if (value.compare(0, bom.size(), bom) == 0) {
        value.erase(0, bom.size());
    }
}

void validateHeader(const std::string& path,
                    const std::string& line,
                    const std::vector<std::string>& expectedFields) {
    if (line.find('"') != std::string::npos) {
        fileError(path, 1, "quoted CSV headers are not supported");
    }

    std::vector<std::string> actualFields = splitPreservingEmpty(line, ',');
    if (!actualFields.empty()) {
        removeUtf8Bom(actualFields.front());
    }
    for (std::string& field : actualFields) {
        field = trim(field);
    }

    if (actualFields != expectedFields) {
        fileError(path, 1, "unexpected CSV header");
    }
}

std::int64_t parsePositiveInteger(const std::string& path,
                                  std::size_t lineNumber,
                                  const std::string& fieldName,
                                  const std::string& rawValue) {
    const std::string value = trim(rawValue);
    if (value.empty()) {
        fileError(path, lineNumber, "missing " + fieldName);
    }

    std::int64_t parsedValue = 0;
    const char* const begin = value.data();
    const char* const end = begin + value.size();
    const std::from_chars_result result = std::from_chars(begin, end, parsedValue);

    if (result.ec == std::errc::result_out_of_range) {
        fileError(path, lineNumber, fieldName + " is outside the 64-bit integer range");
    }
    if (result.ec != std::errc() || result.ptr != end) {
        fileError(path, lineNumber, "invalid numeric value for " + fieldName +
                                        ": '" + value + "'");
    }
    if (parsedValue <= 0) {
        fileError(path, lineNumber, fieldName + " must be a positive integer");
    }

    return parsedValue;
}

std::vector<std::string> parseDependencies(const std::string& path,
                                           std::size_t lineNumber,
                                           const std::string& taskId,
                                           const std::string& rawValue) {
    const std::string value = trim(rawValue);
    if (value.empty()) {
        return {};
    }

    std::vector<std::string> dependencies = splitPreservingEmpty(value, ';');
    std::unordered_set<std::string> seen;

    for (std::string& dependency : dependencies) {
        dependency = trim(dependency);
        if (dependency.empty()) {
            fileError(path, lineNumber, "empty dependency identifier");
        }
        if (dependency == taskId) {
            fileError(path, lineNumber,
                      "task '" + taskId + "' cannot depend on itself");
        }
        if (!seen.insert(dependency).second) {
            fileError(path, lineNumber,
                      "duplicate dependency '" + dependency + "' for task '" +
                          taskId + "'");
        }
    }

    return dependencies;
}

void ensureUnquotedRecord(const std::string& path,
                          std::size_t lineNumber,
                          const std::string& line) {
    if (line.find('"') != std::string::npos) {
        fileError(path, lineNumber, "quoted CSV fields are not supported");
    }
}

}  // namespace

std::vector<Task> loadTasks(const std::string& path) {
    std::ifstream input(path);
    if (!input.is_open()) {
        throw std::runtime_error("unable to open task file '" + path + "'");
    }

    std::string line;
    if (!std::getline(input, line)) {
        throw std::runtime_error("task file '" + path + "' is empty");
    }

    validateHeader(path, line,
                   {"task_id", "duration", "cpu", "memory", "dependencies"});

    std::vector<Task> tasks;
    std::unordered_map<std::string, std::size_t> identifierLines;
    std::size_t lineNumber = 1;

    while (std::getline(input, line)) {
        ++lineNumber;
        if (trim(line).empty()) {
            continue;
        }

        ensureUnquotedRecord(path, lineNumber, line);
        std::vector<std::string> fields = splitPreservingEmpty(line, ',');
        if (fields.size() != 5) {
            fileError(path, lineNumber, "expected 5 CSV columns, found " +
                                            std::to_string(fields.size()));
        }

        const std::string taskId = trim(fields[0]);
        if (taskId.empty()) {
            fileError(path, lineNumber, "missing task_id");
        }

        const auto previous = identifierLines.find(taskId);
        if (previous != identifierLines.end()) {
            fileError(path, lineNumber,
                      "duplicate task_id '" + taskId + "' (first seen on line " +
                          std::to_string(previous->second) + ")");
        }
        identifierLines.emplace(taskId, lineNumber);

        Task task;
        task.id = taskId;
        task.duration = parsePositiveInteger(path, lineNumber, "duration", fields[1]);
        task.cpu = parsePositiveInteger(path, lineNumber, "cpu", fields[2]);
        task.memory = parsePositiveInteger(path, lineNumber, "memory", fields[3]);
        task.dependencyIds =
            parseDependencies(path, lineNumber, taskId, fields[4]);
        task.inputOrder = tasks.size();
        tasks.push_back(std::move(task));
    }

    if (tasks.empty()) {
        throw std::runtime_error("task file '" + path + "' contains no task records");
    }

    return tasks;
}

std::vector<Server> loadServers(const std::string& path) {
    std::ifstream input(path);
    if (!input.is_open()) {
        throw std::runtime_error("unable to open server file '" + path + "'");
    }

    std::string line;
    if (!std::getline(input, line)) {
        throw std::runtime_error("server file '" + path + "' is empty");
    }

    validateHeader(path, line, {"server_id", "cpu_capacity", "memory_capacity"});

    std::vector<Server> servers;
    std::unordered_map<std::string, std::size_t> identifierLines;
    std::size_t lineNumber = 1;

    while (std::getline(input, line)) {
        ++lineNumber;
        if (trim(line).empty()) {
            continue;
        }

        ensureUnquotedRecord(path, lineNumber, line);
        std::vector<std::string> fields = splitPreservingEmpty(line, ',');
        if (fields.size() != 3) {
            fileError(path, lineNumber, "expected 3 CSV columns, found " +
                                            std::to_string(fields.size()));
        }

        const std::string serverId = trim(fields[0]);
        if (serverId.empty()) {
            fileError(path, lineNumber, "missing server_id");
        }

        const auto previous = identifierLines.find(serverId);
        if (previous != identifierLines.end()) {
            fileError(path, lineNumber,
                      "duplicate server_id '" + serverId +
                          "' (first seen on line " +
                          std::to_string(previous->second) + ")");
        }
        identifierLines.emplace(serverId, lineNumber);

        Server server;
        server.id = serverId;
        server.cpuCapacity =
            parsePositiveInteger(path, lineNumber, "cpu_capacity", fields[1]);
        server.memoryCapacity =
            parsePositiveInteger(path, lineNumber, "memory_capacity", fields[2]);
        server.inputOrder = servers.size();
        servers.push_back(std::move(server));
    }

    if (servers.empty()) {
        throw std::runtime_error("server file '" + path +
                                 "' contains no server records");
    }

    return servers;
}

void validateInput(const std::vector<Task>& tasks,
                   const std::vector<Server>& servers) {
    if (tasks.empty()) {
        throw std::runtime_error("task list must not be empty");
    }
    if (servers.empty()) {
        throw std::runtime_error("server list must not be empty");
    }

    std::unordered_set<std::string> taskIdentifiers;
    for (const Task& task : tasks) {
        if (task.id.empty()) {
            throw std::runtime_error("task identifier must not be empty");
        }
        if (!taskIdentifiers.insert(task.id).second) {
            throw std::runtime_error("duplicate task identifier '" + task.id + "'");
        }
        if (task.duration <= 0 || task.cpu <= 0 || task.memory <= 0) {
            throw std::runtime_error("task '" + task.id +
                                     "' must have positive duration, CPU, and memory");
        }
    }

    std::unordered_set<std::string> serverIdentifiers;
    for (const Server& server : servers) {
        if (server.id.empty()) {
            throw std::runtime_error("server identifier must not be empty");
        }
        if (!serverIdentifiers.insert(server.id).second) {
            throw std::runtime_error("duplicate server identifier '" + server.id +
                                     "'");
        }
        if (server.cpuCapacity <= 0 || server.memoryCapacity <= 0) {
            throw std::runtime_error("server '" + server.id +
                                     "' must have positive CPU and memory capacities");
        }
    }

    for (const Task& task : tasks) {
        std::unordered_set<std::string> dependencies;
        for (const std::string& dependency : task.dependencyIds) {
            if (dependency.empty()) {
                throw std::runtime_error("task '" + task.id +
                                         "' has an empty dependency identifier");
            }
            if (dependency == task.id) {
                throw std::runtime_error("task '" + task.id +
                                         "' cannot depend on itself");
            }
            if (!dependencies.insert(dependency).second) {
                throw std::runtime_error("task '" + task.id +
                                         "' repeats dependency '" + dependency + "'");
            }
            if (taskIdentifiers.count(dependency) == 0) {
                throw std::runtime_error("task '" + task.id +
                                         "' references unknown dependency '" +
                                         dependency + "'");
            }
        }

        const bool fitsAnyServer =
            std::any_of(servers.begin(), servers.end(), [&task](const Server& server) {
                return task.cpu <= server.cpuCapacity &&
                       task.memory <= server.memoryCapacity;
            });
        if (!fitsAnyServer) {
            throw std::runtime_error("task '" + task.id +
                                     "' cannot fit on any available server");
        }
    }
}
