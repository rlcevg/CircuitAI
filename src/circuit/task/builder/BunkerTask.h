/*
 * BunkerTask.h
 *
 *  Created on: Jan 31, 2015
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_TASK_BUILDER_BUNKERTASK_H_
#define SRC_CIRCUIT_TASK_BUILDER_BUNKERTASK_H_

#include "task/builder/BuilderTask.h"

namespace circuit {

// Heavy-defence construction using the shared builder-task behavior. The
// BUNKER type lets the manager select and track it separately from other work.
class CBBunkerTask final: public IBuilderTask {
public:
	CBBunkerTask(ITaskModule* mgr, Priority priority,
				 CCircuitDef* buildDef, const springai::AIFloat3& position,
				 SResource cost, float shake, int timeout);
	CBBunkerTask(ITaskModule* mgr);  // Load
	virtual ~CBBunkerTask();
};

} // namespace circuit

#endif // SRC_CIRCUIT_TASK_BUILDER_BUNKERTASK_H_
