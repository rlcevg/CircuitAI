/*
 * ConvertTask.h
 *
 *  Created on: Jun 21, 2021
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_TASK_BUILDER_CONVERTTASK_H_
#define SRC_CIRCUIT_TASK_BUILDER_CONVERTTASK_H_

#include "task/builder/BuilderTask.h"

namespace circuit {

// Builds an energy-to-metal converter. While still unstarted, it cancels when
// stored energy drops below 55% of storage, avoiding a new converter plan when
// energy is scarce. Started construction keeps the normal builder behavior.
class CBConvertTask final: public IBuilderTask {
public:
	CBConvertTask(ITaskModule* mgr, Priority priority,
				  CCircuitDef* buildDef, const springai::AIFloat3& position,
				  SResource cost, float shake, int timeout);
	CBConvertTask(ITaskModule* mgr);  // Load
	virtual ~CBConvertTask();

	virtual void Update() override;
};

} // namespace circuit

#endif // SRC_CIRCUIT_TASK_BUILDER_CONVERTTASK_H_
