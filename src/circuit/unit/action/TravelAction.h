/*
 * TravelAction.h
 *
 *  Created on: Feb 16, 2016
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_UNIT_ACTION_TRAVELACTION_H_
#define SRC_CIRCUIT_UNIT_ACTION_TRAVELACTION_H_

#include "unit/action/UnitAction.h"
#include "terrain/path/PathInfo.h"

#include <memory>

namespace circuit {

constexpr float DUP_CMD_DIST = 512.f;

// Shared waypoint tracking for move and fight actions. squareSize is the
// path-grid cell width in world units; speed is the requested movement speed.
class ITravelAction: public IUnitAction {
public:
	ITravelAction(CCircuitUnit* owner, Type type, int squareSize, float speed = NO_SPEED_LIMIT);
	ITravelAction(CCircuitUnit* owner, Type type, const std::shared_ptr<CPathInfo>& pPath,
			int squareSize, float speed = NO_SPEED_LIMIT);
	virtual ~ITravelAction();

	virtual void OnEnd() override;

	// Replace the shared path and restart at its first waypoint. A null path is
	// allowed temporarily only when the caller puts the action into WAIT.
	void SetPath(const std::shared_ptr<CPathInfo>& pPath, float speed = NO_SPEED_LIMIT);
	const std::shared_ptr<CPathInfo>& GetPath() const { return pPath; }

	// Force move-orders
	void InvalidateLastSector() { lastSector = -1; }

protected:
	// Advance toward a closer waypoint. A nonnegative result is the final
	// waypoint index and provides stepSpeed for an order update. With -1, leave
	// the engine queue as it is, even if empty. With -2, send a final order after
	// marking the action finished. Requires a nonempty path.
	int CalcSpeedStep(CCircuitAI* circuit, float& stepSpeed);

	std::shared_ptr<CPathInfo> pPath;
	float speed;
	int pathIterator;
	int increment;
	int minSqDist;
	int lastSector;  // last issued sector index
	int lastFrame;

#ifdef DEBUG_VIS
public:
	void Log(CCircuitAI* circuit);
#endif
};

} // namespace circuit

#endif // SRC_CIRCUIT_UNIT_ACTION_TRAVELACTION_H_
