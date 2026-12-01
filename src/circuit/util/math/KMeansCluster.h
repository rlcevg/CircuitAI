/*
 * KMeansCluster.h
 *
 *  Created on: Mar 7, 2016
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_UTIL_MATH_KMEANSCLUSTER_H_
#define SRC_CIRCUIT_UTIL_MATH_KMEANSCLUSTER_H_

#include <vector>

namespace springai {
	class AIFloat3;
}

namespace circuit {

class CKMeansCluster final {
public:
	CKMeansCluster(const springai::AIFloat3& initPos);
	~CKMeansCluster();

	// Run one assignment/update step, not a full convergence loop. positions
	// must be nonempty and newK positive. Distance uses X/Z; updated means
	// average all three coordinates. A zero result is replaced by positions[0].
	void Iteration(const std::vector<springai::AIFloat3>& positions, int newK);
	const std::vector<springai::AIFloat3>& GetMeans() const { return means; }

private:
	std::vector<springai::AIFloat3> means;
};

} // namespace circuit

#endif // SRC_CIRCUIT_UTIL_MATH_KMEANSCLUSTER_H_
