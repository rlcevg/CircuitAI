# Shared task behavior

[Unit tasks](../README.md)

[Mobile builders](../builder/README.md) and [stationary units](../static/README.md) share the patrol, reclaim, repair, and wait code here. Radar and sonar construction share a separate sensor base. Managers assign the task classes from the builder and stationary directories.

## Files

| Files | What they do |
| --- | --- |
| [PatrolTask.h](PatrolTask.h), [PatrolTask.cpp](PatrolTask.cpp) | Define `IPatrolTask`. Choose a default patrol point when needed, restart the timer on assignment, and issue a patrol order. Both variants can add a manual-fire action. |
| [ReclaimTask.h](ReclaimTask.h), [ReclaimTask.cpp](ReclaimTask.cpp) | Define `IReclaimTask`. Issue a reclaim command for a unit or for map objects such as wrecks in an area. Save the radius and whether the request is for metal. |
| [RepairTask.h](RepairTask.h), [RepairTask.cpp](RepairTask.cpp) | Define `IRepairTask`. Resolve a friendly target and issue repair orders when its health is below maximum, including for unfinished units. Notify a retreating target's task when a repairer starts or stops helping. An unfinished target can also supply a build definition. |
| [SensorTask.h](SensorTask.h), [SensorTask.cpp](SensorTask.cpp) | Define `ISensorTask`, shared by radar and sonar construction. Require a factory and the normal builder eligibility checks. Cancel a plan with no build target if a friendly of the same sensor type is within 500 world units. |
| [WaitTask.h](WaitTask.h), [WaitTask.cpp](WaitTask.cpp) | Define `IWaitTask`. Start the timeout on assignment. Stop mode removes queued commands, targeting the build queue for factories. Each variant defines its own damage response. |

For a mobile repair, start at `CBRepairTask::Start`. The shared `IRepairTask::Start` can find a target if none is assigned. The mobile task then uses the [builder travel flow](../builder/README.md#following-a-build) before `IRepairTask::Execute` issues the repair order and calls `CheckRepairer` if the target is retreating. The stationary variant calls the same `Execute` directly once it has a target and reevaluates work based on build range and resources. [Mobile repair](../builder/RepairTask.cpp) · [RetreatTask](../RetreatTask.cpp) · [Stationary repair](../static/RepairTask.cpp)
