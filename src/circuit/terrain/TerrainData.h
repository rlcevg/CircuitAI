/*
 * TerrainData.h
 *
 *  Created on: Dec 15, 2014
 *      Author: rlcevg
 */
// _____________________________________________________
//
// Origin: RAI - Skirmish AI for Spring
// Author: Reth / Michael Vadovszki
// _____________________________________________________

// NOTES:
// "position blocks" refers to the in-game units of measurement
// A Map Preview Block is 512x512 position blocks
// GetMapWidth(),GetMapHeight(),GetHeightMap() uses 8x8 position blocks
// GetMetalMap(),GetSlopeMap() uses 16x16 position blocks

#ifndef SRC_CIRCUIT_TERRAIN_TERRAINDATA_H_
#define SRC_CIRCUIT_TERRAIN_TERRAINDATA_H_

#include "map/GridAnalyzer.h"
#include "util/Defines.h"

#include "AIFloat3.h"

#include <map>
#include <vector>
#include <atomic>
#include <memory>

struct SSkirmishAICallback;

namespace springai {
	class MoveData;
}

namespace circuit {
	class CCircuitAI;
	class CScheduler;
	class CGameAttribute;
	class IMainJob;
	class CMap;
}

namespace terrain {

struct SArea;
struct SAreaSector;
struct SMobileType;
struct SImmobileType;
struct SSector;

// One sector as seen by a particular movement type. S points to terrain
// measurements shared by all types; area identifies the connected region
// this type can traverse, or is null when no region was assigned.
struct SAreaSector {
	SAreaSector() : S(nullptr), area(nullptr) {}

	SSector* S;  // always valid
	SArea* area;
	// CTerrainManager::GetAlternativeSector fills these caches on demand.
	// The mobile search finds a sector usable by another movement type. A null
	// mobile type denotes a flyer and returns the source sector directly. The
	// immobile cache can use a null key, and either cache can hold a null result.
	std::map<SMobileType*, SAreaSector*> sectorAlternativeM;
	std::map<SImmobileType*, SSector*> sectorAlternativeI;
};

// A connected set of sectors traversable by one movement type on the coarse
// terrain grid. An area can exist with areaUsable false if it covers less
// than 16% of the map.
struct SArea {
	SArea(SMobileType* TMMobileType)
		: areaUsable(false)
		, mobileType(TMMobileType)
		, percentOfMap(.0f)
	{}

	bool areaUsable;  // Should units of this type be used in this area
	SMobileType* mobileType;
	std::map<int, SAreaSector*> sector;         // key = sector index, a list of all sectors belonging to it
	std::map<int, SAreaSector*> sectorClosest;  // key = sector indexes not in "sector", indicates the sector belonging to this map-area with the closest distance
	// Use CTerrainManager::GetClosestSector to populate and read this lazy cache.
	float percentOfMap;  // 0-100
};

#define MAP_AREA_LIST_SIZE	50

// Terrain capabilities shared by unit definitions with the same movement
// properties. area groups sectors that this movement type can reach together.
struct SMobileType {
	using Id = int;

	SMobileType()
		: typeUsable(false)
		, areaLargest(nullptr)
		, maxSlope(.0f)
		, maxElevation(.0f)
		, minElevation(.0f)
		, canHover(false)
		, canFloat(false)
		, moveData(nullptr)
		, udCount(0)
	{}

	bool typeUsable;  // Should units of this type be used on this map
	std::vector<SAreaSector> sector;  // Each MoveType has it's own sector list, GlobalTerrainMap->GetSectorIndex() gives an index
	std::vector<SArea> area;  // Each MoveType has it's own MapArea list
	// Largest recorded area, even if areaUsable is false. Null if none was retained.
	SArea* areaLargest;

	float maxSlope;      // = MoveData*->maxSlope
	float maxElevation;  // = -ud->minWaterDepth
	float minElevation;  // = -MoveData*->depth
	bool canHover;
	bool canFloat;
	std::shared_ptr<springai::MoveData> moveData;
	int udCount;
};

// Terrain measurements for one coarse part of the map. Positions use engine
// world units (elmos): X/Z are the map plane and Y is elevation. Sector
// indices increase across X, then along Z.
struct SSector {
	SSector()
		: isWater(false)
		, percentLand(.0f)
		, minElevation(.0f)
		, maxElevation(.0f)
		, maxSlope(.0f)
	{}

	bool isWater;  // True when at most half the sampled sector is land.
	springai::AIFloat3 position;  // center of the sector, same as unit positions

	// Recomputed for sectors affected by terrain updates as well as at initialization.
	float percentLand;   // 0-100
	float minElevation;  // 0 or less for water
	float maxElevation;
	float maxSlope;      // 0 or higher
};

// Placement restrictions for definitions that cannot move, such as buildings.
// Its sector map is a coarse suitability filter, not an engine build check.
struct SImmobileType {
	using Id = int;

	SImmobileType()
		: typeUsable(false)
		, minElevation(.0f)
		, maxElevation(.0f)
		, canHover(false)
		, canFloat(false)
		, udCount(0)
	{}

	bool typeUsable;  // Should units of this type be used on this map
	std::map<int, SSector*> sector;         // a list of sectors useable by these units
	std::map<int, SSector*> sectorClosest;  // key = sector indexes not in "sector", indicates the closest sector in "sector"
	float minElevation;
	float maxElevation;
	bool canHover;
	bool canFloat;
	int udCount;
};

// A terrain snapshot. Its vectors own the objects referred to by pointers in
// SArea/SAreaSector. Pointer users must coordinate a handover to a new snapshot.
struct SAreaData {
	SAreaData()
		: minElevation(.0f)
		, maxElevation(.0f)
		, percentLand(.0f)
		, heightMapXSize(0)
	{}

