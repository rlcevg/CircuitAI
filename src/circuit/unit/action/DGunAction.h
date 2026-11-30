/*
 * DGunAction.h
 *
 *  Created on: Jul 29, 2015
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_UNIT_ACTION_DGUNACTION_H_
#define SRC_CIRCUIT_UNIT_ACTION_DGUNACTION_H_

#include "unit/action/UnitAction.h"

namespace circuit {

// Periodically look for a manual-fire target within range (in world units).
// Selecting a target blocks later actions until the next scan reevaluates the
// flag. The non-DGun fire wrappers are currently disabled, though non-plane
// units on that path can still get a move order from ManualFire.
class CDGunAction final: public IUnitAction {
public:
	CDGunAction(CCircuitUnit* owner, float range);
	virtual ~CDGunAction();

	virtual void Update(CCircuitAI* circuit) override;

private:
	float range;
	unsigned int updCount;
};

} // namespace circuit

#endif // SRC_CIRCUIT_UNIT_ACTION_DGUNACTION_H_
