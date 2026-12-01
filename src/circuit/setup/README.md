# Match setup and configuration

[CircuitAI runtime](../README.md)

Setup connects the engine's match declaration to CircuitAI's profile and map state. `CSetupData` holds game-wide setup parsed from the engine. `CSetupManager` uses it to initialize each AI's profile, commander, and base state. `CDefenceData` serves several allied instances when they share an ally team.

| Files | Contents and connections |
| --- | --- |
| [SetupData.h](SetupData.h), [SetupData.cpp](SetupData.cpp) | Parse the engine's setup-script text for mod options, ally-team assignments, and start position type. Read starting regions as polygons from game rules or scale setup-script rectangles to world coordinates. Own the regions and [ally-team objects](../unit/ally/README.md) in shared [`CGameAttribute`](../util/GameAttribute.h). |
| [SetupManager.h](SetupManager.h), [SetupManager.cpp](SetupManager.cpp) | Own `CSetupScript` and the merged config JSON, apply `DisabledUnits()`, and read options such as shield thresholds and commander modules. Track the commander, start, base, lane, and resource positions. During normal startup, `FindStart` waits for team units and takes the position of the one closest to their average horizontal position; the explicit `PickStartPos` call is confined to debug handling. |
| [DefenceData.h](DefenceData.h), [DefenceData.cpp](DefenceData.cpp) | Build defence points from [terrain chokepoints](../terrain/README.md) and [metal-spot clusters](../resource/README.md), and configure ranges and guard limits for the [military manager](../module/MilitaryManager.cpp). `GetDefPoint` searches the nearest metal cluster's points. It takes the last point that meets the cost threshold and is closer than the first, falls back to the first point, and returns null if there is no cluster. |

For a setting in `data/config`, start with [`CCircuitAI::Init`](../CircuitAI.cpp). It calls [`CInitScript::InitConfig`](../script/InitScript.cpp) to get the profile's part names, then passes them to `CSetupManager::OpenConfig`. With `game_config` enabled, the loader checks game data first if it contains at least one profile-specific part. Within a source it tries `profile/name.json` then `name.json` for each part. It falls back to AI data if the game-side load produces no config. It merges the loaded parts in order and applies the start-script `json` override last. Managers read the merged values during initialization before `CloseConfig` releases the JSON. [Profile guide](../../../doc/Profile.md)
