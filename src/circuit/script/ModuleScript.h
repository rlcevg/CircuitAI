/*
 * ModuleScript.h
 *
 *  Created on: May 13, 2020
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_SCRIPT_MODULESCRIPT_H_
#define SRC_CIRCUIT_SCRIPT_MODULESCRIPT_H_

#include "script/Script.h"
#include "module/Module.h"

#include <iostream>

class asIScriptModule;
class asIScriptFunction;

namespace circuit {

class CCircuitUnit;

// Dispatches optional unit and persistence hooks in a manager script module.
// The manager and resolved AngelScript functions are borrowed.
class IModuleScript: public IScript {
public:
	IModuleScript(CScriptManager* scr, IModule* mod);
	virtual ~IModuleScript();

protected:
	void InitModule(asIScriptModule* mod);

public:
	// Forward unit lifecycle notifications to the script when implemented.
	// usage tells the script how this manager classified the unit; it is not
	// the unit's engine definition ID.
	void UnitAdded(CCircuitUnit* unit, IModule::UseAs usage);
	void UnitRemoved(CCircuitUnit* unit, IModule::UseAs usage);
	// Forward the supplied streams to optional script persistence hooks. The
	// script must read and write its own data in a compatible order.
	void Load(std::istream& is);
	void Save(std::ostream& os) const;

protected:
	IModule* manager;
	struct SScriptInfo {
		asIScriptFunction* unitAdded = nullptr;
		asIScriptFunction* unitRemoved = nullptr;
		asIScriptFunction* load = nullptr;
		asIScriptFunction* save = nullptr;
	} mInfo;
};

} // namespace circuit

#endif // SRC_CIRCUIT_SCRIPT_MODULESCRIPT_H_
