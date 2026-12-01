/*
 * DefenceTask.h
 *
 *  Created on: Jan 30, 2015
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_TASK_BUILDER_DEFENCETASK_H_
#define SRC_CIRCUIT_TASK_BUILDER_DEFENCETASK_H_

#include "task/builder/BuilderTask.h"

namespace circuit {

// Constructs a defensive structure. Once construction has a target, enemy
// influence can raise its priority and effective task cost to attract more
// builders; completion accounts for its defence point and may queue reclaim.
class CBDefenceTask final: public IBuilderTask {
public:
	CBDefenceTask(ITaskModule* mgr, Priority priority,
				  CCircuitDef* buildDef, const springai::AIFloat3& position,
				  SResource cost, float shake, int timeout);
	CBDefenceTask(ITaskModule* mgr);  // Load
	virtual ~CBDefenceTask();

	void SetDefPointId(int pointId) { defPointId = pointId; }

	virtual bool CanAssignTo(CCircuitUnit* unit) const override;
	virtual void Update() override;

protected:
	virtual void Finish() override;
	virtual void Cancel() override;

	virtual bool Load(std::istream& is) override;
	virtual void Save(std::ostream& os) const override;

	bool isUrgent;
	float normalCostM;
	int defPointId;
};

} // namespace circuit

#endif // SRC_CIRCUIT_TASK_BUILDER_DEFENCETASK_H_
