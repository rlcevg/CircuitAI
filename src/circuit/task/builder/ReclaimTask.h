/*
 * ReclaimTask.h
 *
 *  Created on: Jan 31, 2015
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_TASK_BUILDER_RECLAIMTASK_H_
#define SRC_CIRCUIT_TASK_BUILDER_RECLAIMTASK_H_

#include "task/common/ReclaimTask.h"

namespace circuit {

// Mobile-builder reclaim with reachability, safety and metal-storage checks.
// Unit targets are registered with the builder manager to prevent duplicate work.
class CBReclaimTask final: public IReclaimTask {
public:
	CBReclaimTask(ITaskModule* mgr, Priority priority,
				  const springai::AIFloat3& position,
				  SResource cost, int timeout, float radius = .0f, bool isMetal = true);
	CBReclaimTask(ITaskModule* mgr, Priority priority,
				  CCircuitUnit* target,
				  int timeout);
	CBReclaimTask(ITaskModule* mgr);  // Load
	virtual ~CBReclaimTask();

	virtual bool CanAssignTo(CCircuitUnit* unit) const override;
	virtual void AssignTo(CCircuitUnit* unit) override;

private:
	virtual bool Reevaluate(CCircuitUnit* unit) override;

	virtual bool Load(std::istream& is) override;
};

} // namespace circuit

#endif // SRC_CIRCUIT_TASK_BUILDER_RECLAIMTASK_H_
