/*
 * PathQuery.h
 *
 *  Created on: Apr 22, 2020
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_TERRAIN_PATH_PATHQUERY_H_
#define SRC_CIRCUIT_TERRAIN_PATH_PATHQUERY_H_

#include "terrain/path/PathFinder.h"

namespace circuit {

class CCircuitUnit;

// A request and its result travel together while a path search is scheduled.
// Create through CPathFinder, retain the shared_ptr, then inspect the matching
// concrete query after READY or in the completion callback. READY marks
// completion. Use the concrete result to check for a route or read costs.
class IPathQuery {
public:
	enum class Type: char {NONE = 0, SINGLE, MULTI, WIDE, COST, LINE, _SIZE_};
	// LINE queries are used synchronously and are not advanced by RunQuery.
	enum class State: char {NONE = 0, PROCESS, READY, _SIZE_};

protected:
	IPathQuery(const CPathFinder& pathfinder, int id, Type type);
	virtual ~IPathQuery();

public:
	int GetId() const { return id; }
	Type GetType() const { return type; }

	void SetState(State value) { state.store(value); }
	State GetState() const { return state.load(); }

	void Init(const float* canMoveArray, const float* threatArray,
			  NSMicroPather::CostFunc&& moveFun, NSMicroPather::CostFunc&& threatFun,
			  CCircuitUnit* unit = nullptr);

	const float* GetCanMoveArray() const { return canMoveArray; }
	const float* GetThreatArray() const { return threatArray; }
	const NSMicroPather::CostFunc& GetMoveFun() const { return moveFun; }
	const NSMicroPather::CostFunc& GetThreatFun() const { return threatFun; }
	const terrain::SAreaData* GetAreaData() const { return pathfinder.GetAreaData(); }

	CCircuitUnit* GetUnit() const { return unit; }

protected:
	const CPathFinder& pathfinder;  // NOTE: double-check threaded calls

	int id;
	Type type;
	std::atomic<State> state;

	// A query borrows the current movement and threat buffers when set up.
	// Update attempts run at AREA_UPDATE_RATE for terrain and
	// THREAT_UPDATE_RATE for threat. Publishing a later update can make
	// the query's buffers stale, and future updates may reuse them.
	const float* canMoveArray;
	const float* threatArray;
	NSMicroPather::CostFunc moveFun;
	NSMicroPather::CostFunc threatFun;

	CCircuitUnit* unit;  // optional borrowed pointer; does not keep the unit alive
};

} // namespace circuit

#endif // SRC_CIRCUIT_TERRAIN_PATH_PATHQUERY_H_
