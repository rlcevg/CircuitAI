/*
 * QueryPathWide.h
 *
 *  Created on: Jan 18, 2022
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_TERRAIN_PATH_QUERYPATHWIDE_H_
#define SRC_CIRCUIT_TERRAIN_PATH_QUERYPATHWIDE_H_

#include "terrain/path/PathQuery.h"

namespace circuit {

// Request for a route with room for a wider unit, typically to connect a
// factory exit to a reserved bus path. targets are path-grid indices.
class CQueryPathWide: public IPathQuery {
public:
	CQueryPathWide(const CPathFinder& pathfinder, int id);
	virtual ~CQueryPathWide();

	void InitQuery(const springai::AIFloat3& startPos, const springai::AIFloat3& endPos,
					const IndexVec& targets, int howWide);

	void Prepare();

	// Mutable references are used by the worker after Prepare creates pPath.
	springai::AIFloat3& GetStartPosRef() { return startPos; }
	springai::AIFloat3& GetEndPosRef() { return endPos; }
	IndexVec& GetTargetsRef() { return targets; }
	CPathInfo& GetPathInfoRef() { return *pPath; }
	float& GetPathCostRef() { return pathCost; }

	// Input Data
	const springai::AIFloat3& GetStartPos() const { return startPos; }
	const springai::AIFloat3& GetEndPos() const { return endPos; }
	int GetHowWide() const { return howWide; }

	// After READY, inspect path for success; pathCost is a search score, not
	// elapsed time. This search fills grid indices but does not fill posPath.
	// An empty grid path means no route was produced.
	const std::shared_ptr<CPathInfo>& GetPathInfo() const { return pPath; }
	const float GetPathCost() const { return pathCost; }

private:
	std::shared_ptr<CPathInfo> pPath;
	float pathCost = 0.f;

	springai::AIFloat3 startPos;
	springai::AIFloat3 endPos;
	IndexVec targets;
	int howWide = 1;  // sector width; values other than 1-3 use the 4-wide check
};

} // namespace circuit

#endif // SRC_CIRCUIT_TERRAIN_PATH_QUERYPATHWIDE_H_
