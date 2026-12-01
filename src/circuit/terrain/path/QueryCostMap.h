/*
 * QueryCostMap.h
 *
 *  Created on: Apr 26, 2020
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_TERRAIN_PATH_QUERYCOSTMAP_H_
#define SRC_CIRCUIT_TERRAIN_PATH_QUERYCOSTMAP_H_

#include "terrain/path/PathQuery.h"

namespace circuit {

// A reachable-cell cost map from a starting point. Costs are estimates from
// CircuitAI's path grid, not elapsed game time or engine path lengths.
class CQueryCostMap: public IPathQuery {
public:
	CQueryCostMap(const CPathFinder& pathfinder, int id);
	virtual ~CQueryCostMap();

	void InitQuery(const springai::AIFloat3& startPos, float maxThreat);

	void Prepare();

	// Worker-side output; consumers should wait for READY before reading it.
	std::vector<float>& GetCostMapRef() { return costMap; }

	// Input Data
	const springai::AIFloat3& GetStartPos() const { return startPos; }
	const float GetMaxThreat() const { return maxThreat; }

	// Return the lowest reachable cost among eight samples around endPos, or
	// -1 if none is reachable. Pass an in-bounds endPos and a nonnegative radius
	// in world units. The cardinal offset r is radius divided by the cell width,
	// rounded down. Each diagonal axis uses int(r / sqrt(2) + 1). When r is zero,
	// the unchecked diagonal samples still lie one cell away, so keep endPos
	// at least one path cell from the map edge.
	float GetCostAt(const springai::AIFloat3& endPos, int radius) const;

private:
	std::vector<float> costMap;

	springai::AIFloat3 startPos;
	float maxThreat = 0.f;
};

} // namespace circuit

#endif // SRC_CIRCUIT_TERRAIN_PATH_QUERYCOSTMAP_H_
