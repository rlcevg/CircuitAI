/*
 * MetalManager.h
 *
 *  Created on: Dec 9, 2014
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_METALMANAGER_H_
#define SRC_CIRCUIT_METALMANAGER_H_

#include "resource/MetalData.h"
#include "unit/CircuitUnit.h"
#include "lemon/adaptors.h"
#include "lemon/dijkstra.h"

namespace circuit {

class CCircuitAI;
class CMetalData;
class CScheduler;
template <class T> class CRagMatrix;

// Tracks metal-extractor sites for an AI team. MetalData stores the map's
// positions and cluster graph; this manager tracks which sites are reserved
// or occupied and chooses a site for a builder. A "mex" is a metal extractor.
class CMetalManager final {
public:
	CMetalManager(CCircuitAI* circuit, CMetalData* metalData);
	~CMetalManager();

private:
	void Init();

	void ParseMetalSpots();

public:
	bool HasMetalSpots() const { return (metalData->IsInitialized() && !metalData->IsEmpty()); }
	bool HasMetalClusters() const { return !metalData->GetClusters().empty(); }
	bool IsClusterizing() const { return metalData->IsClusterizing(); }

	// Group nearby spots using the commander's movement type to estimate routes
	// for smaller maps. commDef must have movement data. Builds shared cluster
	// data; the scheduler's initialization step then prepares this manager's
	// per-cluster counters and path search.
	void ClusterizeMetal(CCircuitDef* commDef);
	void SetAuthority(CCircuitAI* authority) { circuit = authority; }

	const CMetalData::Metals& GetSpots() const { return metalData->GetSpots(); }

	const int FindNearestSpot(const springai::AIFloat3& pos) const {
		return metalData->FindNearestSpot(pos);
	}
	const int FindNearestSpot(const springai::AIFloat3& pos, CMetalData::PointPredicate& predicate) const {
		return metalData->FindNearestSpot(pos, predicate);
	}
	void FindSpotsInRadius(const springai::AIFloat3& pos, const float radius, CMetalData::IndicesDists& outIndices) const {
		metalData->FindSpotsInRadius(pos, radius, outIndices);
	}
	// Append spot indices and squared distances from the midpoint. Candidates
	// lie inside both the circle whose diameter joins the positions and the
	// axis-aligned X/Z box between them; this is not a path or corridor search.
	void FindWithinRangeSpots(const springai::AIFloat3& posFrom, const springai::AIFloat3& posTo,
							  CMetalData::IndicesDists& outIndices) const;

	const int FindNearestCluster(const springai::AIFloat3& pos) const {
		return metalData->FindNearestCluster(pos);
	}
	const int FindNearestCluster(const springai::AIFloat3& pos, CMetalData::PointPredicate& predicate) const {
		return metalData->FindNearestCluster(pos, predicate);
	}

	const CMetalData::Clusters& GetClusters() const { return metalData->GetClusters(); }
	const CMetalData::ClusterGraph& GetClusterGraph() const { return metalData->GetClusterGraph(); }
	const CMetalData::ClusterCostMap& GetClusterEdgeCosts() const { return metalData->GetClusterEdgeCosts(); }

public:
	// Open means available for another build reservation. Changing it updates
	// the cluster's queued count; index must identify an initialized spot.
	// The position overload uses the nearest spot, not an exact position match.
	void SetOpenSpot(int index, bool value);
	void SetOpenSpot(const springai::AIFloat3& pos, bool value);
	bool IsOpenSpot(int index) const { return metalInfos[index].isOpen; }
	bool IsOpenSpot(const springai::AIFloat3& pos) const;
	// Reconcile observed allied extractors with the previous snapshot, at most
	// once per frame. The supplied vector overload expects units sorted by ID.
	void MarkAllyMexes();
	void MarkAllyMexes(const std::vector<CAllyUnit*>& mexes);
	int GetMexCount() const { return markedMexes.size(); }
	bool IsClusterFinished(int index) const {
		return clusterInfos[index].finishedCount >= GetClusters()[index].idxSpots.size();
	}
	bool IsClusterQueued(int index) const {
		return clusterInfos[index].queuedCount >= GetClusters()[index].idxSpots.size();
	}
	bool IsMexInFinished(int index) const;
	int GetCluster(int index) const { return metalInfos[index].clusterId; }

	// Search from the cluster nearest pos through clusters whose centers pass
	// the threat check. Use the first eligible cluster by path cost and return
	// the index of its closest spot to pos that passes predicate. Return -1 if
	// no eligible cluster can be reached. Build searches skip fully queued or
	// finished clusters as destinations.
	int GetSpotToBuild(const springai::AIFloat3& pos, CMetalData::PointPredicate& predicate);
	int GetSpotToUpgrade(const springai::AIFloat3& pos, CMetalData::PointPredicate& predicate);

	// Check both the index and approximate X/Z position; elevation is ignored.
	bool IsSpotValid(int index, const springai::AIFloat3& pos) const;

	float GetSpotMinIncome() const { return metalData->GetSpotMinIncome(); }
	float GetSpotAvgIncome() const { return metalData->GetSpotAvgIncome(); }
	float GetSpotMaxIncome() const { return metalData->GetSpotMaxIncome(); }
	float GetSpotStdDeviation() const { return metalData->GetSpotStdDeviation(); }

	float GetClusterMinIncome() const { return metalData->GetClusterMinIncome(); }
	float GetClusterAvgIncome() const { return metalData->GetClusterAvgIncome(); }
	float GetClusterMaxIncome() const { return metalData->GetClusterMaxIncome(); }
	float GetClusterStdDeviation() const { return metalData->GetClusterStdDeviation(); }

private:
	class SafeCluster;
	class BuildCluster;
	class UpgradeCluster;
	using ClusterGraph = lemon::FilterNodes<const CMetalData::ClusterGraph, SafeCluster>;
	using ShortPath = lemon::Dijkstra<ClusterGraph, CMetalData::ClusterCostMap>;

	int GetSpotToDo(const springai::AIFloat3& pos, CMetalData::PointPredicate& predicate,
			std::function<CMetalData::ClusterGraph::Node (ShortPath* shortPath)>&& doGoal);

	CCircuitAI* circuit;
	CMetalData* metalData;

	struct SMetalInfo {
		bool isOpen;
		int clusterId;
	};
	struct SClusterInfo {
		unsigned int queuedCount;
		unsigned int finishedCount;
	};
	std::vector<SMetalInfo> metalInfos;
	std::vector<SClusterInfo> clusterInfos;

	int markFrame;
	struct SMex {
		ICoreUnit::Id unitId;
		int index;
	};
	std::deque<SMex> markedMexes;  // sorted by insertion

	SafeCluster* threatFilter;
	ClusterGraph* filteredGraph;
	ShortPath* shortPath;

	static std::vector<int> indices;  // NOTE: micro-opt
};

} // namespace circuit

#endif // SRC_CIRCUIT_METALMANAGER_H_
