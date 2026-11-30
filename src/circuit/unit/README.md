# Unit definitions and instances

[CircuitAI runtime](../README.md)

This folder models both unit types and individual units. A definition describes a kind of unit or weapon and supplies shared data such as build options, movement, and range. An instance represents one unit in the match, with its own identity and changing state. [CircuitAI.cpp](../CircuitAI.cpp) loads definitions and creates instance wrappers as units become known.

## Unit code by responsibility

| Directory | What it contains |
| --- | --- |
| [action](action/README.md) | Per-unit behaviors that issue and maintain orders, including travel, rearming, and manual fire. |
| [ally](ally/README.md) | Friendly-unit wrappers and services shared by AI instances on the same ally team. |
| [enemy](enemy/README.md) | Enemy observations, inferred contacts, per-AI targeting references, and enemy groups. |

## Files

| Files | What they do |
| --- | --- |
| [CoreUnit.h](CoreUnit.h) | Define `ICoreUnit`, the common unit ID, owned engine API wrapper, and spatial index fields used by friendly and enemy records. Inferred enemies use ID `-1` and have no live engine wrapper. |
| [CircuitDef.h](CircuitDef.h), [CircuitDef.cpp](CircuitDef.cpp) | Define `CCircuitDef`, the AI's description of a unit type. Cache capabilities and build options, apply roles, attributes, and build limits, and estimate damage and range for air, surface, and underwater targets. Compute an overall power score. |
| [CircuitWDef.h](CircuitWDef.h), [CircuitWDef.cpp](CircuitWDef.cpp) | Define `CWeaponDef`. Cache weapon range, area of effect, firing characteristics, and resource costs (dividing stockpile weapon costs by stockpile time in seconds to get a rate). `WeaponIdFromLua` converts a 1-based Lua weapon slot/mount index into a 0-based engine mount index (currently unused). |
| [CircuitUnit.h](CircuitUnit.h), [CircuitUnit.cpp](CircuitUnit.cpp) | Define the units this AI controls. Extend `CAllyUnit` (which holds `IUnitTask* task`) with task state, manager assignment, an action list, and live order, weapon, shield, and movement state. `Cmd*` wrappers and higher-level methods (`Attack`, `Guard`, `Morph`, `Upgrade`, etc.) issue engine commands; several `Cmd*` methods are currently empty no-ops. |
| [FactoryData.h](FactoryData.h), [FactoryData.cpp](FactoryData.cpp) | Share factory counts and a choice counter across the ally team. Filter by factory availability and terrain. At a supplied site, also check builder reach, local danger, and terrain for the factory and its representative product. Without a site, consult the economy's availability check. Rank by lowest count, using a suitability score with a random offset to break ties. Early choices can give eligible non-air factories priority. |

## Following a unit order

Start with [`CCircuitAI::RegisterTeamUnit`](../CircuitAI.cpp) to see a unit definition and engine handle become a `CCircuitUnit`. The management modules pick a [task](../task/README.md) using the unit's role and capabilities. Tasks can call its command methods or install [actions](action/README.md) that issue orders over time. `CCircuitAI::UpdateActions` runs those behaviors, which can call back into the current task.
