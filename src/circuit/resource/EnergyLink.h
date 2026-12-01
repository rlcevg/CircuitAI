/*
 * EnergyLink.h
 *
 *  Created on: Apr 29, 2015
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_RESOURCE_ENERGYLINK_H_
#define SRC_CIRCUIT_RESOURCE_ENERGYLINK_H_

#include "resource/GridLink.h"
#include "unit/CoreUnit.h"
#include "util/Data.h"

#include <map>
#include <set>

namespace circuit {

#define MIN_COSTMOD	0.01f

// Tracks pylon connectivity between two cluster endpoints. The stored pylons
// form a graph of overlapping ranges; the two endpoint positions act as
// zero-radius vertices. The link owns its endpoint and pylon objects.
class CEnergyLink final: public IGridLink {
public:
	struct SPylon: public utils::Markable<SPylon, int> {
		SPylon() : pos(-RgtVector), range(0.f) {}
		SPylon(const springai::AIFloat3& p, float r) : pos(p), range(r) {}
		springai::AIFloat3 pos;
		float range;
		std::set<SPylon*> neighbors;
	};
	using Pylons = std::map<ICoreUnit::Id, SPylon*>;

	// idx0/idx1 identify clusters; P0/P1 are their world-space endpoints.
	// The endpoints must differ in X/Z because their 2D distance is a divisor.
	CEnergyLink(int idx0, const springai::AIFloat3& P0, int idx1, const springai::AIFloat3& P1);
	virtual ~CEnergyLink();

	// Add an overlap-graph vertex unless this unit ID is already present.
	// Tangent ranges do not connect: overlap checks use strict inequality.
	void AddPylon(ICoreUnit::Id unitId, const springai::AIFloat3& pos, float range);
	// Removes the ID if present. The success path compares an erased iterator,
	// so its return value cannot safely be used as a removal-success flag.
	bool RemovePylon(ICoreUnit::Id unitId);
	// Recheck connectivity; recompute frontier heads if the link is disconnected.
	void CheckConnection();
	const SPylon* GetSourceHead() const { return source->head; }
	const SPylon* GetTargetHead() const { return target->head; }

	// Multiplier based on remaining gap relative to original endpoint distance;
	// the planner uses it in the spanning plan and it is not capped at one.
	float GetCostMod() const { return costMod; }
	// Make the endpoint whose cluster ID equals index the source;
	// callers must pass one of the two endpoint IDs.
	void SetSource(int index);
	const springai::AIFloat3& GetSourcePos() const { return source->pylon.pos; }
	const springai::AIFloat3& GetTargetPos() const { return target->pylon.pos; }

	const Pylons& GetPylons() const { return pylons; }

private:
	struct SVertex {
		SVertex(int index, const springai::AIFloat3& pos)
			: index(index), pylon(pos, 0.f), head(&pylon)
		{}
		int index;
		SPylon pylon;
		SPylon* head;
	};
	SVertex *source, *target;  // owner

	Pylons pylons;  // owner
	float invDistance;
	float costMod;
};

} // namespace circuit

#endif // SRC_CIRCUIT_RESOURCE_ENERGYLINK_H_
