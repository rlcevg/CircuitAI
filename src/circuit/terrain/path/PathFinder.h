/*
 * PathFinder.h
 *
 *  Created on: Aug 25, 2015
 *      Author: rlcevg
 *      Original implementation: https://github.com/spring/KAIK/blob/master/PathFinder.h
 */

#ifndef SRC_CIRCUIT_TERRAIN_PATHFINDER_H_
#define SRC_CIRCUIT_TERRAIN_PATHFINDER_H_

#include "terrain/path/MicroPather.h"
#include "terrain/path/PathInfo.h"

#include <atomic>
#include <memory>
#include <functional>

namespace terrain {
	class CTerrainData;
	struct SAreaData;
}

namespace circuit {

class IPathQuery;
class CScheduler;
class CTerrainManager;
class CCircuitUnit;
class CCircuitDef;
class CThreatMap;
#ifdef DEBUG_VIS
class CCircuitAI;
#endif

// Builds queries against CircuitAI's coarse terrain grid. This is the AI's
// planning layer; issuing the resulting waypoints and actual unit movement
// are separate operations performed through the engine.
//
// A path-grid cell is one terrain sector (squareSize world units). Movement
// arrays use the same cells with an extra blocked border on every side. Their
// X/Y coordinates correspond to world X/Z, not world height.
class CPathFinder {
public:
	struct SMoveData {
		std::vector<float*> moveArrays;
	};
	using PathCallback = std::function<void (const IPathQuery* query)>;

	// terrainData must outlive the pathfinder. Allocate one independent search
	// workspace for each scheduler worker, indexed by its worker number.
	CPathFinder(terrain::CTerrainData* terrainData, int numThreads);
	virtual ~CPathFinder();

	// After terrain changes, rebuild the inactive movement arrays using the
	// new areas and placement reservations, then publish them for new queries.
	void UpdateAreaUsers(CTerrainManager* terrainMgr);
	void SetAreaUpdated(bool value) { isAreaUpdated = value; }

	const terrain::SAreaData* GetAreaData() const { return areaData; }

	// A move node is an integer grid index encoded in a void* for MicroPather;
	// it is an identifier, not a pointer to an object. Move coordinates include
	// the border; path coordinates and path indices do not.
	void* MoveXY2MoveNode(int x, int y) const;
	void MoveNode2MoveXY(void* node, int* x, int* y) const;
	springai::AIFloat3 MoveNode2Pos(void* node) const;
	void* Pos2MoveNode(springai::AIFloat3 pos) const;
	void Pos2MoveXY(springai::AIFloat3 pos, int* x, int* y) const;
	void Pos2PathXY(springai::AIFloat3 pos, int* x, int* y) const;
	int Pos2PathIndex(springai::AIFloat3 pos) const;
	int PathXY2PathIndex(int x, int y) const;
	void PathIndex2PathXY(int index, int* x, int* y) const;
	void PathIndex2MoveXY(int index, int* x, int* y) const;
	springai::AIFloat3 PathIndex2Pos(int index) const;

