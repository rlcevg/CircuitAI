# Fighter tasks

[Unit tasks](../README.md)

These jobs control mobile combat units and scouts. The [military manager](../../module/MilitaryManager.cpp) considers a unit's role and the current squads when selecting work. `IFighterTask` handles shared combat behavior, and `ISquadTask` adds group movement, merging, and coordinated attacks.

## Files

| Files | What they do |
| --- | --- |
| [FighterTask.h](FighterTask.h), [FighterTask.cpp](FighterTask.cpp) | Define combat task types, track assigned attack power and targets, attach rearm and manual-fire actions, and handle the shared damage and retreat response. |
| [SquadTask.h](SquadTask.h), [SquadTask.cpp](SquadTask.cpp) | Pick a leader, track the squad's ranges and movement, merge compatible squads, regroup, and coordinate how members travel and attack. |
| [AntiAirTask.h](AntiAirTask.h), [AntiAirTask.cpp](AntiAirTask.cpp) | Manage air-defense squads. Select reachable air, land, or water targets according to the leader's weapon capabilities and threat at the target. Fall back to safer positions or guard the commander. |
| [AntiHeavyTask.h](AntiHeavyTask.h), [AntiHeavyTask.cpp](AntiHeavyTask.cpp) | Manage anti-heavy squads (`ISquadTask`) targeting contacts classified as heavies or commanders. Use other squads, static defenses, or the base as fallback positions. |
| [ArtilleryTask.h](ArtilleryTask.h), [ArtilleryTask.cpp](ArtilleryTask.cpp) | Control single artillery units (`IFighterTask`), selecting stationary targets with current radar or line-of-sight contact. Fire at eligible targets already in range when safe, or use path queries to find a firing position or a safer location. |
| [AttackTask.h](AttackTask.h), [AttackTask.cpp](AttackTask.cpp) | Coordinate the main attack squads. Select targets, manage power and regrouping, fall back to front or base positions, and attach leader-following actions for supporting members. |
| [BombTask.h](BombTask.h), [BombTask.cpp](BombTask.cpp) | Coordinate bomber groups, choose targets and approach routes, and try a route back to base when needed. Suppress damage retreat when within LOS radius of the selected target. |
| [DefendTask.h](DefendTask.h), [DefendTask.cpp](DefendTask.cpp) | Assemble squads around the base or front-line positions and respond to local threats. Switch to a new combat task when the squad reaches its power threshold or another task matches the configured check. |
| [GuardTask.h](GuardTask.h), [GuardTask.cpp](GuardTask.cpp) | Escort a designated team unit with compatible fighters. Attack contacts near the protected unit and resume guarding when the area clears. [Builder guard](../builder/GuardTask.cpp) handles builder assistance. |
| [RaidTask.h](RaidTask.h), [RaidTask.cpp](RaidTask.cpp) | Manage mobile raiding squads. Prefer vulnerable builders or commanders among suitable nearby targets, check threat and reachability, and seek a raid position when no target is found. |
| [RallyTask.h](RallyTask.h), [RallyTask.cpp](RallyTask.cpp) | Gather compatible units near base and hand them to an attack task once the group reaches its requested combat power. |
| [ScoutTask.h](ScoutTask.h), [ScoutTask.cpp](ScoutTask.cpp) | Send single scouts after eligible contacts or along exploration routes. Ask the military manager for a scouting position and use terrain and threat queries to route the unit. |
| [SupportTask.h](SupportTask.h), [SupportTask.cpp](SupportTask.cpp) | Look for reachable attack squads, or defense squads when no attack tasks exist. Move toward the path endpoint or, if it is under 1,000 world units away, join the squad closest to that endpoint. |

## Following a combat job

For a scout, follow the [idle assignment flow](../README.md#how-work-moves-through-the-code) into `CMilitaryManager::DefaultMakeTask`. The [dev military hook](../../../../data/script/dev/manager/military.as) calls this native policy. An eligible scout can get a `SCOUT` job, which `Enqueue` constructs as a `CScoutTask`. [MilitaryManager.cpp](../../module/MilitaryManager.cpp)

`CScoutTask::AssignTo` installs a travel action and `Start` calls `Execute`. `FindTarget` looks for a contact to attack immediately and collects candidate positions. `Execute` can attack the contact, request a [path](../../terrain/path/README.md) toward a candidate, or call `FallbackScout` to explore. The route callbacks can install waypoints on the [travel action](../../unit/action/README.md). For a short or empty exploration path, `ApplyScoutPath` issues a direct move order. [ScoutTask.cpp](ScoutTask.cpp)

`IFighterTask::SetTarget` registers a job on the corresponding [enemy record](../../unit/enemy/EnemyUnit.h). Other fighter jobs also use [threat and influence maps](../../map/README.md) to decide where to move or engage. The same fighter base supports armed builders in [CombatTask](../builder/CombatTask.cpp) and stationary superweapons in [SuperTask](../static/SuperTask.cpp).
