# Stationary unit tasks

[Unit tasks](../README.md)

The [factory manager](../../module/FactoryManager.cpp) assigns production to factories and local service work (repair, reclaim, patrol, and wait) to stationary assistants such as nano turrets. The [military manager](../../module/MilitaryManager.cpp) assigns stationary superweapon targeting. [Builder factory tasks](../builder/README.md#following-a-build) construct factories. Once a factory is operating, `CRecruitTask` handles its production.

## Files

| Files | What they do |
| --- | --- |
| [PatrolTask.h](PatrolTask.h), [PatrolTask.cpp](PatrolTask.cpp) | Reuse the shared patrol order for a stationary assistant. Add a manual-fire action when available and apply the configured self-destruct threshold on damage. |
| [ReclaimTask.h](ReclaimTask.h), [ReclaimTask.cpp](ReclaimTask.cpp) | Reclaim in a local work area. Stop when metal is full, or switch assignees to repair when a damaged finished friendly is in range. |
| [RecruitTask.h](RecruitTask.h), [RecruitTask.cpp](RecruitTask.cpp) | Issue a build order from the factory's position or choose a nearby site for a hub that builds in its surrounding area. Pause when energy is empty, lower priority when metal demand is high relative to income, and remove queued build orders on completion or cancellation. |
| [RepairTask.h](RepairTask.h), [RepairTask.cpp](RepairTask.cpp) | Repair a nearby friendly or assist unfinished construction. Pause when energy is empty and reconsider the assignment as income, stored metal, and reachable work change. |
| [SuperTask.h](SuperTask.h), [SuperTask.cpp](SuperTask.cpp) | Choose an attack target for a stationary superweapon. Screen enemy groups by range, influence, and proximity to selected friendly squads. The script method `SetTargetPos` can override target selection with an aim position. [InitScript.cpp](../../script/InitScript.cpp) |
| [WaitTask.h](WaitTask.h), [WaitTask.cpp](WaitTask.cpp) | Apply the stationary unit's configured self-destruct threshold on damage while it waits. The shared wait code can clear a factory's build queue when stop mode is set. |

To trace one order, follow [ongoing production](../../module/README.md#choosing-and-using-factories) to the factory's `CRecruitTask`. `Start` calls `Execute`, which issues [`CCircuitUnit::CmdBuild`](../../unit/CircuitUnit.cpp) with the requested unit definition if the build position is valid. `CFactoryManager::UnitCreated` records the unfinished product, and `UnitFinished` completes the recorded task. Completion either returns the factory to the idle pool or assigns a timed wait when a build delay is configured. [FactoryManager.cpp](../../module/FactoryManager.cpp)

For service behavior, read the shared [patrol](../common/PatrolTask.cpp), [reclaim](../common/ReclaimTask.cpp), [repair](../common/RepairTask.cpp), and [wait](../common/WaitTask.cpp) classes alongside their overrides here. Their [builder counterparts](../builder/README.md) have their own travel, assignment, and damage policies. Superweapon targeting uses the [fighter base](../fighter/FighterTask.cpp) and the [enemy manager's published groups](../../unit/enemy/EnemyManager.h).
