# Recoil engine adapters

[CircuitAI runtime](../README.md)

These classes wrap the Spring-derived engine API CircuitAI uses with Recoil. The exported [`init` function](../../AIExport.cpp) creates the generated C++ callback wrapper. The `CCircuitAI` constructor wraps it in `COOAICallback`. [`CCircuitAI::Init`](../CircuitAI.cpp) supplies the direct `SSkirmishAICallback` function table and creates the engine, map, and unit adapters. Direct calls often let a subsystem fetch counts, IDs, or arrays without allocating a generated wrapper for each result.

| Files | Contents and connections |
| --- | --- |
| [SpringCallback.h](SpringCallback.h), [SpringCallback.cpp](SpringCallback.cpp) | Implement `COOAICallback`, which forwards general queries through the generated wrapper and uses direct callbacks for searches, presence tests, definition IDs, and command checks. Unit queries returning references reuse scratch storage. Callers own the returned unit wrappers and must delete them or transfer ownership. With cheats off, these enemy searches require line of sight. For cached radar contacts, follow [enemy observations](../unit/enemy/README.md). |
| [SpringEngine.h](SpringEngine.h), [SpringEngine.cpp](SpringEngine.cpp) | Implement `CEngine`, the adapter for the engine's major-version string. `CCircuitAI::ValidateMod` reads it to enforce the engine version floor of 105. |
| [SpringMap.h](SpringMap.h), [SpringMap.cpp](SpringMap.cpp) | Implement `CMap`, which owns the generated map wrapper and reads height, slope, sensor, and resource arrays through direct callbacks. It also forwards build placement checks, elevation, environmental values, and drawing access. [Terrain](../terrain/README.md), [visibility maps](../map/README.md), and [metal analysis](../resource/README.md) use it. |
| [SpringUnit.h](SpringUnit.h), [SpringUnit.cpp](SpringUnit.cpp) | Implement `CUnitAPI` for the current command queue length and an indexed command ID. Used by [wait](../task/common/WaitTask.cpp) and [recruitment](../task/static/RecruitTask.cpp) tasks to inspect orders already on a unit. |

To trace outgoing orders such as movement, also check the [unit wrapper](../unit/CircuitUnit.cpp) and [unit actions](../unit/action/README.md). To trace incoming events, start at [AIExport](../../AIExport.cpp) and follow the event dispatch in [CircuitAI](../CircuitAI.cpp).
