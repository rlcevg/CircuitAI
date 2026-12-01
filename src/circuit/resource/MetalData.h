/*
 * MetalData.h
 *
 *  Created on: Aug 11, 2014
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_STATIC_METALDATA_H_
#define SRC_CIRCUIT_STATIC_METALDATA_H_

#include "map/GridAnalyzer.h"
#include "util/Defines.h"
#include "util/math/Geometry.h"
#include "kdtree/nanoflann.hpp"
#include "lemon/smart_graph.h"

#include "AIFloat3.h"

#include <vector>
#include <atomic>
#include <memory>
#include <set>

namespace springai {
	class Resource;
}

namespace circuit {

class CCircuitAI;
class CMap;

template <class T> class CRagMatrix;

// Map-derived metal spots and their clusters, shared with managers that make
// build and energy-network plans. A cluster groups nearby extractor sites;
// its graph connects clusters so callers can search between them.
class CMetalData final: public bwem::IGrid {
public:
	using ClusterGraph = lemon::SmartGraph;
	using ClusterCostMap = ClusterGraph::EdgeMap<float>;

	struct SMetal {
		float income;  // Expected metal yield supplied or estimated for this spot.
		springai::AIFloat3 position;  // World-space extractor position.
	};
	using Metals = std::vector<SMetal>;
	using PointPredicate = nanoflann::KNNCondResultSet<float, int>::Predicate;
	using MetalIndices = std::vector<int>;
	using IndicesDists = std::vector<std::pair<int, float>>;
	struct SCluster {
		MetalIndices idxSpots;
		springai::AIFloat3 position;  // X/Z center of enclosing circle; mean Y
		springai::AIFloat3 weightCentr; // arithmetic mean, not income-weighted
		float income;
		float radius;
	};
	using Clusters = std::vector<SCluster>;

public:
	CMetalData();
	~CMetalData();
	// Store the spot list and build the X/Z nearest-neighbor index. The const
	// rvalue parameter is copied; callers must not assume it is moved from.
	void Init(const Metals&& spots);

	bool IsInitialized() const { return isInitialized; }
	bool IsEmpty() const { return spots.empty(); }

	bool IsClusterizing() const { return isClusterizing.load(); }
	void SetClusterizing(bool value) { isClusterizing = value; }

	float GetSpotMinIncome() const { return spotMinIncome; }
	float GetSpotAvgIncome() const { return spotAvgIncome; }
	float GetSpotMaxIncome() const { return spotMaxIncome; }
	float GetSpotStdDeviation() const { return spotStdDeviation; }

	float GetClusterMinIncome() const { return clusterMinIncome; }
	float GetClusterAvgIncome() const { return clusterAvgIncome; }
	float GetClusterMaxIncome() const { return clusterMaxIncome; }
	float GetClusterStdDeviation() const { return clusterStdDeviation; }

	const Metals& GetSpots() const { return spots; }

	// Spatial queries use X/Z only. Nearest queries return -1 if no match.
	const int FindNearestSpot(const springai::AIFloat3& pos) const;
	const int FindNearestSpot(const springai::AIFloat3& pos, PointPredicate& predicate) const;
	// Replace outIndices with unsorted spot indices and squared X/Z distances.
	void FindSpotsInRadius(const springai::AIFloat3& pos, const float radius,
			CMetalData::IndicesDists& outIndices) const;

	const int FindNearestCluster(const springai::AIFloat3& pos) const;
	const int FindNearestCluster(const springai::AIFloat3& pos, PointPredicate& predicate) const;

	const Clusters& GetClusters() const { return clusters; }
	const ClusterGraph& GetClusterGraph() const { return clusterGraph; }
	const ClusterCostMap& GetClusterEdgeCosts() const { return clusterEdgeCosts; }

	// Hierarchical clustering with the complete-link metric.
	// Merge spot groups while their complete-link distance is <= maxDistance:
	// that distance is the largest pairwise distance between groups. distmatrix
	// supplies pairwise costs and is modified during clustering. This also
	// builds the cluster graph and search index; it is not thread-safe or reusable.
	void Clusterize(float maxDistance, CRagMatrix<float>& distmatrix);
	void Statistics(); // Intended for one call: accumulated averages are not reset.

	// Store the terrain pointer and sector dimensions, then release the
	// temporary resource map. The disabled analysis leaves outSpots as supplied.
	void AnalyzeMap(CCircuitAI* circuit, CMap* map, springai::Resource* res, bwem::IGrid* ter, F3Vec& outSpots);
	virtual bool IsWalkable(int xSlope, int ySlope) const;  // x, y in slope map
	// Append sampled resource-map candidates. Their Y coordinate carries income,
	// not elevation; the caller converts it before storing the spot.
	void MakeResourcePoints(CMap* map, springai::Resource* res, F3Vec& vectoredSpots);

	const SMetal& operator[](int idx) const { return spots[idx]; }

	// coords contains alternating X/Z values. Triangulate the points, discard
	// edges that are long relative to the other sides of an adjacent triangle,
	// and call addEdge with point indices. distance supplies the edge metric.
	// If triangulation throws, MakeConvexHull provides a fallback chain.
	static void TriangulateGraph(const std::vector<double>& coords,
			std::function<float (std::size_t A, std::size_t B)> distance,
			std::function<void (std::size_t A, std::size_t B)> addEdge);
	// Order points around a pivot using a Graham-scan-style comparator. The
	// open chain starts at the last point, then visits the pivot and remaining
	// points. Requires at least one point.
	static void MakeConvexHull(const std::vector<double>& coords,
			std::function<void (std::size_t A, std::size_t B)> addEdge);
private:
	void BuildClusterGraph();

	bool isInitialized;
	ShortVec metalMap;
	bwem::IGrid* terrain;
	Metals spots;
	geom::SPointAdaptor<Metals> spotsAdaptor;
	using MetalTree = nanoflann::KDTreeSingleIndexAdaptor<
			nanoflann::L2_Simple_Adaptor<float, geom::SPointAdaptor<Metals> >,
			geom::SPointAdaptor<Metals>,
			2 /* dim */, int>;
	MetalTree metalTree;
	float spotMinIncome;
	float spotAvgIncome;
	float spotMaxIncome;
	float spotStdDeviation;

	Clusters clusters;
	geom::SPointAdaptor<Clusters> clustersAdaptor;
	using ClusterTree = nanoflann::KDTreeSingleIndexAdaptor<
			nanoflann::L2_Simple_Adaptor<float, geom::SPointAdaptor<Clusters> >,
			geom::SPointAdaptor<Clusters>,
			2 /* dim */, int>;
	ClusterTree clusterTree;
	float clusterMinIncome;
	float clusterAvgIncome;
	float clusterMaxIncome;
	float clusterStdDeviation;

	ClusterGraph clusterGraph;
	ClusterCostMap clusterEdgeCosts;

	std::atomic<bool> isClusterizing;
};

} // namespace circuit

#endif // SRC_CIRCUIT_STATIC_METALDATA_H_
