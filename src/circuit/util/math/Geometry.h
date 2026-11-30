/*
 * Geometry.h
 *
 *  Created on: May 13, 2020
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_UTIL_MATH_GEOMETRY_H_
#define SRC_CIRCUIT_UTIL_MATH_GEOMETRY_H_

#include "../Defines.h"

namespace geom {

// Compare X and Z separately within slack world units; Y is ignored. This is
// a square tolerance, not a radial distance check.
static inline bool is_equal_pos(const springai::AIFloat3& posA, const springai::AIFloat3& posB, const float slack = SQUARE_SIZE * 2)
{
	return (std::fabs(posA.x - posB.x) <= slack) && (std::fabs(posA.z - posB.z) <= slack);
}

// Uniform independent X/Z offsets in [-range/2, range/2], not a disk.
static inline springai::AIFloat3 get_near_pos(const springai::AIFloat3& pos, float range)
{
	const springai::AIFloat3 offset((float)rand() / RAND_MAX - 0.5f, 0.f, (float)rand() / RAND_MAX - 0.5f);
	return pos + offset * range;
}

// Random angle on the circle of exactly radius, rather than inside the disk.
static inline springai::AIFloat3 get_radial_pos(const springai::AIFloat3& pos, float radius)
{
	const float angle = (float)rand() / RAND_MAX * 2 * M_PI;
	springai::AIFloat3 offset(std::cos(angle), 0.f, std::sin(angle));
	return pos + offset * radius;
}

// CircuitAI uses -RgtVector as a missing-position sentinel. This only checks
// its X component; it does not check map bounds, elevation, or finiteness.
static inline bool is_valid(const springai::AIFloat3& pos)
{
	return pos.x != -RgtVector.x;
}

static inline bool is_in_map(const springai::AIFloat3& pos) {  // for assert
	return (pos.x >= 0) && (pos.z >= 0) && (pos.x <= springai::AIFloat3::maxxpos) && (pos.z <= springai::AIFloat3::maxzpos);
}

static inline bool is_in_range(const springai::AIFloat3& posA, const springai::AIFloat3& posB, float range) {
	return posA.SqDistance2D(posB) <= SQUARE(range);
}

/*
 * nanoflann
 */
template <class Derived>
struct SPointAdaptor {
	const Derived& pts;
	SPointAdaptor(const Derived& v) : pts(v) {}
	/*
	 * KDTree adapter interface
	 */
	// Must return the number of data points
	inline size_t kdtree_get_point_count() const { return pts.size(); }
	// Returns the dim'th component of the idx'th point in the class:
		// Since this is inlined and the "dim" argument is typically an immediate value, the
		//  "if/else's" are actually solved at compile time.
	inline float kdtree_get_pt(const size_t idx, const size_t dim) const {
		return (dim == 0) ? pts[idx].position.x : pts[idx].position.z;
	}
	// Optional bounding-box computation: return false to default to a standard bbox computation loop.
		//   Return true if the BBOX was already computed by the class and returned in "bb" so it can be avoided to redo it again.
		//   Look at bb.size() to find out the expected dimensionality (e.g. 2 or 3 for point clouds)
	template <class BBOX>
	bool kdtree_get_bbox(BBOX& /* bb */) const { return false; }
};

} // namespace utils

#endif // SRC_CIRCUIT_UTIL_MATH_GEOMETRY_H_
