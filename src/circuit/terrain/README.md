# Terrain, building placement, and movement

[CircuitAI runtime](../README.md) · [Pathfinding](path/README.md)

`CTerrainData` builds a shared map of terrain sectors and groups neighboring passable sectors into movement areas for each movement type. Each AI's `CTerrainManager` uses those areas for coarse reachability checks and adds its own placement reservations, build-site search, and safety checks. Use the [pathfinding guide](path/README.md) to trace how CircuitAI plans a route across those sectors.

## Files

| Files | What they do |
| --- | --- |
| [TerrainData.h](TerrainData.h), [TerrainData.cpp](TerrainData.cpp) | Sample engine heights and slopes into sectors and record where mobile and immobile unit types can operate. Run [GridAnalyzer](../map/README.md) at initialization to find chokepoints for a reference movement type. Periodically (every 300 frames) check for heightmap changes, prepare updated area data, and refresh terrain managers, builder managers, enemy areas, and pathfinders before publishing it. |
| [TerrainManager.h](TerrainManager.h), [TerrainManager.cpp](TerrainManager.cpp) | Read placement rules, reserve metal and geothermal footprints, mark friendly structures, and combine terrain, blockers, and engine build checks when searching for a location. A mobile unit with no assigned area passes the basic `CanReachAt` check; safety checks can still reject destinations using [tactical maps](../map/README.md). Follow the [path query guide](path/README.md) for actual route results. Request wide paths to keep factory exit routes clear and record those routes in the placement grid. |
| [BlockingMap.h](BlockingMap.h), [BlockingMap.hpp](BlockingMap.hpp), [BlockingMap.cpp](BlockingMap.cpp) | Define `SBlockingMap`, storing structure footprints and overlapping reservation counts on the build grid, aggregated blocker counts on a coarser grid, and allied and own building zones. Map structure types to bitmasks so placement rules can ignore selected reservations (existing footprints still block placement). `CTerrainManager` owns and updates the grid. |
| [BlockMask.h](BlockMask.h), [BlockMask.cpp](BlockMask.cpp) | Define `IBlockMask`, the reusable mask `CTerrainManager` uses to test and stamp each kind of building, distinguishing the structure footprint from reserved space around it and rotating coordinates for building facings. |
| [BlockCircle.h](BlockCircle.h), [BlockCircle.cpp](BlockCircle.cpp) | Define `CBlockCircle`, filling an `IBlockMask` with a round reservation around the structure footprint. |
| [BlockRectangle.h](BlockRectangle.h), [BlockRectangle.cpp](BlockRectangle.cpp) | Define `CBlockRectangle`, filling an `IBlockMask` with a rectangular reservation around the structure footprint. |
