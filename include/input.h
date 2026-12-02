#ifndef CLOUD_TASK_SCHEDULER_INPUT_H
#define CLOUD_TASK_SCHEDULER_INPUT_H

#include "models.h"

#include <string>
#include <vector>

std::vector<Task> loadTasks(const std::string& path);
std::vector<Server> loadServers(const std::string& path);

void validateInput(const std::vector<Task>& tasks,
                   const std::vector<Server>& servers);

#endif
