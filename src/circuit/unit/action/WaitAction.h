/*
 * WaitAction.h
 *
 *  Created on: Jan 13, 2015
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_UNIT_ACTION_WAITACTION_H_
#define SRC_CIRCUIT_UNIT_ACTION_WAITACTION_H_

#include "unit/action/UnitAction.h"

namespace circuit {

// FIXME: Unused
// Placeholder action: its update and start/end hooks perform no work.
class CWaitAction final: public IUnitAction {
public:
	CWaitAction(CCircuitUnit* owner);
	virtual ~CWaitAction();

	virtual void Update(CCircuitAI* circuit) override;
	virtual void OnStart() override;
	virtual void OnEnd() override;
};

} // namespace circuit

#endif // SRC_CIRCUIT_UNIT_ACTION_WAITACTION_H_