	// Create a query and call RunQuery to execute it. Positions and maxRange
	// are in world units. The single-target search measures its stopping radius
	// from the target cell, discarding the fractional part of maxRange divided
	// by squareSize. With 32-unit cells, a range of 95 gives a radius of 2 cells.
	// A radius of zero produces no path, even if start and target share a cell.
	// The worker calls hitTest(candidate, target) with unbordered path-grid
	// coordinates. Return true to accept the candidate. nullptr accepts all
	// candidates tested.
	// The search clamps the query's stored start and end positions to map bounds.
	// maxThreat excludes neighbors whose threat exceeds it. minThreat is
	// subtracted from the threat penalty, with a floor of zero. endPosOnly
	// keeps just the final world waypoint and still returns the full grid path.
	std::shared_ptr<IPathQuery> CreatePathSingleQuery(CCircuitUnit* unit, CThreatMap* threatMap,
			const springai::AIFloat3& startPos, const springai::AIFloat3& endPos, float maxRange,
			NSMicroPather::HitFunc&& hitTest = nullptr, float minThreat = 0.f, float maxThreat = std::numeric_limits<float>::max(), bool endPosOnly = false);
	// Divide maxRange in world units by squareSize and truncate to get the
	// radius in cells. Search for an endpoint on a grid ring near that radius
	// around each target. hitTest filters ring cells as in the single-target
	// query. withGoal adds each target cell without asking hitTest. A range
	// smaller than one cell yields no path.
	std::shared_ptr<IPathQuery> CreatePathMultiQuery(CCircuitUnit* unit, CThreatMap* threatMap,
			const springai::AIFloat3& startPos, float maxRange, const F3Vec& possibleTargets,
			NSMicroPather::HitFunc&& hitTest = nullptr, bool withGoal = false, float maxThreat = std::numeric_limits<float>::max(), bool endPosOnly = false);
	// Search toward the supplied path-grid indices or a cell beside endPos.
	// cdef determines the movement type and footprint width. The route is
	// returned as grid indices.
	std::shared_ptr<IPathQuery> CreatePathWideQuery(CCircuitUnit* unit, const CCircuitDef* cdef,
			const springai::AIFloat3& startPos, const springai::AIFloat3& endPos, const IndexVec& targets);
	// startPos must already be in bounds. The start cell receives zero cost
	// even if it is blocked or above maxThreat. The search only enters passable
	// neighbors at or below maxThreat.
	std::shared_ptr<IPathQuery> CreateCostMapQuery(CCircuitUnit* unit, CThreatMap* threatMap,
			const springai::AIFloat3& startPos, float maxThreat = std::numeric_limits<float>::max());
	// startPos.y helps select the movement and threat layers. Supply both
	// segment endpoints separately to CQueryLineMap::IsSafeLine.
	std::shared_ptr<IPathQuery> CreateLineMapQuery(CCircuitUnit* unit, CThreatMap* threatMap,
			const springai::AIFloat3& startPos);

	// SINGLE, MULTI, WIDE and COST queries run on a worker; their completion
	// job marks the query READY before invoking the callback. Scheduler jobs
	// hold weak query references, so retain the query until completion. LINE is
	// used synchronously and is not dispatched by RunQuery.
	//
	// In this example, pending is a std::shared_ptr<IPathQuery> stored by the
	// caller. Include QueryPathSingle.h where the callback is implemented.
	//   auto* finder = circuit->GetPathfinder();
	//   auto* threatMap = circuit->GetThreatMap();
	//   auto* scheduler = circuit->GetScheduler().get();
	//   pending = finder->CreatePathSingleQuery(unit, threatMap, from, to, range);
	//   finder->RunQuery(scheduler, pending, [](const IPathQuery* result) {
	//       const auto* single = static_cast<const CQueryPathSingle*>(result);
	//       const auto& path = single->GetPathInfo();
	//       if (path->path.empty()) return;  // no route was produced
	//       // Consume path->posPath here, or keep the shared path if needed.
	//   });
	// The callback runs from the scheduler's completion processing, not the
	// worker search. Releasing pending early can suppress work or completion.
	// The query borrows the unit and map arrays: retaining it does not keep the
	// unit alive or freeze movement/threat buffers across later map updates.
	// For a production caller, see IBuilderTask::UpdatePath and ApplyPath in
	// task/builder/BuilderTask.cpp; ITravelAction turns the waypoints into orders.
	void RunQuery(CScheduler* scheduler, const std::shared_ptr<IPathQuery>& query, PathCallback&& onComplete = nullptr);

	int GetSquareSize() const { return squareSize; }
	int GetPathMapXSize() const { return pathMapXSize; }
	int GetPathMapYSize() const { return pathMapYSize; }
	bool IsInPathMap(int x, int y, int radius) const {
		return (radius <= x && x <= pathMapXSize - 1 - radius)
			&& (radius <= y && y <= pathMapYSize - 1 - radius);
	}
	bool IsInPathMap(int x, int y) const {
		return (0 <= x) && (x <= pathMapXSize - 1)
			&& (0 <= y) && (y <= pathMapYSize - 1);
	}

private:
	SMoveData* GetNextMoveData() {
		return (pMoveData.load() == &moveData0) ? &moveData1 : &moveData0;
	}

