# Friendly units and the ally team

[Unit definitions and instances](../README.md)

`CAllyUnit` describes an individual friendly unit. `CAllyTeam` owns shared services and observations for CircuitAI instances on the same allied side. One instance serves as the authority whose callbacks drive shared updates, and authority can transfer when that instance is released.

## Files

| Files | What they do |
| --- | --- |
| [AllyUnit.h](AllyUnit.h), [AllyUnit.cpp](AllyUnit.cpp) | Extend the common unit wrapper with a unit definition, `IUnitTask* task` pointer, and a position cached per simulation frame (clamped to map bounds). The derived `CCircuitUnit` adds task state and order control for units this AI controls. |
| [AllyTeam.h](AllyTeam.h), [AllyTeam.cpp](AllyTeam.cpp) | Initialize and coordinate shared tactical maps, resource managers, energy-grid planning, defenses, pathfinding, factory statistics, enemy tracking, `CQuadField` spatial index, and `startBox`. Refresh friendly wrappers, track which AI occupies a resource cluster or terrain area, and route visibility updates through the authority. |

## Shared data flow

[`CCircuitAI::GetTeamUnit`](../../CircuitAI.cpp) looks up the units this AI controls. `CAllyTeam::GetFriendlyUnits` returns the shared snapshot of friendly units, with separate wrappers even for the AI's own units. `UpdateFriendlyUnits` refreshes it on request, at most once per frame in normal use. A refresh replaces those wrappers, so use the pointers before the next refresh. For enemy events, the authority passes shared radar and line-of-sight changes to `CMapManager` and keeps `CEnemyManager`'s contact and cost data in sync. See [following a contact](../enemy/README.md#following-a-contact).
