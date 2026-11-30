/*
 * HierarchCluster.h
 *
 *  Created on: Mar 21, 2015
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_UTIL_MATH_HIERARCHCLUSTER_H_
#define SRC_CIRCUIT_UTIL_MATH_HIERARCHCLUSTER_H_

#include <vector>

namespace circuit {

template <class T> class CRagMatrix;

class CHierarchCluster final {
public:
	using Clusters = std::vector<std::vector<int>>;

	CHierarchCluster();
	~CHierarchCluster();

	// Complete-link clustering: repeatedly merge the closest pair at or below
	// maxDistance, using the maximum inter-cluster distance after each merge.
	// Mutates distmatrix; returned member indices refer to its original rows.
	// The returned data is replaced on the next call and owned by this object.
	const Clusters& Clusterize(CRagMatrix<float>& distmatrix, float maxDistance);
	const Clusters& GetClusters() const { return iclusters; }

private:
	Clusters iclusters;
};

} // namespace circuit

#endif // SRC_CIRCUIT_UTIL_MATH_HIERARCHCLUSTER_H_
