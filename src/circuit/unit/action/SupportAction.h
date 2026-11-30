/*
 * GuardAction.h
 *
 *  Created on: Jul 3, 2016
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_UNIT_ACTION_SUPPORTACTION_H_
#define SRC_CIRCUIT_UNIT_ACTION_SUPPORTACTION_H_

#include "unit/action/UnitAction.h"

namespace circuit {

// Order a squad support unit to guard its leader when the current command
// has an ID other than CMD_GUARD. Any current guard order is kept, even if it
// targets another unit. Poll less often for melee units and weapons with long
// reloads, and block later actions in the list.
class CSupportAction final: public IUnitAction {
public:
	CSupportAction(CCircuitUnit* owner);
	virtual ~CSupportAction();

	virtual void Update(CCircuitAI* circuit) override;

private:
	unsigned int updCount;
	bool isLowUpdate;
};

} // namespace circuit

#endif // SRC_CIRCUIT_UNIT_ACTION_SUPPORTACTION_H_
