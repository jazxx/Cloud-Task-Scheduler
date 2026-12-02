#ifndef CLOUD_TASK_SCHEDULER_SCHEDULER_H
#define CLOUD_TASK_SCHEDULER_SCHEDULER_H

#include "models.h"

#include <vector>

ScheduleResult scheduleFIFO(const std::vector<Task>& tasks,
                            const std::vector<Server>& servers,
                            const DependencyGraph& graph);

ScheduleResult schedulePriorityLPT(const std::vector<Task>& tasks,
                                   const std::vector<Server>& servers,
                                   const DependencyGraph& graph);

#endif
