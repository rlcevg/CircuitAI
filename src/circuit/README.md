# CircuitAI runtime

[Source guide](../README.md)

`CCircuitAI` represents one AI instance on one engine team. It receives the engine's events, owns that instance's units and behavior managers, and accesses map and enemy state that allied CircuitAI instances can share. Here **manager** means a subsystem that tracks state and chooses work, **task** means a job assigned to one or more units, and **action** means a behavior a unit can advance as the match runs, such as following a path.

## Files

| File | Contents and connections |
| --- | --- |
| [CircuitAI.h](CircuitAI.h) | Declares event dispatch, instance identity, unit and enemy registries, manager access, unit and weapon definition caches, and interfaces to the engine. It also exposes the ally-team connection and the current simulation frame. |
| [CircuitAI.cpp](CircuitAI.cpp) | Implements event handling, profile and manager initialization, match updates, teardown, and save/load dispatch. It translates engine event payloads into unit or enemy records, forwards unit events to managers, and advances unit actions in batches. |

## Follow a match

1. The engine enters through [AIExport](../AIExport.cpp). On `EVENT_INIT`, `CCircuitAI::Init` sets up engine adapters, the scheduler, and `CSetupManager`, loads the profile's `init.as`, builds weapon and unit definitions, and opens [profile JSON configuration](setup/README.md).
2. The AI joins its [ally-team state](unit/ally/README.md) to share `mapManager` (`CThreatMap` and `CInfluenceMap`), enemy tracking, metal and energy managers, `CEnergyGrid`, `CDefenceData`, and pathfinding. It registers the remaining managers with the script engine, runs `Main::AiMain`, initializes threat ranges, and resolves manager hooks. All module unit-event handlers (creation, completion, idle, damage, destruction, transfer) and save/load visit the military, builder, factory, and economy managers in that order. Economy runs last because it can rely on an earlier manager having been assigned to the unit.
3. `CCircuitAI::Update` records the simulation frame, handles deferred removals, and lets the ally-team authority refresh shared state. It processes scheduled jobs, calls the profile's periodic update hook when due, and advances a batch of unit actions. Unit and enemy events also enter directly through `eventHandler` (`HandleGameEvent` during normal play).

To trace an idle notification from Recoil, follow `CCircuitAI::UnitIdle` to the builder handler and `OnUnitIdle` on the unit's current task. To trace how an unassigned builder receives its next job, follow `UpdateIdle` in [TaskModule.cpp](module/TaskModule.cpp) to `CIdleTask::Update` in [IdleTask.cpp](task/IdleTask.cpp) and [how work moves through the code](task/README.md#how-work-moves-through-the-code), then continue to the [builder task guide](task/builder/README.md#following-a-build). The [dev builder hook](../../data/script/dev/manager/builder.as) calls the native default.

## Folders

| Folder | Responsibility |
| --- | --- |
| [map](map/README.md) | Visibility, threat, influence, and terrain grid analysis. |
| [module](module/README.md) | Economy, builder, factory, and military decisions, plus shared manager and task lifecycle code. |
| [resource](resource/README.md) | Metal spots and clusters, energy-grid planning, and allied resource-site bookkeeping. |
| [scheduler](scheduler/README.md) | Frame-based jobs, background workers, and game-thread completions. |
| [script](script/README.md) | AngelScript loading, C++ API registration, and callbacks into profile scripts. |
| [setup](setup/README.md) | Match setup, profile configuration, commander and base state, and candidate defence locations. |
| [spring](spring/README.md) | Local adapters to Recoil's engine callbacks and generated C++ interfaces. |
| [task](task/README.md) | Jobs assigned to units, including construction, combat, and factory or support work. |
| [terrain](terrain/README.md) | Terrain analysis, movement areas, building placement, and path queries. |
| [unit](unit/README.md) | Unit and weapon definitions, live unit wrappers, allied and enemy state, and per-unit actions. |
| [util](util/README.md) | Shared containers, action and queue infrastructure, profiling, debug tools, and geometry. |
