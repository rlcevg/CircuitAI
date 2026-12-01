/*
 * QueryPathSingle.h
 *
 *  Created on: Apr 26, 2020
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_TERRAIN_PATH_QUERYPATHSINGLE_H_
#define SRC_CIRCUIT_TERRAIN_PATH_QUERYPATHSINGLE_H_

#include "terrain/path/PathQuery.h"

namespace circuit {

// Request for a route ending within a grid radius of one target.
// Prepare allocates the shared result. An empty path indicates no route.
class CQueryPathSingle: public IPathQuery {
public:
	CQueryPathSingle(const CPathFinder& pathfinder, int id);
	virtual ~CQueryPathSingle();

	void InitQuery(const springai::AIFloat3& startPos, const springai::AIFloat3& endPos,
			float maxRange, NSMicroPather::HitFunc&& hitTest,
			float minThreat, float maxThreat, bool endPosOnly);

	void Prepare();

	// Mutable access is for the search worker. Prepare allocates pPath before
	// the worker uses these references; callers should not modify them while it runs.
	springai::AIFloat3& GetStartPosRef() { return startPos; }
	springai::AIFloat3& GetEndPosRef() { return endPos; }
	CPathInfo& GetPathInfoRef() { return *pPath; }
	float& GetPathCostRef() { return pathCost; }

	// Input Data
	const springai::AIFloat3& GetStartPos() const { return startPos; }
	const springai::AIFloat3& GetEndPos() const { return endPos; }
	const float GetMaxRange() const { return maxRange; }
	const NSMicroPather::HitFunc& GetHitTest() const { return hitTest; }
	const float GetMaxThreat() const { return maxThreat; }
	const float GetMinThreat() const { return minThreat; }

	// After READY, inspect GetPathInfo()->path or posPath for a result. pathCost
	// is the accumulated search score, not an elapsed time in seconds.
	const std::shared_ptr<CPathInfo>& GetPathInfo() const { return pPath; }
	const float GetPathCost() const { return pathCost; }

private:
	std::shared_ptr<CPathInfo> pPath;
	float pathCost = 0.f;

	springai::AIFloat3 startPos;
	springai::AIFloat3 endPos;
	float maxRange = 0.f;
	NSMicroPather::HitFunc hitTest;
	float minThreat = 0.f;
	float maxThreat = 0.f;
	bool endPosOnly = false;
};

} // namespace circuit

#endif // SRC_CIRCUIT_TERRAIN_PATH_QUERYPATHSINGLE_H_