	int MakeQueryId() { return queryId++; }
	enum class MoveType { UNDERWATER, CLOAK, AIR, SWIM, DIVE, SURF };
	MoveType GetMoveType(CCircuitUnit* unit, float elevation) const;
	MoveType GetMoveType(const CCircuitDef* cdef, float elevation) const;
	NSMicroPather::CostFunc GetMoveFun(MoveType mt, const CCircuitDef* cdef, float*& outMoveArray) const;
	NSMicroPather::CostFunc GetThreatFun(MoveType mt, const CCircuitDef* cdef, CThreatMap* threatMap, float*& outThreatArray) const;
	void FillMapData(IPathQuery* query, CCircuitUnit* unit, const CCircuitDef* cdef, float elevation);
	void FillMapData(IPathQuery* query, CCircuitUnit* unit, CThreatMap* threatMap, float elevation);

	void RunPathSingle(CScheduler* scheduler, const std::shared_ptr<IPathQuery>& query, PathCallback&& onComplete = nullptr);
	void RunPathMulti(CScheduler* scheduler, const std::shared_ptr<IPathQuery>& query, PathCallback&& onComplete = nullptr);
	void RunPathWide(CScheduler* scheduler, const std::shared_ptr<IPathQuery>& query, PathCallback&& onComplete = nullptr);
	void RunCostMap(CScheduler* scheduler, const std::shared_ptr<IPathQuery>& query, PathCallback&& onComplete = nullptr);

	void MakePath(IPathQuery* query, NSMicroPather::CMicroPather* micropather);
	void FindBestPath(IPathQuery* query, NSMicroPather::CMicroPather* micropather);
	void MakePathWide(IPathQuery* query, NSMicroPather::CMicroPather* micropather);
	void MakeCostMap(IPathQuery* query, NSMicroPather::CMicroPather* micropather);

	terrain::CTerrainData* terrainData;
	terrain::SAreaData* areaData;

	std::vector<NSMicroPather::CMicroPather*> micropathers;
	SMoveData moveData0, moveData1;
	std::atomic<SMoveData*> pMoveData;
	float* airMoveArray;
	struct SBlockCount {
		int structs;
		int reserve;
	};
	static std::vector<SBlockCount> blockArray;  // temporary array for moveArray construction
	bool isAreaUpdated;

	int squareSize;
	int moveMapXSize;  // +2 for edges
	int moveMapYSize;  // +2 for edges
	int pathMapXSize;
	int pathMapYSize;

	int queryId;

#ifdef DEBUG_VIS
private:
	bool isVis;
	int toggleFrame;
	CCircuitAI* circuit;
	CCircuitDef* dbgDef;
	springai::AIFloat3 dbgPos;
	int dbgType;
	std::shared_ptr<IPathQuery> dbgQuery;
public:
	std::shared_ptr<IPathQuery> CreateDbgPathQuery(CThreatMap* threatMap,
			const springai::AIFloat3& endPos, float maxRange,
			float minThreat = 0.f, float maxThreat = std::numeric_limits<float>::max());
	void SetDbgDef(CCircuitDef* cdef) { dbgDef = cdef; }
	CCircuitDef* GetDbgDef() const { return dbgDef; }
	void SetDbgPos(const springai::AIFloat3& pos) { dbgPos = pos; }
	const springai::AIFloat3& GetDbgPos() const { return dbgPos; }
	void SetDbgType(int type) { dbgType = type; }
	int GetDbgType() const { return dbgType; }
	void SetDbgQuery(const std::shared_ptr<IPathQuery>& query) { dbgQuery = query; }
	void UpdateVis(const IndexVec& path);
	void ToggleVis(CCircuitAI* circuit);
#endif
};

} // namespace circuit

#endif // SRC_CIRCUIT_TERRAIN_PATHFINDER_H_
