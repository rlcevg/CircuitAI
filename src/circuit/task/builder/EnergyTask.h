/*
 * EnergyTask.h
 *
 *  Created on: Jan 30, 2015
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_TASK_BUILDER_ENERGYTASK_H_
#define SRC_CIRCUIT_TASK_BUILDER_ENERGYTASK_H_

#include "task/builder/BuilderTask.h"

namespace circuit {

// Builds an energy generator. During an energy stall it permits additional
// builders and raises the priority of a started target; finish/cancel clears
// the economy manager's outstanding energy-required flag.
class CBEnergyTask final: public IBuilderTask {
public:
	CBEnergyTask(ITaskModule* mgr, Priority priority,
				 CCircuitDef* buildDef, const springai::AIFloat3& position,
				 SResource cost, float shake, int timeout);
	CBEnergyTask(ITaskModule* mgr);  // Load
	virtual ~CBEnergyTask();

	virtual bool CanAssignTo(CCircuitUnit* unit) const override;

	virtual void Update() override;
protected:
	virtual void Finish() override;
	virtual void Cancel() override;

	virtual bool Reevaluate(CCircuitUnit* unit) override;

	virtual bool Load(std::istream& is) override;
	virtual void Save(std::ostream& os) const override;

private:
	bool isStalling;
};

} // namespace circuit

#endif // SRC_CIRCUIT_TASK_BUILDER_ENERGYTASK_H_
