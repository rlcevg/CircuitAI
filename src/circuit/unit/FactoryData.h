/*
 * FactoryData.h
 *
 *  Created on: Dec 8, 2015
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_UNIT_FACTORYDATA_H_
#define SRC_CIRCUIT_UNIT_FACTORYDATA_H_

#include "unit/CircuitDef.h"

#include <unordered_map>

namespace circuit {

class CCircuitAI;

// Keeps ally-team factory counts and the sequence number used when selecting
// new factory types. It does not own the returned unit definitions.
class CFactoryData final {
public:
	CFactoryData();
	~CFactoryData();

	// Pick among available and usable factory definitions, preferring fewer
	// existing factories before weighted map suitability. A valid position
	// enables local builder and terrain checks; the invalid default uses the
	// economy manager's availability check instead. isStart selects starting
	// weights. If a candidate qualifies, isReset restarts the early preference
	// for non-air factories. Returns a definition borrowed from circuit, or
	// null when no candidate qualifies.
	CCircuitDef* GetFactoryToBuild(CCircuitAI* circuit, springai::AIFloat3 position = -RgtVector,
								   bool isStart = false, bool isReset = false);
	void AddFactory(const CCircuitDef* cdef);
	void DelFactory(const CCircuitDef* cdef);

private:
	unsigned int choiceNum;
	struct SFactory {
		int count = 0;
	};
	std::unordered_map<CCircuitDef::Id, SFactory> allFactories;
};

} // namespace circuit

#endif // SRC_CIRCUIT_UNIT_FACTORYDATA_H_
