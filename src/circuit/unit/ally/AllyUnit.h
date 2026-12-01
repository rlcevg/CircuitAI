/*
 * AllyUnit.h
 *
 *  Created on: Nov 10, 2017
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_UNIT_ALLY_ALLYUNIT_H_
#define SRC_CIRCUIT_UNIT_ALLY_ALLYUNIT_H_

#include "unit/CoreUnit.h"

namespace circuit {

class CCircuitDef;
class IUnitTask;

// A friendly unit known to the ally team. CCircuitUnit extends this for units
// controlled by this AI; units controlled by allies need not have a task.
class CAllyUnit: public ICoreUnit {
public:
	CAllyUnit(const CAllyUnit& that) = delete;
	CAllyUnit& operator=(const CAllyUnit&) = delete;
	CAllyUnit(Id unitId, springai::Unit* unit, CCircuitDef* cdef);
	virtual ~CAllyUnit();

	CCircuitDef* GetCircuitDef() const { return circuitDef; }
	IUnitTask* GetTask() const { return task; }
	// Cache the engine position for the last requested simulation frame and
	// clamp X and Z to terrain bounds. A later call for a different frame replaces
	// the value behind the returned reference.
	const springai::AIFloat3& GetPos(int frame);
	const springai::AIFloat3& GetLastPos() const { return position; }

protected:
	CCircuitDef* circuitDef;
	IUnitTask* task;  // nullptr - ally or no handler (unable to control).

	int posFrame;
	springai::AIFloat3 position;
};

} // namespace circuit

#endif // SRC_CIRCUIT_UNIT_ALLY_ALLYUNIT_H_
