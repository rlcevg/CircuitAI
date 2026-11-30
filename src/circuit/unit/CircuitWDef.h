/*
 * CircuitWDef.h
 *
 *  Created on: Oct 27, 2019
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_UNIT_CIRCUITWDEF_H_
#define SRC_CIRCUIT_UNIT_CIRCUITWDEF_H_

#include "WeaponDef.h"

namespace circuit {

// Cached weapon definition values used by the AI. Owns the generated engine
// definition wrapper, but not the engine's underlying weapon definition.
class CWeaponDef final {
public:
	using Id = int;

//	CWeaponDef(const CWeaponDef& that) = delete;
	CWeaponDef& operator=(const CWeaponDef&) = delete;
	CWeaponDef(springai::WeaponDef* def, springai::Resource* resM, springai::Resource* resE);
	~CWeaponDef();

	// Convert a 1-based Lua weapon slot to a 0-based mount index. The only
	// caller is currently commented out in CircuitUnit.cpp.
	static Id WeaponIdFromLua(int luaId);

	springai::WeaponDef* GetDef() const { return def; }

	float GetRange() const { return range; }
	float GetAoe() const { return aoe; }
	float GetCostM() const { return costM; }
	float GetCostE() const { return costE; }
	float GetFireTime() const { return fireTime; }
	bool IsStockpile() const { return isStockpile; }
	bool IsHighTrajectory() const { return isHigh; }

private:
	springai::WeaponDef* def;  // owner

	float range;
	float aoe;
	float costM;
	float costE;
	float fireTime;
	bool isStockpile : 1;
	bool isHigh : 1;
};

} // namespace circuit

#endif // SRC_CIRCUIT_UNIT_CIRCUITWDEF_H_
