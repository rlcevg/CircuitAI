/*
 * BlockRectangle.h
 *
 *  Created on: Dec 11, 2014
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_TERRAIN_BLOCKRECTANGLE_H_
#define SRC_CIRCUIT_TERRAIN_BLOCKRECTANGLE_H_

#include "terrain/BlockMask.h"

namespace circuit {

class CBlockRectangle final: public IBlockMask {
public:
	// bsize is the reservation size and ssize the footprint size. offset shifts
	// the reservation center relative to the footprint. All use placement cells.
	// The mask covers the bounding rectangle of the footprint and reservation.
	CBlockRectangle(const int2& offset, const int2& bsize, const int2& ssize,
					SBlockingMap::StructType structType = SBlockingMap::StructType::UNKNOWN, int ignoreMask = 0);
	virtual ~CBlockRectangle();
};

} // namespace circuit

#endif // SRC_CIRCUIT_TERRAIN_BLOCKRECTANGLE_H_
