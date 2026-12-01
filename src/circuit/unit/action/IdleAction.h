/*
 * IdleAction.h
 *
 *  Created on: Jul 30, 2015
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_UNIT_ACTION_IDLEACTION_H_
#define SRC_CIRCUIT_UNIT_ACTION_IDLEACTION_H_

#include "unit/action/UnitAction.h"

namespace circuit {

// Sentinel used by the action list when it has no actions; it issues no order.
class CIdleAction final: public IUnitAction {
public:
	CIdleAction(CCircuitUnit* owner);
	virtual ~CIdleAction();

	virtual void Update(CCircuitAI* circuit) override;
};

} // namespace circuit

#endif // SRC_CIRCUIT_UNIT_ACTION_IDLEACTION_H_
