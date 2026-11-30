/*
 * Region.h
 *
 *  Created on: May 27, 2022
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_UTIL_MATH_REGION_H_
#define SRC_CIRCUIT_UTIL_MATH_REGION_H_

#include "util/Defines.h"
#include "script/RefCounter.h"

#include <vector>

namespace circuit {
	class CInitScript;
}

namespace geom {

// Axis-aligned rectangle in world X/Z coordinates. Edges are inclusive;
// top/bottom refer to Z, not altitude. The default box starts at the origin,
// so initialize it from a real point before using Add to build tight bounds.
union SBox {
	SBox(float l, float r, float t, float b) : edge{l, r, t, b} {}
	SBox() : edge{0.f, 0.f, 0.f, 0.f} {}
	struct {
		float left;
		float right;
		float top;
		float bottom;
	};
	float edge[4];

	bool ContainsPoint(const springai::AIFloat3& point) const {
		return (point.x >= left) && (point.x <= right) && (point.z >= top) && (point.z <= bottom);
	}
	void Merge(const SBox& box) {
		left   = std::min(left,   box.left);
		right  = std::max(right,  box.right);
		top    = std::min(top,    box.top);
		bottom = std::max(bottom, box.bottom);
	}
	void Add(const springai::AIFloat3& point) {
		left   = std::min(left,   point.x);
		right  = std::max(right,  point.x);
		top    = std::min(top,    point.z);
		bottom = std::max(bottom, point.z);
	}
};

// A 2D X/Z polygon represented by vertices and a triangulation. The polygon
// keeps a bounding box for quick rejection and triangle areas for sampling.
// Y is carried by vertices but is not used for containment.
class CPolygon final: public circuit::IRefCounter<CPolygon> {
public:
	friend class circuit::CInitScript;

	// Requires a nonempty simple polygon suitable for triangulation.
	CPolygon(F3Vec&& points);
	CPolygon(const SBox& b);
	virtual ~CPolygon() {}

	const F3Vec& GetVerts() const { return verts; }

	const SBox& GetBox() const { return box; }  // bounding box
	float GetArea() const { return area; }
	// Test the box first, then use an even/odd edge-crossing test. The current
	// implementation does not reliably classify points exactly on edges.
	bool ContainsPoint(const springai::AIFloat3& point) const;
	// Choose a triangle by area, then sample within it. Requires a valid,
	// nondegenerate triangulation with positive area.
	springai::AIFloat3 Random() const;
	// Both operations recalculate areas, but do not update the stored box or
	// center. ContainsPoint still uses the original box as a preliminary test.
	void Scale(float factor);
	void Extend(float value);

private:
	void CalcArea();

	SBox box;
	F3Vec verts;
	IndexVec tris;
	FloatVec areas;
	float area;
	springai::AIFloat3 center;
};

// A collection of polygons, used for start regions that can have multiple
// disjoint parts. A point belongs if any part contains it.
class CRegion final {
public:
	// Requires nonempty parts. The region releases each polygon on destruction.
	CRegion(std::vector<CPolygon*>&& polys);
	CRegion(SBox&& b);
	CRegion(const CRegion& other) = delete;
	CRegion& operator=(const CRegion& other) = delete;
	~CRegion();

	const SBox& GetBox() const { return box; }  // bounding box
	bool ContainsPoint(const springai::AIFloat3& point) const;
	// Choose a part in proportion to its area, then sample that polygon. Parts
	// are not unioned, so overlapping areas are counted more than once.
	springai::AIFloat3 Random() const;

private:
	SBox box;
	std::vector<CPolygon*> parts;
	float area;
};

} // namespace utils

#endif // SRC_CIRCUIT_UTIL_MATH_REGION_H_
