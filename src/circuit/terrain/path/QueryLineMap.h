/*
 * QuerylineMap.h
 *
 *  Created on: Apr 26, 2020
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_TERRAIN_PATH_QUERYLINEMAP_H_
#define SRC_CIRCUIT_TERRAIN_PATH_QUERYLINEMAP_H_

#include "terrain/path/PathQuery.h"

namespace circuit {

// Synchronous straight-line check over the movement and threat arrays captured
// at creation. Unlike other queries it is not scheduled through RunQuery.
class CQueryLineMap: public IPathQuery {
public:
	CQueryLineMap(const CPathFinder& pathfinder, int id);
	virtual ~CQueryLineMap();

	void InitQuery(int threatXSize, int squareSize);

	// Tests cells after the start for a nonzero movement-array value and threat
	// at or below THREAT_MIN. COST_BLOCK is nonzero, so a blocked cell with low
	// threat can pass this check. Both positions must be inside the map.
	bool IsSafeLine(const springai::AIFloat3& startPos, const springai::AIFloat3& endPos) const;

private:
	int threatXSize = 0;
	int squareSize = 1;
};

} // namespace circuit

#endif // SRC_CIRCUIT_TERRAIN_PATH_QUERYLINEMAP_H_
