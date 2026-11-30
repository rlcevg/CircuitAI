/*
 * ActionList.h
 *
 *  Created on: Jan 5, 2015
 *      Author: rlcevg
 *      Origin: Randy Gaul (http://gamedevelopment.tutsplus.com/tutorials/the-action-list-data-structure-good-for-ui-ai-animations-and-more--gamedev-9264)
 */

#ifndef SRC_CIRCUIT_UTIL_ACTIONLIST_H_
#define SRC_CIRCUIT_UTIL_ACTIONLIST_H_

#include "unit/action/IdleAction.h"

#include <deque>

namespace circuit {

class IAction;
class CCircuitAI;

// Owns an ordered sequence of actions. Adding an action calls OnStart;
// Update visits actions in order, allowing a blocking action to pause the
// remainder. Removing or clearing an action deletes it.
class CActionList {
public:
	CActionList();
	virtual ~CActionList();

	// Update active actions in order until a blocking action that is not in
	// FINISH is reached. Finished actions remain until explicitly removed.
	void Update(CCircuitAI* circuit);

	void PushFront(IAction* action);
	void PushBack(IAction* action);
	void InsertBefore(IAction* action);
	void InsertBefore(std::deque<IAction*>::iterator it, IAction* action);
	void InsertAfter(IAction* action);
	void InsertAfter(std::deque<IAction*>::iterator it, IAction* action);

	IAction* Blocker() const { return blocker; }

	bool IsEmpty() const { return actions.empty(); }
	void Clear(); // Deletes owned actions; does not invoke OnEnd.

protected:
	IAction* Begin() const { return IsEmpty() ? &idleAction : actions.front(); }
	IAction* End() const { return IsEmpty() ? &idleAction : actions.back(); }
	std::deque<IAction*>::iterator Remove(std::deque<IAction*>::iterator it);

	int startFrame;
	std::deque<IAction*> actions;  // owner
	IAction* blocker;

	static CIdleAction idleAction;
};

} // namespace circuit

#endif // SRC_CIRCUIT_UTIL_ACTIONLIST_H_
