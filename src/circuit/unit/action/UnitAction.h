/*
 * UnitAction.h
 *
 *  Created on: Jan 12, 2015
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_UNIT_ACTION_UNITACTION_H_
#define SRC_CIRCUIT_UNIT_ACTION_UNITACTION_H_

#include "util/Action.h"

#include <type_traits>

namespace circuit {

class CCircuitUnit;

// An ongoing behavior attached to one unit, such as moving or rearming.
// A task can install several actions. The list updates active actions in
// order. A blocking action stops the pass unless it is finishing.
class IUnitAction: public IAction {
public:
	enum class Type: int {IDLE, MOVE, PRE_BUILD, BUILD,
		ATTACK, FIGHT, PATROL, RECLAIM,
		TERRAFORM, WAIT, DGUN, CAPTURE,
		SUPPORT, JUMP, ANTI_CAP, REARM, _SIZE_};
	enum Mask: int {IDLE      = 0x0001, MOVE  = 0x0002, PRE_BUILD = 0x0004, BUILD   = 0x0008,
					ATTACK    = 0x0010, FIGHT = 0x0020, PATROL    = 0x0040, RECLAIM = 0x0080,
					TERRAFORM = 0x0100, WAIT  = 0x0200, DGUN      = 0x0400, CAPTURE = 0x0800,
					SUPPORT   = 0x1000, JUMP  = 0x2000, ANTI_CAP  = 0x4000, REARM   = 0x8000};
	using T = std::underlying_type<Type>::type;
	using M = std::underlying_type<Mask>::type;

	static Mask GetMask(Type type) { return static_cast<Mask>(1 << static_cast<T>(type)); }

protected:
	IUnitAction(CCircuitUnit* owner, Type type);
public:
	virtual ~IUnitAction();

	bool IsAny(M value)     const { return (mask & value) != 0; }
	bool IsEqual(M value)   const { return mask == value; }
	bool IsContain(M value) const { return (mask & value) == value; }

protected:
	M mask;
};

} // namespace circuit

#endif // SRC_CIRCUIT_UNIT_ACTION_UNITACTION_H_
