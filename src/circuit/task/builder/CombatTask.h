/*
 * MilitaryTask.h
 *
 *  Created on: Apr 10, 2020
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_TASK_BUILDER_COMBATTASK_H_
#define SRC_CIRCUIT_TASK_BUILDER_COMBATTASK_H_

#include "task/fighter/FighterTask.h"

namespace circuit {

// Temporary combat work for armed builders near the base. Target selection is
// delegated to MilitaryManager; without a suitable target the builder leaves
// this task. powerMod scales the threat limit used by that selection.
class CCombatTask final: public IFighterTask {
public:
	CCombatTask(ITaskModule* mgr, float powerMod);
	virtual ~CCombatTask();

	virtual void RemoveAssignee(CCircuitUnit* unit) override;

	virtual void Start(CCircuitUnit* unit) override;
	virtual void Update() override;

private:
	void Execute(CCircuitUnit* unit);
	CEnemyInfo* FindTarget(CCircuitUnit* unit, const springai::AIFloat3& pos);
};

} // namespace circuit

#endif // SRC_CIRCUIT_TASK_BUILDER_COMBATTASK_H_
