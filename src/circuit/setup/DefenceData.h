/*
 * DefenceData.h
 *
 *  Created on: Sep 20, 2015
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_SETUP_DEFENCEDATA_H_
#define SRC_CIRCUIT_SETUP_DEFENCEDATA_H_

#include "util/math/Geometry.h"
#include "kdtree/nanoflann.hpp"

#include "AIFloat3.h"

#include <vector>

namespace circuit {

class CCircuitAI;
class CMetalManager;

// Stores candidate defence locations derived from terrain choke points and
// groups of metal spots, plus configured radii and guard limits. The
// constructor queues a job to populate these points during initialization,
// after the metal clusters are available.
class CDefenceData final {
public:
	struct SDefPoint {
		springai::AIFloat3 position;
		float cost;
		int id;
	};
	using DefPoints = std::vector<SDefPoint>;
	using DefIndices = std::vector<int>;
	struct SClusterInfo {
		DefIndices idxPoints;  // index of SDefPoint in defPoints array
	};

public:
	CDefenceData(CCircuitAI* circuit);
	~CDefenceData();

	void ReadConfig(CCircuitAI* circuit);
private:
	void Init(CCircuitAI* circuit);

public:
	const DefPoints& GetDefPoints() const { return defPoints; }
	const DefIndices& GetDefIndices(int cluster) const { return clusterInfos[cluster].idxPoints; }
	// Search the points of the cluster nearest pos. Use the first point as the
	// fallback regardless of its cost. Return the last later point whose
	// recorded cost is at least cost and which is closer than the first in X/Z.
	// If there is no cluster, return nullptr. A selected cluster must have points.
	SDefPoint* GetDefPoint(const springai::AIFloat3& pos, float cost);
	SDefPoint* GetDefPoint(int pointId) { return &defPoints[pointId]; } // valid index required
	float GetPointRange() const { return pointRange; }

	void SetBaseRange(float range);
	float GetBaseRange() const { return baseRange; }
	float GetCommRadBegin() const { return commRadBegin; }
	// Interpolate the configured commander radius using baseDist in world units
	// and the initial base range. Later SetBaseRange calls keep that slope.
	// Distances beyond the initial range extrapolate the radius.
	float GetCommRad(float baseDist) const {
		return commRadFraction * baseDist + commRadBegin;
	}
	unsigned int GetGuardTaskNum() const { return guardTaskNum; }
	unsigned int GetGuardsNum() const { return guardsNum; }
	int GetGuardFrame() const { return guardFrame; }

private:
	CMetalManager* metalManager;
	std::vector<SClusterInfo> clusterInfos;

	DefPoints defPoints;  // starting part corresponds to choke points, rest are points in cluster
	geom::SPointAdaptor<DefPoints> defAdaptor;
	using DefTree = nanoflann::KDTreeSingleIndexAdaptor<
			nanoflann::L2_Simple_Adaptor<float, geom::SPointAdaptor<DefPoints> >,
			geom::SPointAdaptor<DefPoints>,
			2 /* dim */, int>;
	DefTree defTree;  // TODO: replace cluster points, currently unused

	float baseRadMin = 0.f;
	float baseRadMax = 0.f;
	float baseRange = 0.f;
	float commRadBegin = 0.f;
	float commRadFraction = 0.f;

	unsigned int guardTaskNum = 0;
	unsigned int guardsNum = 0;
	int guardFrame = 0;

	float pointRange = 0.f;
};

} // namespace circuit

#endif // SRC_CIRCUIT_SETUP_DEFENCEDATA_H_
