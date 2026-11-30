# Map analysis and tactical layers

[CircuitAI runtime](../README.md)

This folder turns sensor contacts and terrain into data that other systems can look up by map position. The tactical layers update throughout a match. The area and chokepoint analysis runs during terrain setup.

## Files

| Files | What they do |
| --- | --- |
| [MapManager.h](MapManager.h), [MapManager.cpp](MapManager.cpp) | Refresh the engine's line-of-sight and sonar grids and apply contact events, using sonar as an extra check for visibility below its depth cutoff. Maintain hostile, known nonattacker, and inferred contact lists, and own the threat and influence maps. See the [enemy guide](../unit/enemy/README.md) to trace a contact from the engine to these maps. |
| [ThreatMap.h](ThreatMap.h), [ThreatMap.cpp](ThreatMap.cpp) | Estimate enemy range and strength and draw danger layers by movement type and unit role, plus cloak-reveal risk and a `shield` layer that currently includes only repair-capable enemy types. Double-buffer updates before publishing. [PathFinder](../terrain/path/PathFinder.cpp) selects a layer for searches, and [TerrainManager](../terrain/TerrainManager.cpp) checks danger at sites and destinations. |
| [InfluenceMap.h](InfluenceMap.h), [InfluenceMap.cpp](InfluenceMap.cpp) | Estimate enemy and friendly influence on cells four terrain sectors wide, double-buffering updates like `ThreatMap`. A worker paints hostile contacts, then the game thread adds friendly units and publishes the balance. A separate defensive layer counts static attackers and unarmed non-flying friendlies. [BuilderManager](../module/BuilderManager.cpp) checks combined and raw enemy influence at work sites, and [MilitaryManager](../module/MilitaryManager.cpp) uses both defensive and combined influence. |
| [GridAnalyzer.h](GridAnalyzer.h), [GridAnalyzer.cpp](GridAnalyzer.cpp) | Implement BWEM-derived walkable-tile analysis in `namespace bwem`. Label groups of impassable tiles as `sea` or `lake` using tile count, width, height, and map-edge distance (which can cover dry obstacles). Divide walkable tiles into areas and group boundaries into chokepoints, retaining them in `IGrid`. [TerrainData](../terrain/TerrainData.cpp) runs this during initialization when a reference movement type exists. |
