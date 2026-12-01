/*
 * BlockMask.h
 *
 *  Created on: Dec 11, 2014
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_TERRAIN_BLOCKMASK_H_
#define SRC_CIRCUIT_TERRAIN_BLOCKMASK_H_

#include "terrain/BlockingMap.h"

#include "System/type2.h"

#include <vector>

namespace circuit {

// Stores one south-facing placement mask. The directional accessors rotate
// coordinates into that mask; callers must pass coordinates within the
// appropriately rotated dimensions.
class IBlockMask {
public:
	enum class BlockType: char {OPEN = 0, BLOCK, STRUCT};

	virtual ~IBlockMask();

	int GetXSize();
	int GetZSize();
	const int2& GetStructOffset(int facing);

	inline BlockType GetTypeSouth(int x, int z);
	inline BlockType GetTypeEast(int x, int z);
	inline BlockType GetTypeNorth(int x, int z);
	inline BlockType GetTypeWest(int x, int z);
	inline int GetIgnoreMask();
	inline SBlockingMap::StructType GetStructType();

protected:
	IBlockMask(SBlockingMap::StructType structType, int ignoreMask);
	struct BlockRects {
		int2 b1, b2;  // b - blocker rect
		int2 s1, s2;  // s - structure rect
	};
	// offset uses south-facing coordinates. Without a placement size override,
	// unit footprints default to GetXSize() / 2 by GetZSize() / 2 placement cells.
	BlockRects Init(const int2& offset, const int2& bsize, const int2& ssize);

	// TODO: South, East, North, West masks for performance?
	std::vector<BlockType> mask;  // South - default facing
	int xsize;  // X extent of the bounding rectangle for footprint and reservation.
	int zsize;  // Z extent of that rectangle in the south-facing mask.
	int2 offsetSouth;  // structure's corner offset within mask
	int2 offsetEast;
	int2 offsetNorth;
	int2 offsetWest;
	SBlockingMap::StructType structType;
	int ignoreMask;
};

inline IBlockMask::BlockType IBlockMask::GetTypeSouth(int x, int z)
{
	return mask[z * xsize + x];
}

inline IBlockMask::BlockType IBlockMask::GetTypeEast(int x, int z)
{
//	return GetTypeSouth(xsize - 1 - z, x);
	return mask[(x + 1) * xsize - 1 - z];
}

inline IBlockMask::BlockType IBlockMask::GetTypeNorth(int x, int z)
{
//	return GetTypeSouth(xsize - 1 - x, zsize - 1 - z);
	return mask[(zsize - z) * xsize - 1 - x];
}

inline IBlockMask::BlockType IBlockMask::GetTypeWest(int x, int z)
{
//	return GetTypeSouth(z, zsize - 1 - x);
	return mask[(zsize - 1 - x) * xsize + z];
}

inline int IBlockMask::GetIgnoreMask()
{
	return ignoreMask;
}

inline SBlockingMap::StructType IBlockMask::GetStructType()
{
	return structType;
}

} // namespace circuit

#endif // SRC_CIRCUIT_TERRAIN_BLOCKMASK_H_
