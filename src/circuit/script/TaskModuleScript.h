/*
 * TaskModuleScript.h
 *
 *  Created on: Jan 2, 2021
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_SCRIPT_TASKMODULESCRIPT_H_
#define SRC_CIRCUIT_SCRIPT_TASKMODULESCRIPT_H_

#include "script/ModuleScript.h"

class asIScriptModule;
class asIScriptFunction;

namespace circuit {

class ITaskModule;
class IUnitTask;
class CCircuitUnit;

// Bridges native task managers and their optional AngelScript callbacks.
// Managers call MakeTask when a unit needs work, then notify scripts when
// tasks are added or removed. The manager and task pointers are borrowed.
class ITaskModuleScript: public IModuleScript {
public:
	ITaskModuleScript(CScriptManager* scr, ITaskModule* mod);
	virtual ~ITaskModuleScript();

protected:
	void InitModule(asIScriptModule* mod);

public:
	// Use the native default when no script hook exists. A script execution
	// failure returns nullptr; a successful hook may also return no task.
	IUnitTask* MakeTask(CCircuitUnit* unit);
	void TaskAdded(IUnitTask* task);
	void TaskRemoved(IUnitTask* task, bool done);  // done distinguishes completion from cancellation.

protected:
	struct SScriptInfo {
		asIScriptFunction* makeTask = nullptr;
		asIScriptFunction* taskAdded = nullptr;
		asIScriptFunction* taskRemoved = nullptr;
	} umInfo;
};

} // namespace circuit

#endif // SRC_CIRCUIT_SCRIPT_TASKMODULESCRIPT_H_
