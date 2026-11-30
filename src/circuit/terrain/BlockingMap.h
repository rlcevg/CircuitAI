/*
 * BlockingMap.h
 *
 *  Created on: Dec 13, 2014
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_TERRAIN_BLOCKINGMAP_H_
#define SRC_CIRCUIT_TERRAIN_BLOCKINGMAP_H_

#include "System/type2.h"

#include <vector>
#include <map>
#include <string>

#define GRID_RATIO_ALLY		8
#define GRID_RATIO_LOW		8
#define STRUCT_BIT(bits)	static_cast<SBlockingMap::SM>(SBlockingMap::StructMask::bits)

namespace circuit {

// Placement bookkeeping, separate from the engine's exact build test.
// The fine grid records structure footprints and reserved surrounding cells;
// coarser grids speed up large searches and track allied/own building zones.
// X/Z parameters here are grid-cell coordinates, not world coordinates.
struct SBlockingMap {
	enum class StructType: unsigned short {
		FACTORY = 0, MEX, GEO, PYLON, CONVERT, ENGY_LOW, ENGY_MID, ENGY_HIGH, DEF_LOW, DEF_MID, DEF_HIGH, SPECIAL, NANO, TERRA, UNKNOWN, _SIZE_
	};
	enum class StructMask: unsigned short {NONE = 0x0000, ALL = 0xFFFF,
		FACTORY = 0x0001,      MEX = 0x0002,      GEO = 0x0004,     PYLON = 0x0008,
		CONVERT = 0x0010, ENGY_LOW = 0x0020, ENGY_MID = 0x0040, ENGY_HIGH = 0x0080,
		DEF_LOW = 0x0100,  DEF_MID = 0x0200, DEF_HIGH = 0x0400,   SPECIAL = 0x0800,
		   NANO = 0x1000,    TERRA = 0x2000,  UNKNOWN = 0x4000};
	using ST = std::underlying_type<StructType>::type;
	using SM = std::underlying_type<StructMask>::type;
	using StructTypes = std::map<std::string, StructType>;
	using StructMasks = std::map<std::string, StructMask>;

	static inline StructTypes& GetStructTypes() { return structTypes; }
	static inline StructMasks& GetStructMasks() { return structMasks; }

	// For a proposed reservation, test its type against the existing cell's
	// mask of types to keep out.
	inline bool IsStructed(int x, int z, StructMask structMask) const;
	// For a proposed footprint, test the existing reservations against the
	// proposed structure's mask. Any existing footprint also blocks placement.
	inline bool IsBlocked(int x, int z, SM notIgnoreMask) const;
	// The coarse grid tests only the mask of aggregated blocker types.
	inline bool IsBlockedLow(int xLow, int zLow, SM notIgnoreMask) const;
	inline bool IsStruct(int x, int z) const;  // Is blocked by any struct
	// MarkBlocker is used for long-lived marked cells. Add/DelBlocker adjust
	// per-type counts for overlapping reservations; Add/DelStruct mark the
	// actual footprint. Add and Del operations must be paired for each type.
	inline void MarkBlocker(int x, int z, StructType structType, SM notIgnoreMask);
	inline void AddBlocker(int x, int z, StructType structType);
	inline void DelBlocker(int x, int z, StructType structType);
	inline void AddStruct(int x, int z, StructType structType, SM notIgnoreMask);
	inline void DelStruct(int x, int z, StructType structType, SM notIgnoreMask);

	// An allied zone is exclusive only where this AI has no own-zone overlap.
	inline bool IsZoneAlly(int xAlly, int zAlly) const;
	inline void AddZoneAlly(int xAlly, int zAlly);
	inline void DelZoneAlly(int xAlly, int zAlly);
	inline void AddZoneOwn(int xAlly, int zAlly);
	inline void DelZoneOwn(int xAlly, int zAlly);

	// Bound clips the lower corner at zero and the exclusive upper corner at
	// the grid size. IsInBounds(r1, r2) checks r1 >= 0 and r2 < size on both
	// axes. Supply corners in order. Use the X/Z overload to check one cell.
	inline bool IsInBounds(const int2& r1, const int2& r2) const;
	inline bool IsInBounds(int x, int z) const;
	inline bool IsInBoundsLow(int x, int z) const;
	inline void Bound(int2& r1, int2& r2);
	inline void BoundAlly(int2& r1, int2& r2);

	static inline StructMask GetStructMask(StructType structType);

	static StructTypes structTypes;
	static StructMasks structMasks;

	// blockerMask says which reservation types overlap the cell; counts keep
	// a bit set until the last matching reservation is removed. structMask
	// identifies an actual structure. notIgnoreMask records which proposed
	// reservation types the cell rejects. A persistent marker can set it too.
	struct SBlockCell {
		SM blockerMask;
		SM notIgnoreMask;  // = ~ignoreMask
		StructMask structMask;
		unsigned short blockerCounts[static_cast<ST>(StructType::_SIZE_)];
	};
	std::vector<SBlockCell> grid;  // granularity Map::GetWidth / 2,  Map::GetHeight / 2
	int columns;
	int rows;

	// Each coarse cell summarizes an 8x8 block of fine cells. Its bit mask is
	// an approximate occupancy test using a threshold, not an exact footprint.
	struct SBlockCellLow {
		SM blockerMask;
		unsigned short blockerCounts[static_cast<ST>(StructType::_SIZE_)];
	};
	// TODO: Replace with QuadTree
	std::vector<SBlockCellLow> gridLow;  // granularity Map::GetWidth / 16, Map::GetHeight / 16
	int columnsLow;
	int rowsLow;

	struct SBlockCellAlly {
		unsigned short allyCount;
		unsigned short ownCount;
	};
	std::vector<SBlockCellAlly> gridAlly;  // granularity Map::GetWidth / 16, Map::GetHeight / 16
	int columnsAlly;
	int rowsAlly;
};

} // namespace circuit

#include "terrain/BlockingMap.hpp"

#endif // SRC_CIRCUIT_TERRAIN_BLOCKINGMAP_H_
