#ifndef CLOUD_TASK_SCHEDULER_EVALUATION_H
#define CLOUD_TASK_SCHEDULER_EVALUATION_H

#include "models.h"

#include <vector>

EvaluationResult evaluateSchedule(const std::vector<Task>& tasks,
                                  const std::vector<Server>& servers,
                                  const DependencyGraph& graph,
                                  const ScheduleResult& schedule);

#endif
