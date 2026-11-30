/*
 * PatrolTask.h
 *
 *  Created on: Jan 31, 2015
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_TASK_COMMON_PATROLTASK_H_
#define SRC_CIRCUIT_TASK_COMMON_PATROLTASK_H_

#include "task/builder/BuilderTask.h"

namespace circuit {

// Temporary low-priority patrol for a builder or static assistant. position is
// the destination in world coordinates. An invalid position is replaced by an
// offset from the assignee. The timeout is in frames and starts when the task
// is created. Assigning a unit restarts it.
class IPatrolTask: public IBuilderTask {
public:
	IPatrolTask(ITaskModule* mgr, Priority priority,
				const springai::AIFloat3& position,
				int timeout);
	virtual ~IPatrolTask();

	virtual void AssignTo(CCircuitUnit* unit) override;
	virtual void RemoveAssignee(CCircuitUnit* unit) override;  // FIXME: Remove when proper task assignment implemented

	virtual void Start(CCircuitUnit* unit) override;
	virtual void Update() override;
protected:
	virtual void Finish() override;
	virtual void Cancel() override;

	virtual bool Execute(CCircuitUnit* unit) override;
};

} // namespace circuit

#endif // SRC_CIRCUIT_TASK_COMMON_PATROLTASK_H_
