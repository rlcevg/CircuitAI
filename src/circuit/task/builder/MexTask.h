/*
 * MexTask.h
 *
 *  Created on: Jan 31, 2015
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_TASK_BUILDER_MEXTASK_H_
#define SRC_CIRCUIT_TASK_BUILDER_MEXTASK_H_

#include "task/builder/BuilderTask.h"

namespace circuit {

// Construct a metal extractor at a specific metal-spot ID. The task reserves
// the spot locally and its terrain footprint; cancellation of an unstarted
// plan releases those reservations. Assignment also considers builder safety.
class CBMexTask final: public IBuilderTask {
public:
	CBMexTask(ITaskModule* mgr, Priority priority,
			  CCircuitDef* buildDef, int spotId, const springai::AIFloat3& position,
			  SResource cost, int timeout);
	CBMexTask(ITaskModule* mgr);  // Load
	virtual ~CBMexTask();

	virtual bool CanAssignTo(CCircuitUnit* unit) const override;

protected:
	virtual void Cancel() override;

	virtual bool Execute(CCircuitUnit* unit) override;

	virtual bool Reevaluate(CCircuitUnit* unit) override;

public:
	virtual void OnUnitIdle(CCircuitUnit* unit) override;

	virtual void SetBuildPos(const springai::AIFloat3& pos) override;

private:
	bool CheckLandBlock(CCircuitUnit* unit);
	bool CheckWaterBlock(CCircuitUnit* unit);

	virtual bool Load(std::istream& is) override;
	virtual void Save(std::ostream& os) const override;

	int spotId;
	int blockCount;
};

} // namespace circuit

#endif // SRC_CIRCUIT_TASK_BUILDER_MEXTASK_H_
