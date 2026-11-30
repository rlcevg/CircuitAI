/*
 * WaitTask.h
 *
 *  Created on: May 29, 2017
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_TASK_BUILDER_WAITTASK_H_
#define SRC_CIRCUIT_TASK_BUILDER_WAITTASK_H_

#include "task/common/WaitTask.h"

namespace circuit {

// Timed mobile-builder wait that can switch to retreat when damaged.
class CBWaitTask final: public IWaitTask {
public:
	CBWaitTask(ITaskModule* mgr, int timeout);
	virtual ~CBWaitTask();

	virtual void OnUnitDamaged(CCircuitUnit* unit, CEnemyInfo* attacker) override;
};

} // namespace circuit

#endif // SRC_CIRCUIT_TASK_BUILDER_WAITTASK_H_
