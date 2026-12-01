/*
 * SpringUnit.h
 *
 *  Created on: Jul 20, 2026
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_SPRING_SPRINGUNIT_H_
#define SRC_CIRCUIT_SPRING_SPRINGUNIT_H_

struct SSkirmishAICallback;

namespace circuit {

// Non-owning direct callback access to a unit's current command queue.
class CUnitAPI final {
public:
	CUnitAPI(const struct SSkirmishAICallback* clb, int sAIId);
	~CUnitAPI();

	// Zero means an empty or unavailable queue.
	int GetCMDQueueSize(int unitId);
	// commandIdx is a queue index (zero is the front). A zero result can mean
	// CMD_STOP, an unavailable queue, or an invalid index.
	int GetCMD(int unitId, int commandIdx = 0);

private:
	const struct SSkirmishAICallback* sAICallback;
	int skirmishAIId;
};

} /* namespace circuit */

#endif /* SRC_CIRCUIT_SPRING_SPRINGUNIT_H_ */
