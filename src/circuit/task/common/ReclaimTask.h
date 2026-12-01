/*
 * ReclaimTask.h
 *
 *  Created on: Sep 4, 2016
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_TASK_COMMON_RECLAIMTASK_H_
#define SRC_CIRCUIT_TASK_COMMON_RECLAIMTASK_H_

#include "task/builder/BuilderTask.h"
#include "unit/CircuitUnit.h"

namespace circuit {

// Reclaim converts a unit or nearby map features (such as wreckage) into
// resources. Mobile-builder and static-assistant tasks share this command logic.
class IReclaimTask: public IBuilderTask {
public:
	// Area form: position and radius are world coordinates/units. A zero
	// radius or invalid position causes Execute to issue a map-wide area order.
	// cost is used to limit how much builder power can be assigned; timeout is
	// in simulation frames. isMetal records the intended resource category.
	IReclaimTask(ITaskModule* mgr, Priority priority, Type type,
				 const springai::AIFloat3& position,
				 SResource cost, int timeout, float radius = .0f, bool isMetal = true);
	// Target form: reclaim this specific team unit instead of an area.
	IReclaimTask(ITaskModule* mgr, Priority priority, Type type,
				 CCircuitUnit* target,
				 int timeout);
	IReclaimTask(ITaskModule* mgr, Type type);  // Load
	virtual ~IReclaimTask();

	virtual bool CanAssignTo(CCircuitUnit* unit) const override;
	virtual void AssignTo(CCircuitUnit* unit) override = 0;
	virtual void RemoveAssignee(CCircuitUnit* unit) override;  // FIXME: Remove when proper task assignment implemented

protected:
	virtual void Finish() override;
	virtual void Cancel() override;

	virtual bool Execute(CCircuitUnit* unit) override;

public:
	virtual void OnUnitIdle(CCircuitUnit* unit) override;

	virtual void SetTarget(CCircuitUnit* unit) override;
	// Tests overlap between the task circle and another circle in the X/Z plane.
	bool IsInRange(const springai::AIFloat3& pos, float range) const;

protected:
	virtual bool Load(std::istream& is) override;
	virtual void Save(std::ostream& os) const override;

	float radius;
	bool isMetal;
};

} // namespace circuit

#endif // SRC_CIRCUIT_TASK_COMMON_RECLAIMTASK_H_
