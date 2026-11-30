/*
 * GenericTask.h
 *
 *  Created on: Jan 19, 2021
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_TASK_BUILDER_GENERICTASK_H_
#define SRC_CIRCUIT_TASK_BUILDER_GENERICTASK_H_

#include "task/builder/BuilderTask.h"

namespace circuit {

// A configured construction task with no specialized overrides: eligibility,
// site selection, travel, execution and cleanup come from IBuilderTask.
class CBGenericTask final: public IBuilderTask {
public:
	CBGenericTask(ITaskModule* mgr, BuildType buildType, Priority priority,
				  CCircuitDef* buildDef, const springai::AIFloat3& position,
				  SResource cost, float shake, int timeout);
	CBGenericTask(ITaskModule* mgr, BuildType buildType);  // Load
	virtual ~CBGenericTask();

	virtual bool IsGeneric() const override { return true; }
};

} // namespace circuit

#endif // SRC_CIRCUIT_TASK_BUILDER_GENERICTASK_H_
