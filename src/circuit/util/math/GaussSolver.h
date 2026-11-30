/*
 * GaussSolver.h
 *
 *  Created on: Mar 21, 2015
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_UTIL_MATH_GAUSSSOLVER_H_
#define SRC_CIRCUIT_UTIL_MATH_GAUSSSOLVER_H_

#include <vector>

namespace circuit {

class CGaussSolver final {
public:
	using Vector = std::vector<float>;
	using Matrix = std::vector<Vector>;

	CGaussSolver();
	~CGaussSolver();

	// Solve A*x=B with complete pivoting, modifying A and B in place. Requires
	// a nonempty square nonsingular matrix of size at most 200, with matching
	// B length. Singular pivots are not checked.
	// The returned reference belongs to this solver and is replaced by Solve.
	const Vector& Solve(Matrix& A, Vector& B);
	const Vector& GetResult() const;

private:
	Vector result;
};

} // namespace circuit

#endif // SRC_CIRCUIT_UTIL_MATH_GAUSSSOLVER_H_
