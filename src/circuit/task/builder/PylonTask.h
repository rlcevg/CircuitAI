/*
 * PylonTask.h
 *
 *  Created on: Jan 30, 2015
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_TASK_BUILDER_PYLONTASK_H_
#define SRC_CIRCUIT_TASK_BUILDER_PYLONTASK_H_

#include "task/builder/BuilderTask.h"

namespace circuit {

class IGridLink;

// Builds a pylon for an energy-grid link. The constructor marks a non-null
// link as being built, even before task activation; finish or cancellation
// clears that mark.
// Finishing also asks the economy manager to reconsider remaining pylon work.
class CBPylonTask final: public IBuilderTask {
public:
	CBPylonTask(ITaskModule* mgr, Priority priority,
				CCircuitDef* buildDef, const springai::AIFloat3& position,
				IGridLink* link, SResource cost, int timeout);
	CBPylonTask(ITaskModule* mgr);  // Load
	virtual ~CBPylonTask();

	IGridLink* GetLink() { return link; }

protected:
	virtual void Finish() override;
	virtual void Cancel() override;

	virtual bool Execute(CCircuitUnit* unit) override;

private:
	IGridLink* link;
};

} // namespace circuit

#endif // SRC_CIRCUIT_TASK_BUILDER_PYLONTASK_H_
