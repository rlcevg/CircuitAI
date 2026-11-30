# AngelScript integration

[CircuitAI runtime](../README.md)

This folder is the native bridge between C++ and the AI's [AngelScript profiles](../../../data/script). A binding exposes a C++ type, method, or property to script code. A hook is a named script function C++ looks up and calls. To see which hooks a profile supports, check both the binding or hook in this folder and its implementation in the profile.

## From profile to running AI

1. `CScriptManager` creates an AngelScript engine and registers its add-ons. `CSetupManager` and `CSetupScript` are created and partially registered before `init.as` runs so `Init::AiInit` (if present) can read mod options, set harmful water, and return target categories, armor data, and JSON config parts.
2. [`CCircuitAI`](../CircuitAI.cpp) builds definitions, opens [configuration](../setup/README.md), creates the remaining native managers, and registers their script APIs. `CInitScript` loads `main.as` and invokes the required `Main::AiMain` entry point. Threat ranges are initialized afterward so script changes take effect, and manager adapters resolve optional hooks from `main.as`. The bundled dev profile includes its manager scripts from `main.as`.
3. At runtime, native adapters prepare a script context for each call; see [how work moves through the code](../task/README.md#how-work-moves-through-the-code) for `AiMakeTask` dispatch and fallback. A failed script execution yields no task for that call.

Follow the checked-in [dev initializer](../../../data/script/dev/init.as) and [dev main script](../../../data/script/dev/main.as) for concrete examples. The [profile guide](../../../doc/Profile.md) describes the installed profile layout.

## Files

| Files | Contents and connections |
| --- | --- |
| [ScriptManager.h](ScriptManager.h), [ScriptManager.cpp](ScriptManager.cpp) | Own the AngelScript engine, add-on and global `tracy` (`CProfiler`) registration, context access, error logging (`asEP_COMPILER_WARNINGS = 2` treats warnings as errors), and optional just-in-time compilation. `Load` uses `CScriptBuilder` to compile a named module. With `game_config` enabled, it looks for the entry file in the game and falls back to the AI's copy if the game file is missing. `GetFunc` resolves exact script declarations. |
| [Script.h](Script.h), [Script.cpp](Script.cpp) | Define and construct `IScript`, the common adapter base with an `Init` contract and a borrowed script manager. |
| [InitScript.h](InitScript.h), [InitScript.cpp](InitScript.cpp) | Define profile initialization data and register the core unit, task, utility, and manager interfaces. Load `init.as` and `main.as` and dispatch main-profile events such as periodic updates, unit completion and destruction, Lua messages, and messages between AI teams. |
| [SetupScript.h](SetupScript.h), [SetupScript.cpp](SetupScript.cpp) | Expose `aiSetupMgr` to scripts and convert parsed mod options into a cached AngelScript dictionary. Also register the script setter for harmful water. |
| [ModuleScript.h](ModuleScript.h), [ModuleScript.cpp](ModuleScript.cpp) | Resolve and dispatch the common manager hooks for unit role changes and script save/load. The C++ [module base](../module/Module.cpp) calls this adapter. |
| [TaskModuleScript.h](TaskModuleScript.h), [TaskModuleScript.cpp](TaskModuleScript.cpp) | Extend the manager adapter with task selection, addition, and removal hooks. Pass the completion flag to `AiTaskRemoved` and route absent `AiMakeTask` hooks to native selection. |
| [BuilderScript.h](BuilderScript.h), [BuilderScript.cpp](BuilderScript.cpp) | Bind the builder manager and its task descriptors. Dispatch `Builder::AiTaskAssigned` after explicit assignment or an idle task selection attempt, even if the builder remains idle. See the [dev builder script](../../../data/script/dev/manager/builder.as). |
| [EconomyScript.h](EconomyScript.h), [EconomyScript.cpp](EconomyScript.cpp) | Bind the economy manager and resource snapshots. Run `Economy::AiUpdateEconomy` from the native economy update and inherit the common unit and persistence hooks. See the [dev economy script](../../../data/script/dev/manager/economy.as). |
| [FactoryScript.h](FactoryScript.h), [FactoryScript.cpp](FactoryScript.cpp) | Add factory selection, switching, and production preference bindings. Dispatch factory-specific switch and choice hooks from the `Factory` namespace. See the [dev factory script](../../../data/script/dev/manager/factory.as). |
| [MilitaryScript.h](MilitaryScript.h), [MilitaryScript.cpp](MilitaryScript.cpp) | Bind military tasks, defence operations, and role response data and dispatch `Military::AiMakeDefence`. See the [dev military script](../../../data/script/dev/manager/military.as). |
| [RefCounter.h](RefCounter.h) | Implements the atomic reference counter and AngelScript registration of `AddRef` and `Release` for native objects such as tasks. |

When tracking a script-visible name, look for direct calls such as `RegisterObjectMethod`, `RegisterObjectProperty`, and `RegisterGlobalFunction`. When tracking a callback, search for the full declaration passed to `GetFunc`. See [AngelScript](../../lib/angelscript/README.md) for the runtime and add-ons; the bundled `asbind20` templates in [vendored libraries](../../lib/README.md) are currently commented out and unused.
