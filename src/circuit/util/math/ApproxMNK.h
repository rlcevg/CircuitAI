/*
 * ApproxMNK.h
 *
 *  Created on: Mar 22, 2015
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_UTIL_MATH_APPROXMNK_H_
#define SRC_CIRCUIT_UTIL_MATH_APPROXMNK_H_

#include <vector>

namespace circuit {

class CApproxMNK final {
public:
	using Vector = std::vector<float>;

	// Fit Y from X with a degree-n polynomial by equal-weight least squares:
	// choose coefficients that minimize the sum of squared prediction errors.
	// GetValueAt evaluates that fitted polynomial at a requested X value.
	// Requires n <= 4, equal-sized inputs, more than n samples, and
	// nonsingular normal equations.
	CApproxMNK(unsigned int n, const Vector& X, const Vector& Y);
	~CApproxMNK();

	float GetValueAt(float x);

private:
	Vector coeffs;
};

} // namespace circuit

#endif // SRC_CIRCUIT_UTIL_MATH_APPROXMNK_H_
