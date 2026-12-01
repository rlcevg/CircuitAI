# Resource sites and energy-grid planning

[CircuitAI runtime](../README.md)

This folder locates metal extraction and geothermal sites, groups metal sites into clusters, and contains the pylon connection planner. A `mex` is a metal extractor. [GameAttribute](../util/GameAttribute.h) holds map-wide site data, and each [ally team](../unit/ally/README.md) creates its own managers and grid planner. [EconomyManager](../module/EconomyManager.cpp) uses site data to choose resource jobs, and [TerrainManager](../terrain/TerrainManager.cpp) uses site lists to reserve placement space.

## Metal sites and clusters

| Files | What they do |
| --- | --- |
| [MetalData.h](MetalData.h), [MetalData.cpp](MetalData.cpp) | Store site positions and yields, cluster membership and bounds, yield statistics, and nearest-neighbor indexes for sites and clusters. Group sites using distances from `MetalManager`, then use [Delaunay triangulation](../../lib/triangulate/delaunator.hpp) to propose edges between cluster centers. Its resource-map sampler picks a high-yield site and clears metal within its extractor radius in a working copy of the grid before finding the next site. |
| [MetalManager.h](MetalManager.h), [MetalManager.cpp](MetalManager.cpp) | Read extractor sites from game rules (`mex_count` and 1-indexed `mex_xN`, `mex_yN`, `mex_zN`, `mex_metalN`), or derive them from the map when absent or when `economy.calc_mex` is enabled. Cluster using horizontal straight-line distances, substituting a longer (possibly partial) Recoil route estimate for nearby pairs on maps with at most 300 sites. Track open sites and allied extractors; build and upgrade searches start at the nearest cluster and walk clusters with safe centers. |

## Geothermal sites

| Files | What they do |
| --- | --- |
| [EnergyData.h](EnergyData.h), [EnergyData.cpp](EnergyData.cpp) | Store the game-wide list of geothermal build positions and track whether discovery has run. |
| [EnergyManager.h](EnergyManager.h), [EnergyManager.cpp](EnergyManager.cpp) | Find geothermal features where the configured geothermal building fits within map bounds and passes terrain checks, and initialize `EnergyData`. `IsSpotValid` returns true when a position matches an indexed site; [`CBGeoTask::Load`](../task/builder/GeoTask.cpp) currently rejects a saved task on that true result. |

## Pylon connections

| Files | What they do |
| --- | --- |
| [EnergyGrid.h](EnergyGrid.h), [EnergyGrid.cpp](EnergyGrid.cpp) | Refresh the connection plan from completed allied extractors and pylons using [LEMON](../../lib/README.md) to select low-cost links between completed clusters. `GetLinkToBuild` walks outward from the cluster nearest the base for unfinished work; callers check both returned building definition and position. [EconomyManager's](../module/EconomyManager.cpp) `UpdatePylonTasks` currently returns before refreshing the plan or creating a [PylonTask](../task/builder/PylonTask.cpp). |
| [EnergyNode.h](EnergyNode.h), [EnergyNode.cpp](EnergyNode.cpp) | Model connections **within** one cluster using LEMON graphs of metal sites and pylons, tracking extractor connectivity and the next gap to close. |
| [EnergyLink.h](EnergyLink.h), [EnergyLink.cpp](EnergyLink.cpp) | Model a connection **between** two clusters, following overlapping pylon ranges from the endpoints to check continuity, find the two sides of a gap, and estimate cost. |
| [GridLink.h](GridLink.h), [GridLink.cpp](GridLink.cpp) | Define the shared `IGridLink` state (validity, in-progress, and completion flags) for both energy nodes and links. |
