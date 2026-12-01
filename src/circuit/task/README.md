# Unit tasks

[CircuitAI runtime](../README.md)

A task is a job that a manager assigns to one or more units. It starts work for each assigned unit, updates the job over time, and responds when a unit takes damage, becomes idle, or is destroyed. A task can issue an engine order directly or attach [unit actions](../unit/action/README.md) that run between task updates, such as following a path or rearming.

## Task families

| Directory | Jobs it contains |
| --- | --- |
| [builder](builder/README.md) | Work for mobile builders, including construction, repair, reclaim, and resurrection. |
| [common](common/README.md) | Shared code for patrol, reclaim, repair, and waiting, plus the base for radar and sonar construction. |
| [fighter](fighter/README.md) | Mobile combat jobs, scouting, escorts, and squad coordination. |
| [static](static/README.md) | Production and service work for factories and stationary assistants, plus targeting for stationary superweapons. |

## Files

| Files | What they do |
| --- | --- |
| [UnitTask.h](UnitTask.h), [UnitTask.cpp](UnitTask.cpp) | Define the `IUnitTask` lifecycle, priorities, assigned units, event hooks, timeouts, and common save/load fields. The base reassignment cleanup drops the unit's path query, clears its actions, and returns it to the idle pool. |
| [NilTask.h](NilTask.h), [NilTask.cpp](NilTask.cpp) | Provide the placeholder for units without active AI work, such as units still under construction. Can attach capture protection to a stationary unit when configured. |
| [IdleTask.h](IdleTask.h), [IdleTask.cpp](IdleTask.cpp) | Keep the manager's unassigned units and ask for new work in batches, at least 20 simulation frames after a unit's last task change. A damaged idle unit can retreat or self-destruct below its self-destruct HP threshold. |
| [PlayerTask.h](PlayerTask.h), [PlayerTask.cpp](PlayerTask.cpp) | Mark units under player control. Its start and update handlers are empty, and the main action loop skips these units. |
| [RetreatTask.h](RetreatTask.h), [RetreatTask.cpp](RetreatTask.cpp) | Route units toward a repairer, a refuge near a factory, or the base. Request mobile repairs for eligible non-flying units and send idle aircraft to find a pad. Return units to the idle pool after recovery. |

## How work moves through the code

The [builder](../module/BuilderManager.cpp), [factory](../module/FactoryManager.cpp), and [military](../module/MilitaryManager.cpp) managers create and select jobs. A manager's scheduled [idle update](IdleTask.cpp) asks for work through `MakeTask`. The [script adapter](../script/TaskModuleScript.cpp) calls the profile's `AiMakeTask` hook, or `DefaultMakeTask` when there is no hook. If a task is selected, the manager attaches it with `AssignTo`, and the idle update calls its `Start` method. A selection can also leave the unit idle for another pass. When a caller supplies a specific task to `AssignTask(unit, task)`, the manager removes the previous assignment, attaches the new task, and starts it immediately.

To trace a job, use the manager's `Enqueue` overload to identify its class, then read the task's `AssignTo`, `Start`, and `Update`. The [task module](../module/TaskModule.cpp) updates jobs in batches and checks their timeouts in simulation frames. The standard stop path calls `Finish` or `Cancel`, clears outstanding path queries, and returns any remaining assignees to the idle pool. [CircuitAI.cpp](../CircuitAI.cpp) dispatches engine events and advances unit actions. Movement and rearm actions notify the task through `OnTravelEnd` and `OnRearmStart`.
