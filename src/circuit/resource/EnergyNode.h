/*
 * EnergyNode.h
 *
 *  Created on: Oct 5, 2019
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_RESOURCE_ENERGYNODE_H_
#define SRC_CIRCUIT_RESOURCE_ENERGYNODE_H_

#include "resource/GridLink.h"
#include "resource/MetalData.h"
#include "unit/CoreUnit.h"
#include "lemon/list_graph.h"

namespace circuit {

// Tracks the local graph connecting metal spots and pylons within one cluster.
// Vertices are spots or pylons; edges represent overlapping connection ranges.
class CEnergyNode final: public IGridLink {
public:
	struct SPylon {
		SPylon() : pos(-RgtVector), range(0.f) {}
		SPylon(const springai::AIFloat3& p, float r) : pos(p), range(r) {}
		springai::AIFloat3 pos;
		float range;
	};
	using SpotGraph = lemon::ListGraph;
	using SpotNodeMap = SpotGraph::NodeMap<SPylon>;
	using SpotCostMap = SpotGraph::EdgeMap<float>;
	using Pylons = std::map<ICoreUnit::Id, SpotGraph::Node>;

	CEnergyNode(int index, const CMetalData::SCluster& cluster, const CMetalData::Metals& spots);
	virtual ~CEnergyNode();

	// unitId identifies the pylon, pos is its world position, and range is its
	// connection radius. AddPylon returns false for an existing ID.
	bool AddPylon(ICoreUnit::Id unitId, const springai::AIFloat3& pos, float range);
	// Removes the ID if present. The success-path return compares an erased
	// iterator, so callers cannot rely on it as a removal-success flag.
	bool RemovePylon(ICoreUnit::Id unitId);
	// Recompute connectivity from a metal spot. IsMexed only requires all
	// metal spots to be reachable; IsFinished requires every graph node reachable.
	void CheckConnection();
	const SPylon& GetSourceHead();
	const SPylon& GetTargetHead() const { return spotNodes[target]; }

	bool IsMexed() const { return isMexed; }
	// Select the central-pylon strategy when no pylon covers the cluster center,
	// there are more than two metal spots, and cluster radius exceeds 60% of radius.
	bool IsPylonable(float radius) const;
	const springai::AIFloat3& GetCenterPos() const { return info.pos; }

	const Pylons& GetPylons() const { return pylons; }

private:
	void BuildMexGraph(SpotGraph& graph, SpotCostMap& edgeCosts,
			const CMetalData::SCluster& cluster, const CMetalData::Metals& spots);

	SpotGraph spotGraph;
	SpotNodeMap spotNodes;
	SpotCostMap spotEdgeCosts;

	SpotGraph::Node source, target;
	Pylons pylons;
	bool isMexed;

	struct SInfo {
		SInfo(int index, const springai::AIFloat3& pos, float radius)
			: index(index), pos(pos), radius(radius)
		{}
		int index;
		std::set<SpotGraph::Node> mexes;  // TODO: property in SpotNodeMap?
		springai::AIFloat3 pos;
		std::set<ICoreUnit::Id> neighbors;
		float radius;
	} info;
};

} // namespace circuit

#endif // SRC_CIRCUIT_RESOURCE_ENERGYNODE_H_
