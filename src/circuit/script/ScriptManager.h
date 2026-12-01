/*
 * ScriptManager.h
 *
 *  Created on: Apr 3, 2019
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_SETUP_SCRIPTMANAGER_H_
#define SRC_CIRCUIT_SETUP_SCRIPTMANAGER_H_

#include "System/Threading/SpringThreading.h"

#include <vector>
#include <string>

class asIScriptEngine;
class asIScriptModule;
class asIScriptFunction;
class asIScriptContext;
class asITypeInfo;
class asSMessageInfo;
class asIJITCompiler;

namespace circuit {

class CCircuitAI;
#ifdef DEBUG_VIS
class IScript;
#endif

// Owns the AngelScript engine for one AI instance, loads named script
// modules, and supplies execution contexts used to call script functions.
// A context is the engine's state for one call, including arguments/results.
class CScriptManager final {
public:
	static std::string initName;
	static std::string mainName;
	struct STypeInfoCache {
		asITypeInfo* unitArray;
		asITypeInfo* idArray;
		asITypeInfo* floatArray;
		asITypeInfo* vec3Array;
	} typeInfoCache;

	CScriptManager(CCircuitAI* circuit);
	~CScriptManager();

private:
	void Init();
	void Release();
public:
	// Create and compile module modname from filename in the profile subdir.
	// When enabled and available, game-provided scripts take precedence over
	// AI-installed scripts. Returns false on lookup or compilation failure.
	bool Load(const char* modname, const std::string& subdir, const std::string& filename);
	asIScriptEngine* GetEngine() const { return engine; }
	// Look up the exact AngelScript declaration in mod. The returned function
	// belongs to the module; nullptr means the declaration was not found.
	asIScriptFunction* GetFunc(asIScriptModule* mod, const char* decl);
	// RequestContext obtains a context; PrepareContext also selects func.
	// ReturnContext returns it to the engine's pool for reuse, while
	// ReleaseContext releases it instead. Do not use a context after either.
	asIScriptContext* RequestContext();  // thread
	asIScriptContext* PrepareContext(asIScriptFunction* func);
	void ReturnContext(asIScriptContext* ctx);
	void ReleaseContext(asIScriptContext* ctx);
	// Execute a prepared context. False includes script exceptions and other
	// results that did not finish; the caller still must return or release ctx.
	bool Exec(asIScriptContext* ctx);

private:
	void RegisterTracyProfiler();

	CCircuitAI* circuit;
	asIScriptEngine* engine;
	// Our pool of script contexts. This is used to avoid allocating
	// the context objects all the time. The context objects are quite
	// heavy weight and should be shared between function calls.
	std::vector<asIScriptContext*> contexts;
	asIJITCompiler* jit;
	spring::mutex mtx;

	static asIScriptContext* ProvideContext(asIScriptEngine*, void*);
	static void StoreContext(asIScriptEngine*, asIScriptContext*, void*);

	void MessageCallback(const asSMessageInfo *msg, void *param);

#ifdef DEBUG_VIS
public:
	void AddScript(IScript* scr) { scripts.push_back(scr); }
	void Reload();

private:
	std::vector<IScript*> scripts;
#endif
};

} // namespace circuit

#endif // SRC_CIRCUIT_SETUP_SCRIPTMANAGER_H_
