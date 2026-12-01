/*
 * UnitTask.h
 *
 *  Created on: Sep 2, 2014
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_TASK_UNITTASK_H_
#define SRC_CIRCUIT_TASK_UNITTASK_H_

#include "script/RefCounter.h"

#include "AIFloat3.h"
//#define DEBUG_SAVELOAD 1
#ifdef DEBUG_SAVELOAD
#include "Log.h"
#endif

#include <set>
#include <map>
#include <memory>

namespace springai {
	class Unit;
}

namespace circuit {

class CCircuitUnit;
class CEnemyInfo;
class ITaskModule;
class IPathQuery;
class CQueryPathSingle;
class CQueryPathMulti;

// A task coordinates assigned units and their actions. The manager selects a
// task, assigns units, calls Start for each, and periodically calls Update.
// Done and Abort use different cleanup; units still assigned afterward go idle.
// Regular tasks are reference-counted; scripts may retain a stopped task after
// the manager releases its reference. Unit and manager pointers are borrowed.
class IUnitTask: public IRefCounter<IUnitTask> {  // CSquad, IAction
public:
	enum class Priority: char {LOW = 0, NORMAL = 1, HIGH = 2, NOW = 99};
	enum class Type: char {NIL, PLAYER, IDLE, WAIT, RETREAT, BUILDER, FACTORY, FIGHTER};
	enum class State: char {ROAM, ENGAGE, DISENGAGE, REGROUP};

protected:
	IUnitTask(ITaskModule* mgr, Priority priority, Type type, int timeout);
	IUnitTask(ITaskModule* mgr, Type type);  // Load
	virtual ~IUnitTask();
public:
	virtual void ClearRelease();

	// Eligibility is a policy check, not an assignment. Some callers assign
	// directly; derived tasks can impose capability, distance or capacity limits.
	virtual bool CanAssignTo(CCircuitUnit* unit) const;
	virtual void AssignTo(CCircuitUnit* unit);
	virtual void RemoveAssignee(CCircuitUnit* unit);

	// Start is per unit; Update is per task and may process several assignees.
	// Stop(true) calls Finish; Stop(false) calls Cancel, then releases units.
	virtual void Start(CCircuitUnit* unit) = 0;  // <=> IAction::OnStart()
	virtual void Update() = 0;
	virtual void Stop(bool done);  // <=> IAction::OnEnd()
protected:
	// NOTE: Do not run time consuming code here. Instead create separate task.
	virtual void Finish();
	virtual void Cancel();  // TODO: Make pure virtual?

public:
	virtual void OnUnitIdle(CCircuitUnit* unit) = 0;
	virtual void OnUnitDamaged(CCircuitUnit* unit, CEnemyInfo* attacker) = 0;
	virtual void OnUnitDestroyed(CCircuitUnit* unit, CEnemyInfo* attacker) = 0;
	void OnUnitMoveFailed(CCircuitUnit* unit);

	// These hooks are invoked by a unit's movement/rearm actions, not by every
	// scheduler tick. Derived tasks use them to resume work after movement.
	virtual void OnTravelEnd(CCircuitUnit* unit);
	virtual void OnRearmStart(CCircuitUnit* unit);

	const std::set<CCircuitUnit*>& GetAssignees() const { return units; }
	Priority GetPriority() const { return priority; }
	Type GetType() const { return type; }
	ITaskModule* GetManager() const { return manager; }

	int GetLastTouched() const { return lastTouched; }
	int GetTimeout() const { return timeout; }

	virtual void Dead();
	bool IsDead() const { return isDead; }

	// AS API
	void Abort();
	void Done();

protected:
	// True if no asynchronous path query is retained for this unit, or if the
	// retained query has reached READY. READY does not guarantee a path exists.
	bool IsQueryReady(CCircuitUnit* unit) const;

public:
	friend bool operator>>(std::istream& is, IUnitTask& data);
	friend std::ostream& operator<<(std::ostream& os, const IUnitTask& data);
protected:
	virtual bool Load(std::istream& is);
	virtual void Save(std::ostream& os) const;

	ITaskModule* manager;
	std::set<CCircuitUnit*> units;
	Type type;
	Priority priority;
	State state;
	std::map<CCircuitUnit*, std::shared_ptr<IPathQuery>> pathQueries;  // IPathQuery owner

	// Base assignment sets this to -1; creation and last removal set a frame.
	// Some tasks set a frame while assigned to time the action itself. The
	// module applies a positive timeout when this value is not -1.
	int lastTouched;
	int timeout;  // Simulation frames; nonpositive values disable expiration.

	unsigned int updCount;
	bool isDead;

#ifdef DEBUG_VIS
public:
	virtual void Log();
#endif
};

inline bool operator>>(std::istream& is, IUnitTask& data)
{
	return data.Load(is);
}

inline std::ostream& operator<<(std::ostream& os, const IUnitTask& data)
{
	data.Save(os);
	return os;
}

} // namespace circuit

#endif // SRC_CIRCUIT_TASK_UNITTASK_H_
