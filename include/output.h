#ifndef CLOUD_TASK_SCHEDULER_OUTPUT_H
#define CLOUD_TASK_SCHEDULER_OUTPUT_H

#include "models.h"

#include <ostream>
#include <string>
#include <vector>

std::string schedulingAlgorithmName(SchedulingAlgorithm algorithm);

void printResults(const std::vector<Task>& tasks,
                  const std::vector<Server>& servers,
                  const ScheduleResult& schedule,
                  const EvaluationResult& evaluation,
                  std::ostream& output);

#endif
