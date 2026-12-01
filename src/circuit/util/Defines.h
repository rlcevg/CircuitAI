/*
 * Defines.h
 *
 *  Created on: Sep 18, 2015
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_UTIL_DEFINES_H_
#define SRC_CIRCUIT_UTIL_DEFINES_H_

#include "Sim/Misc/GlobalConstants.h"
#include "AIFloat3.h"

#include <vector>
#include <string.h>

#ifdef DEBUG_VIS
#define DEBUG_LOG
#endif

// Common units: positions use world X/Z for the map plane and Y for height.
// SQUARE_SIZE is the engine map-square width in world units; GAME_SPEED is
// simulation frames per game second. Squared distances avoid a square root,
// but must be compared with squared ranges.
template<typename T> static inline constexpr T SQUARE(T x) { return x * x; }
// sqrt(2) ~= 1.4142f
#define SQRT_2				1.4142f
#define ISQRT_2				(1.f / SQRT_2)
#define SQRT_3_2			(1.732f / 2.f)
#define FRAMES_PER_SEC		GAME_SPEED
#define WATCHDOG_COUNT		3
#define TASK_RETRIES		20
#define DEBUG_MARK			0xBAD0C0DE
#define UNKNOWN_CATEGORY	0xFFFFFFFF
#define NO_SPEED_LIMIT		2000.0f
// 16
#define SLOPE_TILE			(SQUARE_SIZE * 2)
// 8
#define HEIGHT_TILE			SQUARE_SIZE
#define DIV0_SLACK			1e-6f

// Build-facing values rotate a building on the X/Z plane. UNIT_NO_FACING
// passes the engine's unspecified-facing sentinel, UNIT_COMMAND_BUILD_NO_FACING,
// instead of a direction.
#define UNIT_NO_FACING		-1
// z++
#define UNIT_FACING_SOUTH	0
// x++
#define UNIT_FACING_EAST	1
// z--
#define UNIT_FACING_NORTH	2
// x--
#define UNIT_FACING_WEST	3

#define EARLY_BUILD_SEC	20
#define MAX_BUILD_SEC	40
#define MAX_TRAVEL_SEC	60
#define ASSIGN_TIMEOUT	(FRAMES_PER_SEC * 300)

#define THREAT_BASE		0.f
#define THREAT_MIN		1.0f
#define DEFAULT_SLACK	(SQUARE_SIZE * 8)
#define SHIELD_MOD		1.5f

typedef std::vector<springai::AIFloat3> F3Vec;
typedef std::vector<void*> VoidVec;
typedef std::vector<float> FloatVec;
typedef std::vector<bool> BoolVec;
typedef std::vector<int> IndexVec;
typedef std::vector<int> IntVec;
typedef std::vector<short> ShortVec;

struct cmp_str {
	bool operator()(char const* a, char const* b) const {
		return strcmp(a, b) < 0;
	}
};

#endif // SRC_CIRCUIT_UTIL_DEFINES_H_