	// Sample the height grid at an in-bounds world X/Z position; no bounds
	// checking or interpolation is performed here.
	float GetElevationAt(float posX, float posZ) const {
		return heightMap[int(posZ) / SQUARE_SIZE * heightMapXSize + int(posX) / SQUARE_SIZE];
	}

	std::vector<SMobileType> mobileType;      // Used for mobile units, not all movedatas are used
	std::vector<SImmobileType> immobileType;  // Used for immobile units
	std::vector<SAreaSector> sectorAirType;   // used for flying units, GetSectorIndex gives an index
	std::vector<SSector> sector;  // global sector data, GetSectorIndex gives an index

	float minElevation;  // minimum elevation
	float maxElevation;  // maximum elevation
	float percentLand;  // 0 to 100

	FloatVec heightMap;
	int heightMapXSize;  // height map width
};

#define BOUND_EXT	3e3f

// Shared terrain analysis for allied CircuitAI instances. Init samples the
// engine maps and groups sectors by movement type; AnalyzeMap also builds
// strategic areas and choke points. Later changes are calculated into the
// inactive SAreaData buffer before users switch to the new snapshot.
class CTerrainData final: public bwem::IGrid {
public:
	CTerrainData();
	virtual ~CTerrainData();
	void Init(circuit::CCircuitAI* circuit);
	void AnalyzeMap(circuit::CCircuitAI* circuit);

	static circuit::CMap* GetMap() { return map; }
	// Clamp X/Z into the playable map; Y is left unchanged. The directional
	// overload limits a displacement pos + dir * len to the map and updates
	// len; with normalized horizontal dir this is the 2D travel distance.
	static void CorrectPosition(springai::AIFloat3& position);
	static springai::AIFloat3 CorrectPosition(const springai::AIFloat3& pos, const springai::AIFloat3& dir, float& len);

	static inline bool IsNotInBounds(const springai::AIFloat3& pos) {
		return (pos.x < -BOUND_EXT) || (pos.z < -BOUND_EXT) || (pos.x > boundX) || (pos.z > boundZ) || (pos == ZeroVector);
	}
	static float boundX;
	static float boundZ;

// >>> RAI's GlobalTerrainMap ---- BEGIN
	// Convert world position to a row-major sector index. Caller must ensure
	// position is in bounds. IsSectorValid() checks only the flattened index,
	// which is not a full X/Z bounds check.
	int GetSectorIndex(const springai::AIFloat3& position) const {
		return sectorXSize * (int(position.z) / convertStoP) + int(position.x) / convertStoP;
	}
	bool IsSectorValid(const int& sIndex) {
		return (sIndex >= 0) && (sIndex < sectorXSize * sectorZSize);
	}

	// Two snapshots allow the worker to prepare terrain while existing readers
	// still use the published one. Scheduling coordinates the later switch.
	SAreaData areaData0, areaData1;
	std::atomic<SAreaData*> pAreaData;
	std::map<int, SMobileType::Id> udMobileType;    // key = ud->id, Used to find a TerrainMapMobileType for a unit
	std::map<int, SImmobileType::Id> udImmobileType;  // key = ud->id, Used to find a TerrainMapImmobileType for a unit

	bool waterIsHarmful;  // Water damage (e.g. lava or acid) or a harmful-water setting.
	bool waterIsAVoid;    // Excludes hover movement too (e.g. on space maps).

	static int convertStoP;  // Sector to Position: times this value for conversion, divide for the reverse

private:
//	int GetFileValue(int& fileSize, char*& file, std::string entry);
// <<< RAI's GlobalTerrainMap ---- END

	bwem::CGridAnalyzer::SConfig ReadConfig(circuit::CCircuitAI* circuit);

	void DelegateAuthority(circuit::CCircuitAI* curOwner);

// >>> Threaded areas updater ---- BEGIN
private:
	void EnqueueUpdate();
	std::shared_ptr<circuit::IMainJob> UpdateAreas();
	void ScheduleUsersUpdate();
public:
	void OnAreaUsersUpdated();
	SAreaData* GetNextAreaData() {
		return (pAreaData.load() == &areaData0) ? &areaData1 : &areaData0;
	}

private:
	static circuit::CMap* map;
	std::shared_ptr<circuit::CScheduler> scheduler;
	circuit::CGameAttribute* gameAttribute;
	FloatVec slopeMap;
	int slopeMapXSize;  // slope map width
	bool isUpdating;
	int aiToUpdate;
// <<< Threaded areas updater ---- END

public:
	virtual bool IsWalkable(int xSlope, int ySlope) const;  // x, y in slope map

	int GetConvertStoSM() const { return convertStoP / SLOPE_TILE; }  // sector to slope map
	int GetConvertStoHM() const { return convertStoP / HEIGHT_TILE; }  // sector to height map

	bool IsInitialized() const { return isInitialized; }

private:
	bool isInitialized;
	bool isAnalyzed;
	SMobileType const* rmt;  // reference mobileType to analyze

#ifdef DEBUG_VIS
private:
	std::vector<std::pair<uint32_t, float*>> sdlWindows;
	void UpdateVis();
public:
	void ToggleVis(int frame);
#endif
};

} // namespace terrain

#endif // SRC_CIRCUIT_TERRAIN_TERRAINDATA_H_
