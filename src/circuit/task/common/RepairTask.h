/*
 * RepairTask.h
 *
 *  Created on: Sep 4, 2016
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_TASK_COMMON_REPAIRTASK_H_
#define SRC_CIRCUIT_TASK_COMMON_REPAIRTASK_H_

#include "task/builder/BuilderTask.h"
#include "unit/CircuitUnit.h"

namespace circuit {

// Shared repair/assist logic for mobile builders and static assistants. The
// target may belong to an ally, so its ID is retained even when no team-unit
// wrapper exists. When no target ID is set, Start looks for a nearby damaged
// friendly unit.
class IRepairTask: public IBuilderTask {
public:
	IRepairTask(ITaskModule* mgr, Priority priority, Type type, CAllyUnit* target, int timeout = 0);
	IRepairTask(ITaskModule* mgr, Type type);  // Load
	virtual ~IRepairTask();

	virtual bool CanAssignTo(CCircuitUnit* unit) const override;
	virtual void RemoveAssignee(CCircuitUnit* unit) override;

	virtual void Start(CCircuitUnit* unit) override;
protected:
	virtual void Finish() override;
	virtual void Cancel() override final;

	virtual bool Execute(CCircuitUnit* unit) override;

public:
	virtual void OnUnitIdle(CCircuitUnit* unit) override = 0;
	virtual void OnUnitDamaged(CCircuitUnit* unit, CEnemyInfo* attacker) override = 0;

	virtual void SetTarget(CCircuitUnit* unit) { SetRepTarget(unit); }
	ICoreUnit::Id GetTargetId() const { return targetId; }

protected:
	// Return the first damaged friendly unit in search range whose speed is
	// within the builder's threshold, or nullptr if none is found.
	CAllyUnit* FindUnitToAssist(CCircuitUnit* unit);

	void SetRepTarget(CAllyUnit* unit);

	virtual bool Load(std::istream& is) override;
	virtual void Save(std::ostream& os) const override;

	// Resolve by ID through GetFriendlyUnit when the inherited target
	// pointer is null, as it can be for units owned by allies.
	ICoreUnit::Id targetId;
};

} // namespace circuit

#endif // SRC_CIRCUIT_TASK_COMMON_REPAIRTASK_H_
