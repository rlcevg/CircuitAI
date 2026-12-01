/*
 * MapManager.cpp
 *
 *  Created on: Dec 21, 2019
 *      Author: rlcevg
 */

#include "map/MapManager.h"
#include "map/ThreatMap.h"
#include "map/InfluenceMap.h"
#include "CircuitAI.h"

#include "spring/SpringCallback.h"
#include "spring/SpringMap.h"

#include "Mod.h"

namespace circuit {

using namespace springai;

CMapManager::CMapManager(CCircuitAI* circuit, float decloakRadius)
		: circuit(circuit)
{
	CMap* map = circuit->GetMap();
	int mapWidth = map->GetWidth();
	Mod* mod = circuit->GetCallback()->GetMod();
	int losMipLevel = mod->GetLosMipLevel();
	int radarMipLevel = mod->GetRadarMipLevel();
	delete mod;

//	map->GetRadarMap(radarMap);
	radarWidth = mapWidth >> radarMipLevel;
	map->GetSonarMap(sonarMap);
	radarResConv = SQUARE_SIZE << radarMipLevel;
	map->GetLosMap(losMap);
	losWidth = mapWidth >> losMipLevel;
	losResConv = SQUARE_SIZE << losMipLevel;

	threatMap = new CThreatMap(this, decloakRadius);
	inflMap = new CInfluenceMap(this);
}

CMapManager::~CMapManager()
{
	delete threatMap;
	delete inflMap;
}

void CMapManager::InitMaps()
{
	threatMap->ReadConfig();
	inflMap->ReadConfig();
}

void CMapManager::PrepareUpdate()
{
//	circuit->GetMap()->GetRadarMap(radarMap);
	circuit->GetMap()->GetSonarMap(sonarMap);
	circuit->GetMap()->GetLosMap(losMap);
}

void CMapManager::EnqueueUpdate()
{
	threatMap->EnqueueUpdate();
	inflMap->EnqueueUpdate();
}

bool CMapManager::IsUpdating() const
{
	return threatMap->IsUpdating() || inflMap->IsUpdating();
}

bool CMapManager::HostileInLOS(CEnemyUnit* enemy)
{
	if (enemy->IsHidden()) {
		return false;
	}

	if (enemy->NotInRadarAndLOS() && IsInLOS(enemy->GetPos())) {
		// The last reported position is visible but the contact isn't. Keep its
		// record for later rediscovery, but omit it from active map snapshots.
		enemy->SetHidden();
		return false;
	}

	if (enemy->IsInLOS()) {
		threatMap->SetEnemyUnitThreat(enemy);
	}

	return true;
}

bool CMapManager::PeaceInLOS(CEnemyUnit* enemy)
{
	if (enemy->IsHidden()) {
		return false;
	}

	if (enemy->NotInRadarAndLOS() && IsInLOS(enemy->GetPos())) {
		enemy->SetHidden();
		return false;
	}

	return true;
}

bool CMapManager::IsSuddenThreat(CEnemyUnit* enemy) const
{
	return !enemy->IsKnown(circuit->GetLastFrame())
			|| (!enemy->IsInRadar() && enemy->GetCircuitDef()->IsMobile());
}

bool CMapManager::EnemyEnterLOS(CEnemyUnit* enemy)
{
	// Possible cases:
	// (1) Unknown enemy that has been detected for the first time
	// (2) Unknown enemy that was only in radar enters LOS
	// (3) Known enemy that already was in LOS enters again

	const bool wasKnown = enemy->IsKnown(circuit->GetLastFrame());
	enemy->SetInLOS();

	if (!enemy->IsAttacker()) {
		if (enemy->GetInfluence() > .0f) {  // (2)
			// An unidentified radar contact was assumed hostile. LOS revealed a
			// non-attacker, so move it to the peaceful set and clear that threat.
			if (enemy->IsHidden()) {
				enemy->ClearHidden();
			}
			hostileUnits.erase(enemy->GetId());
			peaceUnits[enemy->GetId()] = enemy;
			enemy->ClearThreat();
			threatMap->SetEnemyUnitRange(enemy);
		} else if (peaceUnits.find(enemy->GetId()) == peaceUnits.end()) {
			peaceUnits[enemy->GetId()] = enemy;
			threatMap->SetEnemyUnitRange(enemy);
		} else if (enemy->IsHidden()) {
			enemy->ClearHidden();
		}

		enemy->UpdateInRadarData(enemy->GetUnit()->GetPos());
		enemy->UpdateInLosData();
		enemy->SetKnown(circuit->GetLastFrame());

		return !wasKnown;
	}

	if (hostileUnits.find(enemy->GetId()) == hostileUnits.end()) {
		hostileUnits[enemy->GetId()] = enemy;
	} else if (enemy->IsHidden()) {
		enemy->ClearHidden();
	}

	enemy->UpdateInRadarData(enemy->GetUnit()->GetPos());
	enemy->UpdateInLosData();
	threatMap->SetEnemyUnitRange(enemy);
	threatMap->SetEnemyUnitThreat(enemy);
	enemy->SetKnown(circuit->GetLastFrame());

	return !wasKnown;
}

void CMapManager::EnemyLeaveLOS(CEnemyUnit* enemy)
{
	enemy->ClearInLOS();
}

void CMapManager::EnemyEnterRadar(CEnemyUnit* enemy)
{
	// Possible cases:
	// (1) Unknown enemy wanders at radars
	// (2) Known enemy that once was in los wandering at radar
	// (3) EnemyEnterRadar invoked right after EnemyEnterLOS in area with no radar

	enemy->SetLastSeen(-1);
	enemy->SetInRadar();

	if (enemy->IsInLOS()) {  // (3)
		return;
	}

	if (!enemy->IsAttacker()) {  // (2)
		if (enemy->IsHidden()) {
			enemy->ClearHidden();
		}

		enemy->UpdateInRadarData(enemy->GetUnit()->GetPos());

		return;
	}

	bool isNew = false;
	auto it = hostileUnits.find(enemy->GetId());
	if (it == hostileUnits.end()) {  // (1)
		std::tie(it, isNew) = hostileUnits.emplace(enemy->GetId(), enemy);
	} else if (enemy->IsHidden()) {
		enemy->ClearHidden();
	}

	enemy->UpdateInRadarData(enemy->GetUnit()->GetPos());
	if (isNew) {  // unknown enemy enters radar for the first time
		threatMap->NewEnemy(enemy);
	}
}

void CMapManager::EnemyLeaveRadar(CEnemyUnit* enemy)
{
	// Record the frame radar contact was lost. This does not erase the cached
	// position or imply destruction; LOS may still see the unit independently.
	enemy->SetLastSeen(circuit->GetLastFrame());
	enemy->ClearInRadar();
}

bool CMapManager::EnemyDestroyed(CEnemyUnit* enemy)
{
	const bool isKnown = enemy->IsKnown(circuit->GetLastFrame());

	auto it = hostileUnits.find(enemy->GetId());
	if (it == hostileUnits.end()) {
		peaceUnits.erase(enemy->GetId());
		return isKnown;
	}

	hostileUnits.erase(it);
	return isKnown;
}

void CMapManager::AddFakeEnemy(CEnemyFake* enemy)
{
	enemyFakes.insert(enemy);
	threatMap->SetEnemyUnitRange(enemy);
	threatMap->SetEnemyUnitThreat(enemy);
}

void CMapManager::DelFakeEnemy(CEnemyFake* enemy)
{
	enemyFakes.erase(enemy);
}

bool CMapManager::IsInLOS(const AIFloat3& pos) const
{
	// Sensor maps are downsampled: one cell spans (1 << mip level) map squares,
	// see Mod->GetLosMipLevel() and Mod->GetRadarMipLevel(), so the *ResConv
	// values are SQUARE_SIZE << mip level. Convert world-space x and z to cell
	// coordinates separately, then index as z * width + x using that sensor
	// map's width. Its bottom-right cell is at width * height - 1.
	// Recoil uses the same mip level for sonar and radar (see
	// rts/Sim/Misc/LosHandler.cpp).

	// This lookup assumes Mod->GetRequireSonarUnderWater() is true and uses a
	// fixed depth cutoff. Recoil checks the option and the unit's underwater
	// state in LosHandler.cpp.
	// FIXME: See CSolidObject::UpdatePhysicalState in
	// rts/Sim/Objects/SolidObject.cpp for the underwater-state calculation.
	if (pos.y < -SQUARE_SIZE * 5) {
		const int x = (int)pos.x / radarResConv;
		const int z = (int)pos.z / radarResConv;
		if (sonarMap[z * radarWidth + x] <= 0) {
			return false;
		}
	}
	// convert from world coordinates to losmap coordinates
	const int x = (int)pos.x / losResConv;
	const int z = (int)pos.z / losResConv;
	return losMap[z * losWidth + x] > 0;
}

// Position-based radar lookups are disabled. Enemy radar events supply
// contact state, and the radar bitmap is not refreshed.
//bool CMapManager::IsInRadar(const AIFloat3& pos) const
//{
//	// convert from world coordinates to radarmap coordinates
//	const int x = (int)pos.x / radarResConv;
//	const int z = (int)pos.z / radarResConv;
//	return ((pos.y < -SQUARE_SIZE * 5) ? sonarMap : radarMap)[z * radarWidth + x] > 0;
//}

} // namespace circuit
