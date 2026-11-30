/*
 * StoreTask.h
 *
 *  Created on: Jan 30, 2015
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_TASK_BUILDER_STORETASK_H_
#define SRC_CIRCUIT_TASK_BUILDER_STORETASK_H_

#include "task/builder/BuilderTask.h"

namespace circuit {

// Constructs a resource storage building using the shared builder-task flow.
class CBStoreTask final: public IBuilderTask {
public:
	CBStoreTask(ITaskModule* mgr, Priority priority,
				CCircuitDef* buildDef, const springai::AIFloat3& position,
				SResource cost, float shake, int timeout);
	CBStoreTask(ITaskModule* mgr);  // Load
	virtual ~CBStoreTask();
};

} // namespace circuit

#endif // SRC_CIRCUIT_TASK_BUILDER_STORETASK_H_
