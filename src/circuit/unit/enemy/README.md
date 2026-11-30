# Enemy observations

[Unit definitions and instances](../README.md)

CircuitAI tracks what its side has observed of an enemy unit. Radar can give an approximate position before the unit type is known. Line of sight (LOS) can reveal its definition, health, and status. The ally team shares these observations, and each AI keeps its own links between contacts and fighter tasks.

## Files

| Files | What they do |
| --- | --- |
| [EnemyUnit.h](EnemyUnit.h), [EnemyUnit.cpp](EnemyUnit.cpp) | Define `CEnemyUnit`, the shared contact record, and `SEnemyData`, the copy used by analysis code. `CEnemyInfo` is a per-AI view that tracks and clears fighter-task target references. `CEnemyFake` represents an inferred contact with a location and expiry time. |
| [EnemyManager.h](EnemyManager.h), [EnemyManager.cpp](EnemyManager.cpp) | Own contacts, refresh their positions in batches while detected, and retire stale entries. Prepare snapshots of hostile contacts and known nonattackers, group them by location on a worker, and publish group positions, costs, and influence on the game thread. |

## Following a contact

1. On `EVENT_ENEMY_ENTER_RADAR`, [`CCircuitAI::RegisterEnemyInfo`](../../CircuitAI.cpp) asks the [ally team](../ally/AllyTeam.cpp) for the shared record. The ally team's authority registers it with `CEnemyManager`. Each AI can then wrap the record in `CEnemyInfo`, which a [fighter task](../../task/fighter/FighterTask.cpp) binds when it selects a target.
2. The authority applies the radar transition through [`CMapManager::EnemyEnterRadar`](../../map/MapManager.cpp). An unidentified contact gets a fallback threat estimate. On `EVENT_ENEMY_ENTER_LOS`, the enemy manager can attach the unit definition, and `CMapManager::EnemyEnterLOS` updates the observation and reclassifies it. A newly identified nonattacker moves out of the hostile list.
3. Once both detection flags clear, the position stops updating. A later snapshot omits a still-undetected contact if its last position is visible. Radar loss starts a 20-minute aging timer that radar re-entry clears. The aging check can retire the record even if the LOS flag is still set. [EnemyManager.cpp](EnemyManager.cpp)
4. `CAllyTeam::EnqueueUpdate` sends the contact snapshots to the [threat and influence maps](../../map/README.md) and to `CEnemyManager` for grouping. Follow `CAttackTask::FindTarget` to see how a squad screens groups by strength, influence, and reachability before considering their individual contacts. Superweapons also use the groups. [AttackTask.cpp](../../task/fighter/AttackTask.cpp) · [SuperTask.cpp](../../task/static/SuperTask.cpp)

When damage suggests an unseen attacker, `CCircuitAI::CreateFakeEnemy` can use the weapon type and firing direction to add an inferred contact. It contributes to estimates and groups without a live unit ID. It expires when its location comes into sight or its timer runs out. [CircuitAI.cpp](../../CircuitAI.cpp)
