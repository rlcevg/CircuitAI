/*
 * PathInfo.h
 *
 *  Created on: Apr 21, 2022
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_TERRAIN_PATH_PATHINFO_H_
#define SRC_CIRCUIT_TERRAIN_PATH_PATHINFO_H_

#include "util/Defines.h"

namespace circuit {

class CPathFinder;

// The search result in two forms: compact grid indices for path processing
// and world positions for movement orders. A search can keep the full index
// path while omitting its initial world waypoints after straight-line refining.
class CPathInfo {
public:
	CPathInfo(bool last = false) : start(0), isEndPos(last) {}
	~CPathInfo() {}

	// Clears both vectors, but does not reset start/isEndPos or stop a unit
	// already following this object through TravelAction.
	void Clear() { posPath.clear(); path.clear(); }  // FIXME: stop TravelAction
	// Append one world position and its corresponding unbordered grid index.
	void PushPos(const springai::AIFloat3& pos, CPathFinder* pathfinder);

	// For a normal refined path, posPath[i] corresponds to path[start + i].
	// With isEndPos, path still contains the grid route, while posPath contains
	// only its final cell center with sampled elevation; it does not align with
	// path[0] unless the route has one cell.
	F3Vec posPath;  // World-space waypoints derived from path.
	IndexVec path;  // Path-grid indices, including any refined-away prefix.
	size_t start;  // Offset into path for the first normal waypoint.
	bool isEndPos;  // Request only the final world-space position when filling.
};

} // namespace circuit

#endif // SRC_CIRCUIT_TERRAIN_PATH_PATHINFO_H_
