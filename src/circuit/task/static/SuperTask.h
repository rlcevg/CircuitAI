/*
 * SuperTask.h
 *
 *  Created on: Aug 12, 2016
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_TASK_STATIC_SUPERTASK_H_
#define SRC_CIRCUIT_TASK_STATIC_SUPERTASK_H_

#include "task/fighter/FighterTask.h"

namespace circuit {

// Controls a static superweapon. Automatic targeting ranks enemy groups while
// avoiding friendly influence and selected nearby squads; a script may instead
// supply a target position. This task issues attack orders and Lua messages,
// but actual firing depends on the engine and game accepting those orders.
class CSuperTask final: public IFighterTask {
public:
	CSuperTask(ITaskModule* mgr);
	virtual ~CSuperTask();

	virtual bool CanAssignTo(CCircuitUnit* unit) const override;
	virtual void RemoveAssignee(CCircuitUnit* unit) override;

	virtual void Start(CCircuitUnit* unit) override;
	virtual void Update() override;

	// Script hooks
	// A valid world position overrides automatic selection; the invalid
	// position sentinel clears that override. Elevation is sampled from the map.
	void SetTargetPos(const springai::AIFloat3& pos);

private:
	void ExecuteAttack(CCircuitUnit* unit);

	int targetFrame;
	springai::AIFloat3 targetPos;
	bool isTargetOverride;
};

} // namespace circuit

#endif // SRC_CIRCUIT_TASK_STATIC_SUPERTASK_H_
