/*
 * SpringMap.h
 *
 *  Created on: Nov 8, 2019
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_SPRING_SPRINGMAP_H_
#define SRC_CIRCUIT_SPRING_SPRINGMAP_H_

#include "util/Defines.h"

#include "Map.h"

struct SSkirmishAICallback;

namespace circuit {

// Owns the generated Map wrapper; the direct C callback is borrowed.
class CMap final {
public:
	CMap(const struct SSkirmishAICallback* clb, springai::Map* m);
	~CMap();

	// For the five grids below, the direct callbacks fill caller-owned
	// vectors in place and avoid the generated Map methods' temporary
	// arrays and returned vector allocations. An empty vector is sized
	// from the engine. A nonempty vector keeps its size and limits the copy.
	void GetHeightMap(FloatVec& outHeightMap) const;
	void GetSlopeMap(FloatVec& outSlopeMap) const;

	void GetRadarMap(IntVec& radarMap) const;
	void GetSonarMap(IntVec& sonarMap) const;
	void GetLosMap(IntVec& losMap) const;

	// Map width/height are in map squares (one square is SQUARE_SIZE world
	// units); elevation coordinates and result use world units.
	float GetElevationAt(float x, float z) const { return map->GetElevationAt(x, z); }
	int GetWidth() const { return map->GetWidth(); }
	int GetHeight() const { return map->GetHeight(); }
	const char* GetName() const { return map->GetName(); }

	// facing is an engine build-facing value. The engine performs its own
	// placement checks; this wrapper does not reserve the site.
	bool IsPossibleToBuildAt(springai::UnitDef* unitDef, const springai::AIFloat3& pos, int facing) const {
		return map->IsPossibleToBuildAt(unitDef, pos, facing);
	}
	springai::AIFloat3 FindClosestBuildSite(springai::UnitDef* unitDef, const springai::AIFloat3& pos, float searchRadius, int minDist, int facing) {
		return map->FindClosestBuildSite(unitDef, pos, searchRadius, minDist, facing);
	}

	float GetWaterDamage() const { return map->GetWaterDamage(); }
	float GetMinWind() const { return map->GetMinWind(); }
	float GetMaxWind() const { return map->GetMaxWind(); }
	float GetCurWind() const { return map->GetCurWind(); }
	float GetTidalStrength() const { return map->GetTidalStrength(); }

	float GetExtractorRadius(springai::Resource* resource) { return map->GetExtractorRadius(resource); }
	// Leave spots unchanged if the float count is not divisible by three.
	// Otherwise replace them with X/Z world coordinates and the estimated
	// extractor yield in Y, used to compare spots.
	void GetResourceMapSpotsPositions(springai::Resource* resource, F3Vec& spots) const;
	void GetResourceMap(springai::Resource* resource, ShortVec& metalMap) const;
	float GetMaxResource(springai::Resource* resource) { return map->GetMaxResource(resource); }

	springai::AIFloat3 GetMousePos() const { return map->GetMousePos(); }
	springai::Drawer* GetDrawer() const { return map->GetDrawer(); }

private:
	const struct SSkirmishAICallback* sAICallback;
	springai::Map* map;  // owner
};

} // namespace circuit

#endif // SRC_CIRCUIT_SPRING_SPRINGMAP_H_
