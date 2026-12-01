/*
 * EnemyManager.h
 *
 *  Created on: Dec 25, 2019
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_UNIT_ENEMY_ENEMYMANAGER_H_
#define SRC_CIRCUIT_UNIT_ENEMY_ENEMYMANAGER_H_

#include "unit/CoreUnit.h"
#include "unit/CircuitDef.h"
#include "unit/enemy/EnemyUnit.h"
#include "util/MaskHandler.h"

#include <limits>

namespace terrain {
	struct SArea;
}

namespace circuit {

class CCircuitAI;
class CQuadField;

// Owns ally-team enemy contacts and prepares snapshots for map updates and
// grouping. A worker groups contacts, then the game thread publishes the result.
class CEnemyManager final {
public:
	friend class CInitScript;

	using EnemyUnits = std::unordered_map<ICoreUnit::Id, CEnemyUnit*>;
	using EnemyFakes = std::set<CEnemyFake*>;
	struct SEnemyGroup {
		explicit SEnemyGroup(const springai::AIFloat3& p)
			: pos(p), cost(0.f), influence(0.f), vagueMetric(1.f)
		{
			roleCosts.fill(0.f);
		}
		std::vector<ICoreUnit::Id> units;
		springai::AIFloat3 pos;
		std::array<float, CMaskHandler::GetMaxMasks()> roleCosts;
		float cost;
		float influence;  // thr_mod applied
		float vagueMetric;
	};

	CEnemyManager(CCircuitAI* circuit);
	~CEnemyManager();

	void ApplyAuthority(CCircuitAI* authority);

	CEnemyUnit* GetEnemyUnit(ICoreUnit::Id unitId) const;

	const std::set<CEnemyUnit*>& GetDyingEnemies() const { return enemyDying; }

	const std::vector<SEnemyData>& GetHostileDatas() const { return hostileDatas; }
	const std::vector<SEnemyData>& GetPeaceDatas() const { return peaceDatas; }

	// Limit sensor refreshes per call and update the spatial index. Retired
	// entries are skipped without spending the refresh quota. A radar-leave
	// timestamp retires a contact after 20 minutes, even with LOS still set.
	// Radar entry clears that timestamp.
	void UpdateEnemyDatas(CQuadField& quadField);

	// Copy eligible contacts to snapshots before starting the worker. MapManager
	// excludes hidden contacts and marks a contact hidden if neither sensor sees
	// it but its last position is currently visible. Hidden contacts stay cached.
	// Remove fakes at expiry or when their position passes the
	// map's LOS check, which also requires sonar below its depth cutoff.
	void PrepareUpdate();
	// Schedule grouping using the prepared snapshots; callers coordinate so
	// that another update is not already running.
	void EnqueueUpdate();
	bool IsUpdating() const { return isUpdating; }

	// The first overload returns false if the engine supplies no definition.
	// It returns true immediately for a matching cached definition, leaving its
	// ignore flag alone. A changed definition uses the second overload, which
	// refreshes the definition, cost and ignore flag and returns !IsIgnore().
	bool UnitInLOS(CEnemyUnit* data);
	bool UnitInLOS(CEnemyUnit* data, CCircuitDef::Id unitDefId);
	std::pair<CEnemyUnit*, bool> RegisterEnemyUnit(ICoreUnit::Id unitId, bool isInLOS);
	CEnemyUnit* RegisterEnemyUnit(springai::Unit* e);

	CEnemyFake* RegisterEnemyFake(CCircuitDef::Id unitDefId, const springai::AIFloat3& pos, int timeout);
	void UnregisterEnemyFake(CEnemyFake* data);

	// Remove the contact from lookup and mark it dying. UpdateEnemyDatas
	// skips entries marked DYING before checking DEAD for deletion.
	void UnregisterEnemyUnit(CEnemyUnit* data);
	void DyingEnemy(CEnemyUnit* enemy, int frame);
private:
	void DyingEnemy(CEnemyUnit* enemy);
	void DeleteEnemyUnit(CEnemyUnit* data);

public:
	float GetEnemyCost(CCircuitDef::RoleT type) const {
		return enemyInfos[type].cost;
	}
	float GetEnemyThreat(CCircuitDef::RoleT type) const {
		return enemyInfos[type].threat;
	}
	void AddEnemyCost(const CEnemyUnit* e);
	void DelEnemyCost(const CEnemyUnit* e);
	float GetMobileThreat() const { return mobileThreat; }
	float GetStaticThreat() const { return staticThreat; }
	float GetEnemyThreat() const { return mobileThreat + staticThreat; }
	bool IsAirValid() const { return GetEnemyThreat(ROLE_TYPE(AA)) <= maxAAThreat; }

	// AttackTask and SuperTask use the latest published groups to choose
	// targets. Fake contacts affect the estimates and have no unit IDs.
	const std::vector<SEnemyGroup>& GetEnemyGroups() const { return enemyGroups; }
	const springai::AIFloat3& GetEnemyPos() const { return enemyPos; }
	float GetMinGroupThreat() const { return enemyGroups[minThreatGroupIdx].influence; }
	float GetPreMaxGroupThreat() const { return enemyGroups[preMaxThreatGroupIdx].influence; }
	float GetMaxGroupThreat() const { return enemyGroups[maxThreatGroupIdx].influence; }
	float GetEnemyMobileCost() const { return enemyMobileCost; }

	void UpdateAreaUsers(CCircuitAI* ai);
	void SetAreaUpdated(bool value) { isAreaUpdated = value; }
	const std::unordered_set<const terrain::SArea*>& GetEnemyAreas() const { return enemyAreas; }

	void ReadConfig();
private:
	void KMeansIteration();

	struct SGroupData {
		std::vector<SEnemyGroup> enemyGroups;
		springai::AIFloat3 enemyPos;
		int minThreatGroupIdx;
		int preMaxThreatGroupIdx;
		int maxThreatGroupIdx;
	};

	void Prepare();
	std::shared_ptr<IMainJob> Update();
	void Apply();
	void SwapBuffers();
	SGroupData* GetNextGroupData() {
		return (pGroupData.load() == &groupData0) ? &groupData1 : &groupData0;
	}

	CCircuitAI* circuit;

	EnemyUnits enemyUnits;  // owner
	EnemyFakes enemyFakes;  // owner

	std::vector<CEnemyUnit*> enemyUpdates;
	unsigned int enemyIterator;

	int dyingFrame;
	std::set<CEnemyUnit*> enemyDying;

	std::vector<SEnemyData> hostileDatas;  // immutable during threaded processing
	std::vector<SEnemyData> peaceDatas;  // immutable during threaded processing

	SGroupData groupData0, groupData1;  // Double-buffer for threading
	std::atomic<SGroupData*> pGroupData;
	std::vector<SEnemyGroup>& enemyGroups;
	springai::AIFloat3 enemyPos;
	int minThreatGroupIdx;
	int preMaxThreatGroupIdx;
	int maxThreatGroupIdx;
	bool isUpdating;

	float enemyMobileCost;
	float mobileThreat;  // thr_mod.mobile applied
	float staticThreat;  // thr_mod.static applied
	struct SInitThreatMod {
		float inMobile;
		float inStatic;
	} initThrMod;
	float maxAAThreat = 0.f;
	struct SEnemyInfo {
		float cost;
		float threat;
	};
	std::array<SEnemyInfo, CMaskHandler::GetMaxMasks()> enemyInfos;

	bool isAreaUpdated;
	std::unordered_set<const terrain::SArea*> enemyAreas;
};

} // namespace circuit

#endif // SRC_CIRCUIT_UNIT_ENEMY_ENEMYMANAGER_H_
