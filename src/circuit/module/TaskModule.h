/*
 * TaskModule.h
 *
 *  Created on: Jan 20, 2015
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_MODULE_TASKMODULE_H_
#define SRC_CIRCUIT_MODULE_TASKMODULE_H_

#include "module/Module.h"

#include <vector>

namespace circuit {

class IUnitTask;
class CCircuitAI;
class CCircuitUnit;
class CNilTask;
class CIdleTask;
class CPlayerTask;
class CRetreatTask;

// Manages unit assignment and periodically updated tasks. Idle, player and
// nil tasks are shared special tasks outside updateTasks. Ordinary tasks are
// kept alive in updateTasks until a later update removes dead entries.
//
// A typical construction lifecycle crosses several modules.
// 1. Builder, economy or military policy supplies a TaskB descriptor to
//    Enqueue. It creates the construction task and calls the task-added script
//    hook if present.
//    Active construction tasks enter selection and periodic updates. Detached
//    construction tasks enter both on ActivateTask.
// 2. UpdateIdle runs IdleTask, which calls AssignTask(unit). That overload
//    selects work through AiMakeTask or DefaultMakeTask and attaches the unit
//    if a task is returned. IdleTask then starts the unit's current task. If no
//    work was selected, IdleTask::Start does nothing.
// 3. IBuilderTask checks travel and finds or reuses a site. It issues a build
//    order or helps an existing target. A matching UnitCreated event binds the
//    new unit. A tracked UnitFinished event ends the task.
// 4. Done/Abort remove manager bookkeeping, call the matching cleanup, and
//    return remaining assignees to idle. Cleanup may reassign units first. The
//    later update sweep releases the manager's reference. A script reference
//    may keep the stopped object alive longer.
// See IBuilderTask and CBuilderManager::UnitCreated for the creation details.
class ITaskModule: public IModule {  // CActionList; UnitManager and TaskManager
protected:
	ITaskModule(CCircuitAI* circuit, IScript* script);
public:
	virtual ~ITaskModule();

	void Init();
	void Release();

	// Explicit assignment removes the unit from its current task, adds it to
	// task and starts it. The one-argument form attaches a task if policy returns
	// one. The idle updater calls Start on the unit's current task afterward.
	virtual void AssignTask(CCircuitUnit* unit, IUnitTask* task);
	virtual void AssignTask(CCircuitUnit* unit);
protected:
	virtual void DequeueTask(IUnitTask* task, bool done = false);

public:
	virtual void FallbackTask(CCircuitUnit* unit) {}
	// Both stop the task. DoneTask selects success cleanup (Finish); AbortTask
	// selects cancellation cleanup (Cancel). Units still assigned afterward go idle.
	void AbortTask(IUnitTask* task) { DequeueTask(task, false); }
	void DoneTask(IUnitTask* task) { DequeueTask(task, true); }

public:
	// Script hooks run synchronously on these paths. Scripts can retain regular
	// tasks through reference-counted handles. A failed script call may yield
	// nullptr; it does not automatically retry the native default.
	virtual IUnitTask* MakeTask(CCircuitUnit* unit);
	void TaskAdded(IUnitTask* task);
	void TaskRemoved(IUnitTask* task, bool done);

	// script API
	virtual IUnitTask* DefaultMakeTask(CCircuitUnit* unit) = 0;

public:
	CIdleTask* GetIdleTask() const { return idleTask; }
	virtual CRetreatTask* EnqueueRetreat() { return nullptr; }

	void AssignPlayerTask(CCircuitUnit* unit);
	void Resurrected(CCircuitUnit* unit);

	// Track this manager's contribution to estimated metal consumption per second.
	void AddMetalPull(float value) { metalPull += value; }
	void DelMetalPull(float value) { metalPull -= value; }
	float GetMetalPull() const { return metalPull; }

protected:
	void UpdateIdle();
	void Update();

	CNilTask* nilTask;
	CIdleTask* idleTask;
	CPlayerTask* playerTask;

	std::vector<IUnitTask*> updateTasks;  // Holds a reference until the dead-task sweep.
	unsigned int updateIterator;

	float metalPull;
};

} // namespace circuit

#endif // SRC_CIRCUIT_MODULE_TASKMODULE_H_
