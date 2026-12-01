/*
 * BlockCircle.h
 *
 *  Created on: Dec 11, 2014
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_TERRAIN_BLOCKCIRCLE_H_
#define SRC_CIRCUIT_TERRAIN_BLOCKCIRCLE_H_

#include "terrain/BlockMask.h"

namespace circuit {

class CBlockCircle final: public IBlockMask {
public:
	// radius is the reservation radius and ssize is the footprint size. offset
	// shifts the reservation center relative to the footprint. All use placement cells.
	CBlockCircle(const int2& offset, int radius, const int2& ssize,
				 SBlockingMap::StructType structType = SBlockingMap::StructType::UNKNOWN, int ignoreMask = 0);
	virtual ~CBlockCircle();
};

} // namespace circuit

#endif // SRC_CIRCUIT_TERRAIN_BLOCKCIRCLE_H_
