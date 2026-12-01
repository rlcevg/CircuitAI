/*
 * AntiCapAction.h
 *
 *  Created on: Mar 5, 2021
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_UNIT_ACTION_ANTICAPACTION_H_
#define SRC_CIRCUIT_UNIT_ACTION_ANTICAPACTION_H_

#include "unit/action/UnitAction.h"

namespace circuit {

// When capture is underway, estimate whether a commander-rate capture could
// finish before this unit's self-destruct countdown and toggle self-destruct
// if the estimate crosses that threshold.
class CAntiCapAction final: public IUnitAction {
public:
	CAntiCapAction(CCircuitUnit* owner);
	virtual ~CAntiCapAction();

	virtual void Update(CCircuitAI* circuit) override;
};

} // namespace circuit

#endif // SRC_CIRCUIT_UNIT_ACTION_ANTICAPACTION_H_
