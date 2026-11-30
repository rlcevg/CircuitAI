/*
 * MapManager.h
 *
 *  Created on: Dec 21, 2019
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_MAP_MAPMANAGER_H_
#define SRC_CIRCUIT_MAP_MAPMANAGER_H_

#include "unit/enemy/EnemyManager.h"

namespace circuit {

class CCircuitAI;
class CThreatMap;
class CInfluenceMap;

// Coordinates the AI's view of the battlefield. Threat maps estimate danger
// to different unit types from known enemy contacts. The coarser combined
// influence map estimates friendly strength minus hostile strength.
class CMapManager final {
public:
	CMapManager(CCircuitAI* circuit, float decloakRadius);
	~CMapManager();

	void InitMaps();

	void SetAuthority(CCircuitAI* authority) { circuit = authority; }
	CCircuitAI* GetCircuit() const { return circuit; }

	CThreatMap* GetThreatMap() const { return threatMap; }
	CInfluenceMap* GetInflMap() const { return inflMap; }

	// "Hostile" means considered capable of attacking, not a different team
	// relationship: both sets contain enemy contacts. A contact with no known
	// definition is conservatively treated as an attacker. Contacts can remain
	// in these sets after sensors lose them; hidden contacts are filtered when
	// building the current threat/influence input snapshots.
	const CEnemyManager::EnemyUnits& GetHostileUnits() const { return hostileUnits; }
	const CEnemyManager::EnemyUnits& GetPeaceUnits() const { return peaceUnits; }
	const CEnemyManager::EnemyFakes& GetEnemyFakes() const { return enemyFakes; }

	// Refresh the cached line-of-sight (LOS) and sonar grids before queuing
	// threat and influence updates. Wait for IsUpdating to return false before
	// queuing another refresh. Lookups use the latest published layers.
	void PrepareUpdate();
	void EnqueueUpdate();
	bool IsUpdating() const;
	// Return whether the remembered contact remains usable for the next map
	// snapshot. Losing both sensors does not immediately remove a contact: its
	// last position is retained until that position is in LOS and the unit is
	// still absent, at which point it is marked hidden (not deleted). Rediscovery
	// can clear hidden. Hostile contacts in LOS also have threat recalculated.
	bool HostileInLOS(CEnemyUnit* enemy);
	bool PeaceInLOS(CEnemyUnit* enemy);

	bool IsSuddenThreat(CEnemyUnit* enemy) const;

	// Sensor events update the remembered contact and hostile/peaceful sets.
	// EnemyEnterLOS returns true if the contact was still unknown, and
	// EnemyDestroyed returns true if it was already known. Both checks count
	// a contact as known only if it first entered line of sight in an earlier frame.
	bool EnemyEnterLOS(CEnemyUnit* enemy);
	void EnemyLeaveLOS(CEnemyUnit* enemy);
	void EnemyEnterRadar(CEnemyUnit* enemy);
	void EnemyLeaveRadar(CEnemyUnit* enemy);
	bool EnemyDestroyed(CEnemyUnit* enemy);

	void AddFakeEnemy(CEnemyFake* enemy);
	void DelFakeEnemy(CEnemyFake* enemy);

	// Test a valid world position against the cached LOS grid. Deep positions
	// additionally require sonar, using an approximate fixed depth cutoff.
	bool IsInLOS(const springai::AIFloat3& pos) const;
//	bool IsInRadar(const springai::AIFloat3& pos) const;

private:
	CCircuitAI* circuit;

	CThreatMap* threatMap;
	CInfluenceMap* inflMap;

	CEnemyManager::EnemyUnits hostileUnits;
	CEnemyManager::EnemyUnits peaceUnits;
	CEnemyManager::EnemyFakes enemyFakes;

//	IntVec radarMap;
	IntVec sonarMap;
	IntVec losMap;

	int radarWidth;
	int radarResConv;
	int losWidth;
	int losResConv;
};

} // namespace circuit

#endif // SRC_CIRCUIT_MAP_MAPMANAGER_H_
