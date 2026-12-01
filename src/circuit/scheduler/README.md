# Frame scheduler and workers

[CircuitAI runtime](../README.md)

`CScheduler` separates work tied to the match's simulation frames from jobs that can run on background threads. An AI has its own scheduler and completion queue. The worker pool and pending worker queue are shared across AI instances.

| File | Contents and connections |
| --- | --- |
| [Scheduler.h](Scheduler.h) | Declares initialization and release hooks, one-shot and repeating jobs, and worker submission (`RunParallelJob` and front-of-queue `RunPriorityJob` used by tactical maps). `RunJobAt` takes an absolute simulation frame. `RunJobAfter` and the first `RunJobEvery` deadline are relative to the last processed frame, initially zero. A repeat schedules its next run from the frame in which it actually ran. |
| [Scheduler.cpp](Scheduler.cpp) | Runs due one-shot and repeating jobs, drains worker completions, then applies deferred `RemoveJob` requests for timed jobs. Also starts the shared worker pool, removes a departing instance's pending work, calls `asThreadCleanup()` when worker threads exit, and joins the workers when the last instance releases. Uses the [multi-producer queue](../util/MultiQueue.h). |
| [SchedulerJob.h](SchedulerJob.h) | Implements callable wrappers for the main and worker interfaces. A worker can return a main-thread completion. The path variants hold weak references to [queries](../terrain/path/PathQuery.h), so expired queries skip their queued work or completion. |

[`CCircuitAI`](../CircuitAI.cpp) processes initialization hooks, calls `ProcessJobs` on updates, and drains release hooks before tearing down scripts and managers.

`RemoveJob` applies immediately outside `ProcessJobs`. During a pass it queues the removal until after worker completions. A due timed job can therefore still run in the current pass.

To follow a path request, trace `CPathFinder::RunPathSingle` in [PathFinder.cpp](../terrain/path/PathFinder.cpp). It uses `PathJob` for worker execution and `PathedJob` for the game-thread callback. The caller retains the query through both stages. The [path query guide](../terrain/path/README.md) shows how to read the result.
