# Unit actions

[Unit definitions and instances](../README.md)

An action is a small ongoing behavior attached to one [controlled unit](../CircuitUnit.h). A [task](../../task/README.md) coordinates the job and installs the actions it needs. The unit's [action list](../../util/ActionList.h) updates actions in order. A blocking action can pause those that come after it, for example while an aircraft needs to rearm.

## Files

| Files | What they do |
| --- | --- |
| [UnitAction.h](UnitAction.h), [UnitAction.cpp](UnitAction.cpp) | Define `IUnitAction`, connect it to its owning unit through `IAction`, and expose masks for identifying action types. |
| [TravelAction.h](TravelAction.h), [TravelAction.cpp](TravelAction.cpp) | Share waypoint tracking between movement and fight actions. Accept a path and requested speed (passed to no-op `CmdWantedSpeed`), advance through the waypoints, and call the current task's `OnTravelEnd` when the action ends. |
| [MoveAction.h](MoveAction.h), [MoveAction.cpp](MoveAction.cpp) | Follow a path with move orders and queue a waypoint ahead when appropriate. Includes a branch that attempts to jump when the unit is allowed and ready. |
| [FightAction.h](FightAction.h), [FightAction.cpp](FightAction.cpp) | Follow a path with fight orders, which allow engagement along the way. Uses a 2-second update throttle (vs 1 second in `MoveAction`) and duplicates `MoveAction`'s jump and lookahead checks. |
| [AntiCapAction.h](AntiCapAction.h), [AntiCapAction.cpp](AntiCapAction.cpp) | Monitor capture progress on a stationary unit when `IUnitTask::AssignTo` or `CNilTask::AssignTo` attaches anti-capture (when configured). Order self-destruct if the estimated capture, based on the configured commander's capture speed, could finish during the countdown. |
| [CaptureAction.h](CaptureAction.h), [CaptureAction.cpp](CaptureAction.cpp) | Give eligible builders opportunistic capture behavior. Look for a suitable nearby neutral first, then consider enemy contacts using threat and target eligibility, blocking later actions (`isBlocking`) while a capture order is active. |
| [DGunAction.h](DGunAction.h), [DGunAction.cpp](DGunAction.cpp) | Use a manual-fire weapon when ready and affordable. Screen detected targets by weapon compatibility and, for low trajectories, trace the shot to check what it would hit. Block later actions after issuing manual fire. |
| [IdleAction.h](IdleAction.h), [IdleAction.cpp](IdleAction.cpp) | Provide the no-op sentinel returned by the action-list accessors when the list is empty. |
| [RearmAction.h](RearmAction.h), [RearmAction.cpp](RearmAction.cpp) | Block later actions while the weapon is unavailable and periodically send the aircraft to find a pad. Notify the task through `OnRearmStart` when installed. |
| [SupportAction.h](SupportAction.h), [SupportAction.cpp](SupportAction.cpp) | Keep an assigned supporting unit guarding its squad's leader, blocking later actions (`isBlocking`) once attached. Attack and defense tasks attach it after the unit joins the squad. [SupportTask](../../task/fighter/SupportTask.cpp) handles finding and joining the squad. |
| [WaitAction.h](WaitAction.h), [WaitAction.cpp](WaitAction.cpp) | Define an unused wait action type (`// FIXME: Unused`) with empty start, update, and end hooks. Timed manager assignments and factory queue changes live in the [shared wait task](../../task/common/WaitTask.cpp). |

For a [builder path request](../../terrain/path/README.md#following-a-builders-path-request), [`IBuilderTask::AssignTo`](../../task/builder/BuilderTask.cpp) installs `CMoveAction` by default or `CFightAction` for a builder with the `siege` attribute. `SetPath` activates the action. On an eligible update, the action calls `CalcSpeedStep` to advance through the waypoints and decide when to refresh orders. Follow `CmdMoveTo` or `CmdFightTo` to `Unit::MoveTo` or `Unit::Fight` on the generated engine wrapper. [CircuitUnit.cpp](../CircuitUnit.cpp)

If the active action has a path and issues no order, check its `WAIT`/`HALT` state, update throttle, active jumping, any preceding blocker, the no-op `CmdJumpTo` branch, and `CalcSpeedStep` (returning `-1` leaves the command queue alone). `CmdWantedSpeed` also has an empty body. When travel finishes, `OnTravelEnd` hands control back to the task.
