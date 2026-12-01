/*
 * BuilderManager.h
 *
 *  Created on: Dec 1, 2014
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_MODULE_BUILDERMANAGER_H_
#define SRC_CIRCUIT_MODULE_BUILDERMANAGER_H_

#include "module/TaskModule.h"
#include "task/builder/BuilderTask.h"
#include "terrain/TerrainData.h"
#include "unit/CircuitUnit.h"

#include <map>
#include <set>
#include <vector>
#include <unordered_set>

namespace springai {
	class AIFloat3;
}

namespace circuit {

class IGridLink;
class CQueryCostMap;
class CBRepairTask;
class CBReclaimTask;
class CCombatTask;

struct SBuildChain;

namespace TaskB {
	// Tagged by type: the factory helpers initialize only the fields consumed
	// by that type in CBuilderManager::Enqueue. Use the matching helper.
	struct SBuildTask {
		IBuilderTask::BuildType type;
		IBuilderTask::Priority priority;
		CCircuitDef* buildDef;
		springai::AIFloat3 position;
		SResource cost;
		union {
			CCircuitDef* reprDef;
			CCircuitUnit* target;
			IGridLink* link;
		} ref;
		union {
			int pointId;
			int spotId;
		} i;
		union {
			float shake;
			float radius;
		} f;
		union {
			bool isPlop;
			bool isMetal;
		} b;
		bool isActive;
		int timeout;
	};

	struct SServBTask {
		IBuilderTask::BuildType type;
		IBuilderTask::Priority priority;
		springai::AIFloat3 position;
		CCircuitUnit* target;
		float powerMod;
		bool isInterrupt;
		int timeout;
	};

	// General building plan. position is a world-space search center, shake is
	// the width of a random offset, and timeout is measured in simulation frames.
	static inline SBuildTask Common(IBuilderTask::BuildType type, IBuilderTask::Priority priority,
			CCircuitDef* buildDef, const springai::AIFloat3& position,
			float shake = SQUARE_SIZE * 32,  // Alter/randomize position by offset
			bool isActive = true,  // Should task go to general queue or remain detached?
			int timeout = ASSIGN_TIMEOUT)
	{
		SBuildTask ti;
		ti.type = type;
		ti.priority = priority;
		ti.buildDef = buildDef;
		ti.position = position;
		ti.f.shake = shake;
		ti.isActive = isActive;
		ti.timeout = timeout;

		ti.cost = {0.f, 0.f};
		ti.ref.reprDef = nullptr;
		ti.i.pointId = -1;
		ti.b.isPlop = false;
		return ti;
	}
	// Fixed-resource-site plan. spotId indexes the relevant metal or geothermal
	// spot list; type determines which list Enqueue and the task use.
	static inline SBuildTask Spot(IBuilderTask::BuildType type, IBuilderTask::Priority priority,
			CCircuitDef* buildDef, const springai::AIFloat3& position, int spotId,
			bool isActive = true, int timeout = ASSIGN_TIMEOUT)
	{
		SBuildTask ti;
		ti.type = type;
		ti.priority = priority;
		ti.buildDef = buildDef;
		ti.position = position;
		ti.i.spotId = spotId;
		ti.isActive = isActive;
		ti.timeout = timeout;
		return ti;
	}
	// Factory plan. reprDef is the representative produced unit used for site
	// compatibility; isPlop selects the special immediate construction path.
	static inline SBuildTask Factory(IBuilderTask::Priority priority, CCircuitDef* buildDef,
			const springai::AIFloat3& position, CCircuitDef* reprDef,
			float shake = SQUARE_SIZE * 32, bool isPlop = false,
			bool isActive = true, int timeout = ASSIGN_TIMEOUT)
	{
		SBuildTask ti;
		ti.type = IBuilderTask::BuildType::FACTORY;
		ti.priority = priority;
		ti.buildDef = buildDef;
		ti.position = position;
		ti.ref.reprDef = reprDef;
		ti.f.shake = shake;
		ti.b.isPlop = isPlop;
		ti.isActive = isActive;
		ti.timeout = timeout;
		return ti;
	}
	// Grid-link plan. link identifies the gap being worked on, and cost is its
	// estimated metal requirement. A null link is allowed by the task.
	static inline SBuildTask Pylon(IBuilderTask::Priority priority, CCircuitDef* buildDef,
			const springai::AIFloat3& position, IGridLink* link, float cost,
			bool isActive = true, int timeout = ASSIGN_TIMEOUT)
	{
		SBuildTask ti;
		ti.type = IBuilderTask::BuildType::PYLON;
		ti.priority = priority;
		ti.buildDef = buildDef;
		ti.position = position;
		ti.cost = {cost, 0.f};
		ti.ref.link = link;
		ti.isActive = isActive;
		ti.timeout = timeout;
		return ti;
	}
	// Repair requires a non-null team unit; Enqueue uses its ID for deduplication.
	static inline SBuildTask Repair(IBuilderTask::Priority priority,
			CCircuitUnit* target, int timeout = ASSIGN_TIMEOUT)
	{
		SBuildTask ti;
		ti.type = IBuilderTask::BuildType::REPAIR;
		ti.priority = priority;
		ti.ref.target = target;
		ti.isActive = true;
		ti.timeout = timeout;
		return ti;
	}
	// Area reclaim: radius is in world units (zero requests the map-wide
	// fallback); cost estimates the reclaim opportunity in metal units.
	static inline SBuildTask Reclaim(IBuilderTask::Priority priority,
			const springai::AIFloat3& position, float cost,
			int timeout, float radius = .0f, bool isMetal = true)
	{
		SBuildTask ti;
		ti.type = IBuilderTask::BuildType::RECLAIM;
		ti.priority = priority;
		ti.position = position;
		ti.cost = {cost, 0.f};
		ti.ref.target = nullptr;
		ti.f.radius = radius;
		ti.b.isMetal = isMetal;
		ti.isActive = true;
		ti.timeout = timeout;
		return ti;
	}
	// Reclaim a particular team unit rather than searching an area.
	static inline SBuildTask Reclaim(IBuilderTask::Priority priority,
			CCircuitUnit* target, int timeout = ASSIGN_TIMEOUT)
	{
		SBuildTask ti;
		ti.type = IBuilderTask::BuildType::RECLAIM;
		ti.priority = priority;
		ti.ref.target = target;
		ti.isActive = true;
		ti.timeout = timeout;
		return ti;
	}
	// Resurrect wrecks around position; radius zero requests map-wide fallback.
	static inline SBuildTask Resurrect(IBuilderTask::Priority priority,
			const springai::AIFloat3& position, float cost,
			int timeout, float radius = .0f)
	{
		SBuildTask ti;
		ti.type = IBuilderTask::BuildType::RESURRECT;
		ti.priority = priority;
		ti.position = position;
		ti.cost = {cost, 0.f};
		ti.f.radius = radius;
		ti.isActive = true;
		ti.timeout = timeout;
		return ti;
	}
	// Terrain-work request. target may be null for a blank position; note that
	// the current CmdTerraform wrapper does not issue its custom command.
	static inline SBuildTask Terraform(IBuilderTask::Priority priority,
			CCircuitUnit* target, const springai::AIFloat3& position = -RgtVector,
			float cost = 1.0f, bool isActive = true, int timeout = ASSIGN_TIMEOUT)
	{
		SBuildTask ti;
		ti.type = IBuilderTask::BuildType::TERRAFORM;
		ti.priority = priority;
		ti.position = position;
		ti.cost = {cost, 0.f};
		ti.ref.target = target;
		ti.isActive = isActive;
		ti.timeout = timeout;
		return ti;
	}

	static inline SServBTask Patrol(IBuilderTask::Priority priority,
			const springai::AIFloat3& position, int timeout)
	{
		SServBTask ti;
		ti.type = IBuilderTask::BuildType::PATROL;
		ti.priority = priority;
		ti.position = position;
		ti.timeout = timeout;
		return ti;
	}
	// Guard target. isInterrupt permits reevaluation for other work; otherwise
	// the timeout clock runs while assigned. timeout is in simulation frames.
	static inline SServBTask Guard(IBuilderTask::Priority priority,
			CCircuitUnit* target, bool isInterrupt, int timeout = ASSIGN_TIMEOUT)
	{
		SServBTask ti;
		ti.type = IBuilderTask::BuildType::GUARD;
		ti.priority = priority;
		ti.target = target;
		ti.isInterrupt = isInterrupt;
		ti.timeout = timeout;
		return ti;
	}
	static inline SServBTask Combat(float powerMod)
	{
		SServBTask ti;
		ti.type = IBuilderTask::BuildType::COMBAT;
		ti.powerMod = powerMod;
		return ti;
	}
	static inline SServBTask Wait(int timeout)
	{
		SServBTask ti;
		ti.type = IBuilderTask::BuildType::WAIT;
		ti.timeout = timeout;
		return ti;
	}
} // namespace TaskB

// Tracks mobile builders and construction work, chooses tasks for idle workers,
// and coordinates reservations for unfinished, repaired and reclaimed units.
class CBuilderManager final: public ITaskModule {
public:
	friend class CBuilderScript;

	CBuilderManager(CCircuitAI* circuit);
	virtual ~CBuilderManager();

	void InitHandlers();
private:
	void ReadConfig();
	void Init();

public:
	virtual int UnitCreated(CCircuitUnit* unit, CCircuitUnit* builder) override;
	virtual int UnitFinished(CCircuitUnit* unit) override;
	virtual int UnitIdle(CCircuitUnit* unit) override;
	virtual int UnitDamaged(CCircuitUnit* unit, CEnemyInfo* attacker) override;
	virtual int UnitDestroyed(CCircuitUnit* unit, CEnemyInfo* attacker) override;

	CCircuitDef* GetTerraDef() const { return terraDef; }

	float GetGoalExecTime() const { return goalExecTime; }
	unsigned int GetWorkerCount() const { return workers.size(); }
	void AddBuildPower(CCircuitUnit* unit);
	void DelBuildPower(CCircuitUnit* unit);
	float GetBuildPower() const { return buildPower; }
	// True while the selectable task count is below mod times the worker count.
	bool CanEnqueueTask(const unsigned mod = 8) const { return buildTasksCount < workers.size() * mod; }
	const std::set<IBuilderTask*>& GetTasks(IBuilderTask::BuildType type) const;
	// Add a detached builder task to selection and timed updates.
	void ActivateTask(IBuilderTask* task);

	// Construct a task from the TaskB descriptor. Detached tasks can be held
	// as plans or chained for later activation.
	IBuilderTask* Enqueue(const TaskB::SBuildTask& ti);
	IUnitTask* Enqueue(const TaskB::SServBTask& ti);
	virtual CRetreatTask* EnqueueRetreat() override;
	inline IBuilderTask* EnqueueB(const TaskB::SServBTask& ti) {
		assert((ti.type == IBuilderTask::BuildType::PATROL) || (ti.type == IBuilderTask::BuildType::GUARD));
		return static_cast<IBuilderTask*>(Enqueue(ti));
	}

	virtual void AssignTask(CCircuitUnit* unit, IUnitTask* task) override;
	virtual void AssignTask(CCircuitUnit* unit) override;
private:
	virtual void DequeueTask(IUnitTask* task, bool done = false) override;

public:
	virtual void FallbackTask(CCircuitUnit* unit) override;

	void MarkUnfinishedUnit(CAllyUnit* target, IBuilderTask* task) {
		unfinishedUnits[target] = task;
	}
	void MarkRepairUnit(ICoreUnit::Id targetId, CBRepairTask* task) {
		repairUnits[targetId] = task;
	}
	void MarkReclaimUnit(CAllyUnit* target, CBReclaimTask* task) {
		reclaimUnits[target] = task;
	}

	// True if a registered builder can construct buildDef and either has no
	// ground area restriction or has an area within build range of position.
	// An invalid position passes immediately.
	bool IsBuilderInArea(CCircuitDef* buildDef, const springai::AIFloat3& position) const;
	bool HasFreeAssists(CCircuitUnit* builder) const;
	SBuildChain* GetBuildChain(IBuilderTask::BuildType buildType, CCircuitDef* cdef) const;

	// Lookup existing work to avoid duplicates. The area queries test overlap of
	// circles in world units and return nullptr when no matching task is active.
	IBuilderTask* GetRepairTask(ICoreUnit::Id unitId) const;
	IBuilderTask* GetReclaimFeatureTask(const springai::AIFloat3& pos, float radius) const;
	IBuilderTask* GetResurrectTask(const springai::AIFloat3& pos, float radius) const;
	void RegisterReclaim(CAllyUnit* unit) { reclaimUnits[unit] = nullptr; }
	void UnregisterReclaim(CAllyUnit* unit) { reclaimUnits.erase(unit); }
	bool IsReclaimUnit(CAllyUnit* unit) const { return reclaimUnits.find(unit) != reclaimUnits.end(); }
	bool IsReclaimFeature(const springai::AIFloat3& pos, float radius) const {
		return GetReclaimFeatureTask(pos, radius) != nullptr;
	}
	bool IsResurrect(const springai::AIFloat3& pos, float radius) const {
		return GetResurrectTask(pos, radius) != nullptr;
	}

	void SetCanUpMex(CCircuitDef* cdef, bool value);
	bool CanUpMex(CCircuitDef* cdef) const;
	void SetCanUpGeo(CCircuitDef* cdef, bool value);
	bool CanUpGeo(CCircuitDef* cdef) const;

	void IncGuardCount() { ++guardCount; }
	void DecGuardCount() { --guardCount; }

private:
	virtual IUnitTask* DefaultMakeTask(CCircuitUnit* unit) override;
	IBuilderTask* MakeEnergizerTask(CCircuitUnit* unit, const CQueryCostMap* query);
	IBuilderTask* MakeCommTask(CCircuitUnit* unit, const CQueryCostMap* query, float sqMaxBaseRange);
	IBuilderTask* MakeBuilderTask(CCircuitUnit* unit, const CQueryCostMap* query);
	IBuilderTask* CreateBuilderTask(const springai::AIFloat3& position, CCircuitUnit* unit);

	void AddBuildList(CCircuitUnit* unit, int hiddenDefs);
	void RemoveBuildList(CCircuitUnit* unit, int hiddenDefs);

	void Watchdog();

	Handlers2 createdHandler;
	Handlers1 finishedHandler;
	Handlers1 idleHandler;
	EHandlers damagedHandler;
	EHandlers destroyedHandler;

	std::map<CAllyUnit*, IBuilderTask*> unfinishedUnits;
	std::map<ICoreUnit::Id, CBRepairTask*> repairUnits;
	std::map<CAllyUnit*, CBReclaimTask*> reclaimUnits;
	std::vector<std::set<IBuilderTask*>> buildTasks;  // UnitDef based tasks
	unsigned int assistCount;  // builders that can assist
	unsigned int guardCount;  // assist guards
	unsigned int buildTasksCount;
	float buildPower;

	float goalExecTime = 0.f;  // seconds
	std::set<CCircuitUnit*> workers;
	std::map<CCircuitUnit*, std::shared_ptr<IPathQuery>> costQueries;  // IPathQuery owner
	std::map<CCircuitUnit*, int> dangerTime;  // unit: frame
	int dangerHysteresis;  // frames

	CCircuitDef* terraDef = nullptr;
	std::unordered_map<IBuilderTask::BT, std::unordered_map<CCircuitDef*, SBuildChain*>> buildChains;  // owner
	struct SSuper {
		float minIncome;  // metal per second
		float maxTime;  // seconds
	} super;

	struct SWorkExt {
		bool canUpMex : 1;
		bool canUpGeo : 1;
	};
	std::unordered_map<CCircuitDef*, SWorkExt> workerDefs;

public:
	void UpdateAreaUsers();
private:
	std::unordered_set<terrain::SMobileType::Id> workerMobileTypes;
	std::map<terrain::SArea*, std::map<CCircuitDef*, int>> buildAreas;  // area <=> worker types

	virtual void Load(std::istream& is) override;
	virtual void Save(std::ostream& os) const override;

#ifdef DEBUG_VIS
public:
	void Log();
#endif
};

} // namespace circuit

#endif // SRC_CIRCUIT_MODULE_BUILDERMANAGER_H_
