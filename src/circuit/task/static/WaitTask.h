/*
 * WaitTask.h
 *
 *  Created on: May 29, 2017
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_TASK_STATIC_WAITTASK_H_
#define SRC_CIRCUIT_TASK_STATIC_WAITTASK_H_

#include "task/common/WaitTask.h"

namespace circuit {

// Timed wait for static units; stop controls whether queued commands are removed.
class CSWaitTask final: public IWaitTask {
public:
	CSWaitTask(ITaskModule* mgr, bool stop, int timeout);
	virtual ~CSWaitTask();

	virtual void OnUnitDamaged(CCircuitUnit* unit, CEnemyInfo* attacker) override;
};

} // namespace circuit

#endif // SRC_CIRCUIT_TASK_STATIC_WAITTASK_H_
