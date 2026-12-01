# Pathfinding queries

[Terrain](../README.md)

`CPathFinder` plans routes on a grid with one cell per terrain sector. Non-air movement costs use [terrain](../TerrainData.cpp), structures, and metal and geothermal reservations. The [threat map](../../map/ThreatMap.cpp) supplies danger costs. Most searches run on [scheduler](../../scheduler/README.md) workers, then publish their results on the game thread. An installed path becomes movement orders through the unit's [travel action](../../unit/action/README.md).

## Search and results

| Files | What they do |
| --- | --- |
| [PathFinder.h](PathFinder.h), [PathFinder.cpp](PathFinder.cpp) | Build per-movement-type arrays, select movement and danger costs, and convert world positions to grid indexes. Create typed queries and run each asynchronous search on a worker's own `CMicroPather` instance before delivering its completion callback. |
| [MicroPather.h](MicroPather.h), [MicroPather.cpp](MicroPather.cpp) | Implement cell search with reusable search state and a priority queue. Evaluate movement and threat costs, find routes or fill a map of accumulated costs, and refine successful paths into waypoints where the query calls for them. |
| [PathQuery.h](PathQuery.h), [PathQuery.cpp](PathQuery.cpp) | Define the shared query type, ID, and execution state. A query borrows the movement and threat buffers and may reference a unit; concrete queries add start, goal, and result data. |
| [PathInfo.h](PathInfo.h), [PathInfo.cpp](PathInfo.cpp) | Hold grid indices in `path` and world-space waypoints in `posPath`. On a normal refined route, `start` is the grid-path offset matching the first world waypoint. Single- and multi-target queries can keep the full grid route while returning just the final world waypoint. |

## Query types

| Files | What they do |
| --- | --- |
| [QueryPathSingle.h](QueryPathSingle.h), [QueryPathSingle.cpp](QueryPathSingle.cpp) | Search for a position within range of one target. Callers can pass a hit test receiving candidate and target grid coordinates; `maxThreat` filters enterable cells and `minThreat` discounts step threat cost. Range is in world units and rounds down to whole cells (`< 1` cell yields an empty route). |
| [QueryPathMulti.h](QueryPathMulti.h), [QueryPathMulti.cpp](QueryPathMulti.cpp) | Search from one start toward rings of cells around several targets with the same range rules, hit test, and threat filtering. `withGoal` also accepts target cells as endpoints without running the hit test on them. |
| [QueryPathWide.h](QueryPathWide.h), [QueryPathWide.cpp](QueryPathWide.cpp) | Use movement costs to search toward cells beside the supplied destination or along an existing route, with cell width from the supplied unit definition's movement footprint. [CTerrainManager](../TerrainManager.cpp) uses the returned grid indices to reserve factory corridors. |
| [QueryCostMap.h](QueryCostMap.h), [QueryCostMap.cpp](QueryCostMap.cpp) | Estimate reachability cost from one in-bounds start, seeding start cost at zero and applying `maxThreat` when entering cells. `GetCostAt` takes an in-bounds destination and nonnegative world radius, returning the lowest reachable cost among eight samples or `-1`. For radii under one cell, keep destinations at least one cell from the map edge because unchecked diagonal samples still reach adjacent cells. Used by [BuilderManager](../../module/BuilderManager.cpp) and [RetreatTask](../../task/RetreatTask.cpp). |
| [QueryLineMap.h](QueryLineMap.h), [QueryLineMap.cpp](QueryLineMap.cpp) | Run synchronously via `IsSafeLine` outside worker dispatch. Check grid-line cells after the start for nonzero movement values and threat `<= THREAT_MIN` (a `COST_BLOCK` cell can pass because it is nonzero). Callers such as [SquadTask](../../task/fighter/SquadTask.cpp) supply two in-bounds world positions. |

## Following a builder's path request

1. In [`IBuilderTask::UpdatePath`](../../task/builder/BuilderTask.cpp), find the call to `CreatePathSingleQuery` with the builder, threat map, start, site position, and build range. The task can skip the query if the builder is already in range or both positions are within the base defence radius. When it submits a query, it keeps a `shared_ptr` in `pathQueries` and calls `RunQuery`. The scheduled jobs hold weak references, so dropping the retained query can suppress the search or its callback.
2. `RunQuery` sends the search to a worker. The scheduler's game-thread completion sets `READY` and calls `ApplyPath`. `READY` means the search finished. Check `CQueryPathSingle::GetPathInfo()->path` for an empty result. The [pathfinder header](PathFinder.h) has a minimal callback example.
3. `ApplyPath` calls `SetPath` when the route has more than two grid cells, which activates the travel action. For shorter or empty routes, it marks travel finished so the task can proceed to the build checks. Follow the [unit actions guide](../../unit/action/README.md) from the builder's choice of travel action to the engine order.
