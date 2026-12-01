/*
 * LagrangeInterPol.h
 *
 *  Created on: Mar 21, 2015
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_UTIL_LAGRANGEINTERPOL_H_
#define SRC_CIRCUIT_UTIL_LAGRANGEINTERPOL_H_

#include <vector>

namespace circuit {

class CLagrangeInterPol final {
public:
	using Vector = std::vector<float>;

	// Construct a polynomial passing through each (X[i], Y[i]) sample.
	// X and Y must have equal lengths and distinct X values; duplicate X
	// values produce zero denominators. An empty input evaluates to zero.
	CLagrangeInterPol(const Vector& X, const Vector& Y);
	~CLagrangeInterPol();

	float GetValueAt(float x); // Evaluates the polynomial, including outside X's range.

private:
	std::vector<float> xs, ys, ts;
};

} // namespace circuit

#endif // SRC_CIRCUIT_UTIL_LAGRANGEINTERPOL_H_
