/*
 * BuilderTask.h
 *
 *  Created on: Sep 11, 2014
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_TASK_BUILDER_BUILDERTASK_H_
#define SRC_CIRCUIT_TASK_BUILDER_BUILDERTASK_H_

#include "task/UnitTask.h"
#include "util/Defines.h"
#include "util/math/Geometry.h"

#include <map>
#include <vector>

namespace circuit {

class CCircuitDef;
class CAllyUnit;

struct SBuildChain;

struct SResource {
	float metal;
	float energy;
};

// Shared construction and builder-action bookkeeping. A task may represent
// work on an existing target as well as a planned building. For a new building,
// position is a requested search center; buildPos becomes the selected site.
// The invalid position sentinel means no site has been selected yet. Builders
// travel into range, then issue a build or repair command. Specialized tasks
// override that flow for work such as reclaiming, repair and patrol.
//
// For a normal building, the selected buildPos is a snapped build site, and
// SetBuildPos reserves its footprint in the terrain blocking map so later
// placement avoids it. When the engine reports the unfinished building,
// CBuilderManager matches its definition and position to this task; SetTarget
// then switches execution from starting construction to assisting that unit.
// target is a borrowed team-unit pointer and can be null before creation or
// for allied repair work. Do not infer "new construction" from buildDef alone.
class IBuilderTask: public IUnitTask {
public:
	friend class CInitScript;

	enum class BuildType: char {
		FACTORY = 0,
		NANO,
		STORE,
		PYLON,
		ENERGY,
		GEO,
		GEOUP,
		DEFENCE,  // lotus, defender, stardust, stinger
		BUNKER,  // ddm, anni
		BIG_GUN,  // super weapons
		RADAR,
		SONAR,
		CONVERT,
		MEX,
		MEXUP,
		REPAIR,
		RECLAIM,
		RESURRECT,
		RECRUIT,
		TERRAFORM,
		_SIZE_,  // selectable tasks count
		PATROL, GUARD, COMBAT, WAIT,  // builder actions that can't be reassigned
		DEFAULT = BIG_GUN
	};
	using BT = std::underlying_type<BuildType>::type;

	using BuildName = std::map<std::string, BuildType>;
	static BuildName& GetBuildNames() { return buildNames; }
private:
	static BuildName buildNames;

protected:
	// cost is the task's metal and energy estimate; shake controls the
	// random search offset around position in world units, and timeout is in
	// simulation frames. buildDef can be null for non-construction work.
	IBuilderTask(ITaskModule* mgr, Priority priority,
				 CCircuitDef* buildDef, const springai::AIFloat3& position,
				 Type type, BuildType buildType, SResource cost, float shake = SQUARE_SIZE * 32, int timeout = ASSIGN_TIMEOUT);
	IBuilderTask(ITaskModule* mgr, Type type, BuildType buildType);  // Load
public:
	virtual ~IBuilderTask();

	virtual bool CanAssignTo(CCircuitUnit* unit) const override;
	virtual void AssignTo(CCircuitUnit* unit) override;
	virtual void RemoveAssignee(CCircuitUnit* unit) override;

	virtual void Start(CCircuitUnit* unit) override;
	virtual void Update() override;
	virtual void Stop(bool done) override;
protected:
	virtual void Finish() override;
	virtual void Cancel() override;

	virtual bool Execute(CCircuitUnit* unit);

public:
	virtual void OnUnitIdle(CCircuitUnit* unit) override;
	virtual void OnUnitDamaged(CCircuitUnit* unit, CEnemyInfo* attacker) override;
	virtual void OnUnitDestroyed(CCircuitUnit* unit, CEnemyInfo* attacker) override;

	virtual void OnTravelEnd(CCircuitUnit* unit) override;

	// These control the timeout clock for tasks kept outside/inside the active
	// builder queue; they do not themselves insert the task into that queue.
	virtual void Activate();
	void Deactivate();

	const springai::AIFloat3& GetTaskPos() const { return position; }
	CCircuitDef* GetBuildDef() const { return buildDef; }

	virtual bool IsGeneric() const { return false; }
	BuildType GetBuildType() const { return buildType; }
	float GetBuildPowerM() const { return buildPower.metal; }
	float GetBuildPowerE() const { return buildPower.energy; }
	float GetCostM() const { return cost.metal; }
	float GetCostE() const { return cost.energy; }

	// Reserve the new site in the terrain blocking map, replacing the old
	// reservation. Passing the invalid sentinel removes the reservation.
	virtual void SetBuildPos(const springai::AIFloat3& pos);
	const springai::AIFloat3& GetBuildPos() const { return buildPos; }
	const springai::AIFloat3& GetPosition() const { return geom::is_valid(buildPos) ? buildPos : position; }

	// Bind an existing team unit and update the build definition, facing and
	// reserved site. nullptr clears the target and site while retaining the
	// build definition and facing.
	virtual void SetTarget(CCircuitUnit* unit);
	CCircuitUnit* GetTarget() const { return target; }
	void UpdateTarget(CCircuitUnit* unit);

	bool IsEqualBuildPos(CCircuitUnit* unit) const;

	void SetFacing(int value) { facing = value; }
	int GetFacing() const { return facing; }

	// A successful task activates its nextTask; cancellation leaves the chain
	// owned by this task for destruction instead.
	void SetNextTask(IBuilderTask* task) { nextTask = task; }
	IBuilderTask* GetNextTask() const { return nextTask; }

	float ClampPriority() const { return std::min(static_cast<float>(priority), 1.0f); }  // FIXME: BA

protected:
	void SetTaskPos(const springai::AIFloat3& pos) { position = pos; }
	CCircuitUnit* GetNextAssignee();
	void Update(CCircuitUnit* unit);
	virtual bool Reevaluate(CCircuitUnit* unit);
	// Request a path asynchronously; ApplyPath handles the completed result.
	void UpdatePath(CCircuitUnit* unit);
	void ApplyPath(const CQueryPathSingle* query);
	void HideAssignee(CCircuitUnit* unit);
	void ShowAssignee(CCircuitUnit* unit);
	virtual CAllyUnit* FindSameAlly(CCircuitUnit* builder, const std::vector<springai::Unit*>& friendlies);
	virtual void FindBuildSite(CCircuitUnit* builder, const springai::AIFloat3& pos, float searchRadius);
	void FindFacing(const springai::AIFloat3& pos);

	void ExecuteChain(SBuildChain* chain);

	virtual bool Load(std::istream& is) override;
	virtual void Save(std::ostream& os) const override;

	BuildType buildType;
	springai::AIFloat3 position;  // Requested search center, before site selection.
	float shake;  // Alter/randomize position by offset
	CCircuitDef* buildDef;
	bool canAutoAbort;

	SResource buildPower;  // task's metal and energy per second expenditure
	SResource cost;
	CCircuitUnit* target;  // FIXME: Replace target with unitId
	springai::AIFloat3 buildPos;  // Selected site or target position; may be invalid.
	int facing;
	IBuilderTask* nextTask;  // old list style
	CCircuitUnit* initiator;

	SResource savedIncome;
	int buildFails;

	decltype(units)::const_iterator unitIt;  // update iterator

	std::set<CCircuitUnit*> traveled;  // Arrivals awaiting execution on update.
	std::set<CCircuitUnit*> executors;  // Assignees that have begun execution.

#ifdef DEBUG_VIS
	virtual void Log() override;
#endif
};

} // namespace circuit

#endif // SRC_CIRCUIT_TASK_BUILDER_BUILDERTASK_H_
