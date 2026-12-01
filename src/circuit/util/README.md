# Shared CircuitAI utilities

[CircuitAI runtime](../README.md) · [Math and spatial utilities](math/README.md)

The AI pulls common action, state, container, and engine-access code from this folder. The `math` subfolder holds coordinate, shape, clustering, and neighborhood operations.

## Actions and shared state

| Files | What they do |
| --- | --- |
| [Action.h](Action.h), [Action.cpp](Action.cpp) | Define `IAction` states and lifecycle hooks. [UnitAction](../unit/action/UnitAction.h) builds unit-specific behavior on this interface, including the [idle action](../unit/action/IdleAction.h) sentinel used by `CActionList`. |
| [ActionList.h](ActionList.h), [ActionList.cpp](ActionList.cpp) | Own the ordered actions attached to a [CCircuitUnit](../unit/CircuitUnit.h). Insertion calls `OnStart`; each pass updates active actions and calls `OnEnd` on finishing actions. A blocking action stops the pass unless finishing. |
| [GameAttribute.h](GameAttribute.h), [GameAttribute.cpp](GameAttribute.cpp) | Hold setup, terrain, metal, and geothermal data shared among AIs in the match. Track participating AI instances, seed the random generator, notify instances on match end, and own the side, role, and attribute mask registries. |
| [MaskHandler.h](MaskHandler.h), [MaskHandler.cpp](MaskHandler.cpp) | Assign names numeric IDs and bits that combine into masks for sides, roles, and attributes. Both `GetMask(Type)` (`1 << type` on signed `int`) and reverse lookup are limited to 32-bit `int`/`unsigned int` width. |

## Containers and general helpers

| Files | What they do |
| --- | --- |
| [AvailList.h](AvailList.h) | Define `CAvailList`, a catalog of scored unit definitions with an active subset and per-builder build lists. Used by [EconomyManager](../module/EconomyManager.h) and [MilitaryManager](../module/MilitaryManager.h). |
| [Container.h](Container.h) | Provide generic lookup, insertion, and removal helpers (some vector erases swap in the last entry). Used by [QuadField](math/QuadField.cpp) and other subsystems. |
| [Data.h](Data.h) | Provide distance and container helpers, visitation marks, and user-data storage (`GridAnalyzer` and `EnergyLink` use the marks to avoid revisiting items). |
| [MultiQueue.h](MultiQueue.h), [MultiQueue.hpp](MultiQueue.hpp) | Wrap a double-ended queue with synchronized access and a blocking pop for [scheduler](../scheduler/Scheduler.h) worker jobs and completions. Has no shutdown/wake state. `PopAndProcess` unlocks before its callback; `PopAndProcessAll` keeps the lock so callbacks must not re-enter the queue; `RemoveAllIf` invalidates its deque iterator when removing the last element. |
| [Defines.h](Defines.h) | Define common vector aliases and constants for frame timing, terrain cell sizes, building facings, and threat thresholds. |
| [Utils.h](Utils.h) | Collect container deletion helpers (`free`/`free_clear`), string/number formatting and parsing, clamping, raw binary I/O, `SCOPED_TIME` helpers (`DEBUG_LOG`), and conditional debug/log header includes (`DEBUG_VIS`/`DEBUG_LOG`). |

## Engine, scripts, and diagnostics

| Files | What they do |
| --- | --- |
| [FileSystem.h](FileSystem.h) | Sanitize path components and use engine callbacks to locate and read AI data files in [SetupManager](../setup/SetupManager.cpp) and [ScriptManager](../script/ScriptManager.cpp). |
| [ExtAS.h](ExtAS.h) | Supply registration assertions used by [script bindings](../script/README.md) and define `asMETHOD2PR` (currently unused) for binding an overloaded inherited method. |
| [DebugDrawer.h](DebugDrawer.h), [DebugDrawer.cpp](DebugDrawer.cpp) | Manage engine overlay textures and SDL windows for inspecting AI data in builds with `DEBUG_VIS` enabled. |
| [Profiler.h](Profiler.h), [Profiler.cpp](Profiler.cpp) | Provide `CIRCUIT_PROFILING`-gated Tracy instrumentation, per-AI event and map-update labels, and script-callable `TracyZone*` wrappers (worker threads are named in [Scheduler.cpp](../scheduler/Scheduler.cpp)). |
