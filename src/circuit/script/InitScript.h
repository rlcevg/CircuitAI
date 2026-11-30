/*
 * InitScript.h
 *
 *  Created on: May 13, 2020
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_SCRIPT_INITSCRIPT_H_
#define SRC_CIRCUIT_SCRIPT_INITSCRIPT_H_

#include "script/Script.h"
#include "unit/CircuitDef.h"
#include "util/MaskHandler.h"

#include "System/Threading/SpringThreading.h"

#include <string>
#include <map>

namespace springai {
	class AIFloat3;
}

class asIScriptEngine;
class asIScriptContext;
class asIScriptFunction;
class CScriptArray;
class CScriptDictionary;

namespace circuit {

class CCircuitAI;
class CCircuitUnit;

// Connects the profile's AngelScript entry points to the AI lifecycle.
// The short-lived init module supplies configuration metadata; the main
// module supplies startup, update, message and unit-event hooks.
class CInitScript final: public IScript {
public:
	struct SInitInfo {
		SInitInfo() {}
		SInitInfo(const SInitInfo& o);
		~SInitInfo();
		CCircuitDef::SArmorInfo armor;
		struct SCategoryInfo {
			SCategoryInfo() {}
			~SCategoryInfo() {}
			std::string air;
			std::string land;
			std::string water;
			std::string bad;
			std::string good;
		} category;
		CScriptArray* profile = nullptr;  // parts
	};

	CInitScript(CScriptManager* scr, CCircuitAI* circuit);
	virtual ~CInitScript();

	// Load profile/init.as and call Init::AiInit when present. Append its JSON
	// part names to outCfgParts and copy its armor mapping to outArmor; category
	// names are converted to game masks. False means the module failed to load;
	// a missing or failed AiInit does not by itself make this method return false.
	bool InitConfig(const std::string& profile,
			std::vector<std::string>& outCfgParts, CCircuitDef::SArmorInfo& outArmor);

	// Register native types and functions before the manager bindings.
	void RegisterCore();
	void RegisterMgr();
	// Load main.as, resolve the optional event hooks, and run Main::AiMain.
	// Return false if the module fails to load or AiMain is missing. Once
	// AiMain is found, this returns true even if the script fails to finish.
	bool Init() override;
	// script hooks
	void Update();
	void LuaMessage(const char* inData);
	void UnitFinished(CCircuitUnit* unit);
	void UnitDestroyed(CCircuitUnit* unit);

private:
	template <class T>
	static void RegisterIUnitTask(asIScriptEngine* engine, const char* cls);
	template <class T>
	static void RegisterIBuilderTask(asIScriptEngine* engine, const char* cls);
	template <class T>
	static void RegisterIFighterTask(asIScriptEngine* engine, const char* cls);
	static void RegisterCSuperTask(asIScriptEngine* engine);
	static void RegisterUnitTasks(asIScriptEngine* engine);

	CMaskHandler::TypeMask AddRole(const std::string& name, int actAsRole);

	void Log(const std::string& msg) const;
	void AddPoint(const springai::AIFloat3& pos, const std::string& msg) const;
	void DelPoint(const springai::AIFloat3& pos) const;
	void AddLine(const springai::AIFloat3& posA, const springai::AIFloat3& posB) const;
	void Pause(bool enable, const std::string& msg) const;
	int Dice(const CScriptArray* array) const;
	int NearestPointIdx(const springai::AIFloat3& pos, const CScriptArray* array);
	template<typename T> T Min(T l, T r) const { return std::min(l, r); }
	template<typename T> T Max(T l, T r) const { return std::max(l, r); }
	int Random(int min, int max) const { return min + rand() % (max - min + 1); }

	void SendMessage(const std::string& msg, int toTeamId = -1);
	void ReceiveMessage(const std::string& msg, int fromTeamId);

	void Run(asIScriptFunction* exec, CScriptDictionary* arg);

	CCircuitAI* circuit;
	std::string folderName;

	struct SScriptInfo {
		asIScriptFunction* unitFinished = nullptr;
		asIScriptFunction* unitDestroyed = nullptr;
		asIScriptFunction* update = nullptr;
		asIScriptFunction* luaMessage = nullptr;
		asIScriptFunction* receiveMessage = nullptr;
	} mainInfo;

	mutable spring::mutex mtx;
	std::map<asIScriptContext*, CScriptDictionary*> takenContexts;
};

} // namespace circuit

#endif // SRC_CIRCUIT_SCRIPT_INITSCRIPT_H_
