/*
 * TerraformTask.h
 *
 *  Created on: Jan 31, 2015
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_TASK_BUILDER_TERRAFORMTASK_H_
#define SRC_CIRCUIT_TASK_BUILDER_TERRAFORMTASK_H_

#include "task/builder/BuilderTask.h"
#include "unit/CircuitUnit.h"

namespace circuit {

// Plans terrain work at a position or around a target unit. The current
// CmdTerraform wrapper is empty, so constructing its payload does not by
// itself send the custom terrain command to the engine.
class CBTerraformTask final: public IBuilderTask {
public:
	CBTerraformTask(ITaskModule* mgr, Priority priority, CCircuitUnit* target, SResource cost = {1.f, 0.f}, int timeout = 0);
	CBTerraformTask(ITaskModule* mgr, Priority priority, const springai::AIFloat3& position, SResource cost = {1.f, 0.f}, int timeout = 0);
	CBTerraformTask(ITaskModule* mgr);  // Load
	virtual ~CBTerraformTask();

	virtual void RemoveAssignee(CCircuitUnit* unit) override;

	virtual void Start(CCircuitUnit* unit) override;
	virtual void Update() override;
protected:
	virtual void Cancel() override;

public:
	virtual void OnUnitIdle(CCircuitUnit* unit) override;

protected:
	virtual bool Load(std::istream& is) override;
	virtual void Save(std::ostream& os) const override;

	ICoreUnit::Id targetId;  // Ignore "target" as it could be destroyed
};

} // namespace circuit

#endif // SRC_CIRCUIT_TASK_BUILDER_TERRAFORMTASK_H_
