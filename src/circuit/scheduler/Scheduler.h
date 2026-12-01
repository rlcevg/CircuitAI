/*
 * Scheduler.h
 *
 *  Created on: Aug 28, 2014
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_UTIL_SCHEDULER_H_
#define SRC_CIRCUIT_UTIL_SCHEDULER_H_

#include "scheduler/SchedulerJob.h"
#include "util/MultiQueue.h"
#include "util/Defines.h"

#include <memory>
#include <list>

namespace circuit {

// Schedules short game-thread jobs and shares a worker pool between AI
// instances. Each worker job may return a completion job, which ProcessJobs
// runs on the game thread. Frame values are simulation frames, not seconds.
class CScheduler final {
public:
	CScheduler();
	~CScheduler();

	// Supply this scheduler's shared owner before queueing worker jobs. The
	// scheduler keeps only a weak reference so queued work cannot keep it alive.
	void Init(const std::shared_ptr<CScheduler>& thisPtr) { self = thisPtr; }
	void ProcessInit();
	void ProcessRelease();

private:
	void Release();
	void StartThreads();

public:
	// Job factories bind the callable and extra arguments for later execution.
	// GameJob runs on the game thread; WorkJob runs on a worker and returns an
	// optional game-thread completion job. PathJob passes the worker index and
	// query pointer before the bound arguments. PathedJob passes just the query
	// pointer before them. Both skip the callback if the query has expired.
	template<typename _Callable, typename... _Args>
	static std::shared_ptr<IMainJob> GameJob(_Callable&& __f, _Args&&... __args) {
		return _M_make_game_routine(std::bind(std::forward<_Callable>(__f), std::forward<_Args>(__args)...));
	}
	template<typename _Callable, typename... _Args>
	static std::shared_ptr<IMainJob> PathedJob(const std::shared_ptr<IPathQuery>& query, _Callable&& __f, _Args&&... __args) {
		return _M_make_pathed_routine(query, std::bind(std::forward<_Callable>(__f),
				std::placeholders::_1, std::forward<_Args>(__args)...));
	}
	template<typename _Callable, typename... _Args>
	static std::shared_ptr<IThreadJob> WorkJob(_Callable&& __f, _Args&&... __args) {
		return _M_make_work_routine(std::bind(std::forward<_Callable>(__f), std::forward<_Args>(__args)...));
	}
	template<typename _Callable, typename... _Args>
	static std::shared_ptr<IThreadJob> PathJob(const std::shared_ptr<IPathQuery>& query, _Callable&& __f, _Args&&... __args) {
		return _M_make_path_routine(query, std::bind(std::forward<_Callable>(__f),
				std::placeholders::_1, std::placeholders::_2, std::forward<_Args>(__args)...));
	}

	// Run once at or after the absolute simulation frame. The default of 0
	// makes the job due immediately. A due job can run in the current one-shot
	// pass if it is still active. Otherwise it waits for the next pass.
	void RunJobAt(const std::shared_ptr<IMainJob>& task, int frame = 0) {
		onceTasks.push_back({task, frame});
	}

	// Schedule relative to the last frame passed to ProcessJobs, not wall time.
	void RunJobAfter(const std::shared_ptr<IMainJob>& task, int frame = 0) {
		onceTasks.push_back({task, lastFrame + frame});
	}

	// The first run is due at the last processed frame plus frameOffset.
	// Each subsequent run is due frameInterval frames after the actual run.
	// ProcessJobs runs each repeat at most once per call and skips missed runs.
	void RunJobEvery(const std::shared_ptr<IMainJob>& task, int frameInterval = FRAMES_PER_SEC, int frameOffset = 0) {
		repeatTasks.push_back({task, frameInterval, lastFrame - frameInterval + frameOffset});
	}

	/*
	 * Process queued tasks at specified frame
	 */
	void ProcessJobs(int frame);

	// Queue worker work. A non-null job returned by Run is queued for the
	// owning scheduler's ProcessJobs completion phase, not run on the worker.
	void RunParallelJob(const std::shared_ptr<IThreadJob>& task);

	/*
	 * Same as RunParallelJob but pushes task in front of the shared queue.
	 */
	void RunPriorityJob(const std::shared_ptr<IThreadJob>& task);

	// Remove matching one-shot and repeating jobs. During ProcessJobs removal
	// is deferred until the end of that call; it does not cancel worker jobs.
	void RemoveJob(const std::shared_ptr<IMainJob>& task);

	/*
	 * Run task on init. Not affected by RemoveJob
	 */
	void RunOnInit(std::shared_ptr<IMainJob>&& task) {
		initTasks.push_back(task);
	}

	/*
	 * Run task on release
	 */
	void RunOnRelease(const std::shared_ptr<IMainJob>& task) {
		releaseTasks.push_back(task);
	}

	/*
	 * Remove task from on-release queue
	 */
	void RemoveReleaseJob(const std::shared_ptr<IMainJob>& task);

	static int GetMaxWorkThreads()/* const*/ { return gMaxWorkThreads; }

private:
	std::weak_ptr<CScheduler> self;
	int lastFrame;
	bool isProcessing;  // regular IMainJob

	std::atomic<bool> isRunning;  // parallel

	struct BaseContainer {
		BaseContainer(const std::shared_ptr<IMainJob>& task) : task(task) {}
		std::shared_ptr<IMainJob> task;
		bool operator==(const BaseContainer& other) const {
			return task == other.task;
		}
	};
	struct OnceTask: public BaseContainer {
		OnceTask(const std::shared_ptr<IMainJob>& task, int frame)
			: BaseContainer(task), frame(frame) {}
		int frame;
	};
	std::list<OnceTask> onceTasks;

	struct RepeatTask: public BaseContainer {
		RepeatTask(const std::shared_ptr<IMainJob>& task, int frameInterval, int lastFrame)
			: BaseContainer(task), frameInterval(frameInterval), lastFrame(lastFrame) {}
		int frameInterval;
		int lastFrame;
	};
	std::list<RepeatTask> repeatTasks;

	std::vector<std::shared_ptr<IMainJob>> removeTasks;

	struct WorkTask {
		WorkTask(const std::weak_ptr<CScheduler>& scheduler, const std::shared_ptr<IThreadJob>& task)
			: scheduler(scheduler), task(task) {}
		std::weak_ptr<CScheduler> scheduler;
		std::shared_ptr<IThreadJob> task;
	};
	static CMultiQueue<WorkTask> gWorkTasks;

	struct FinishTask: public BaseContainer {
		FinishTask(const std::shared_ptr<IMainJob>& task)
			: BaseContainer(task) {}
	};
	CMultiQueue<FinishTask> finishTasks;  // WorkTask.onComplete

	std::vector<std::shared_ptr<IMainJob>> initTasks;
	std::vector<std::shared_ptr<IMainJob>> releaseTasks;

	static std::vector<spring::thread> gWorkThreads;
	static int gMaxWorkThreads;
	static std::atomic<bool> gIsWorkerRunning;
	static unsigned int gInstanceCount;

	static std::atomic<int> gWorkerPauseId;
	static spring::mutex gPauseMutex;
	static spring::condition_variable_any gPauseCV;
	static spring::condition_variable_any gProceedCV;
	static std::size_t gPauseCount;

	static void WorkerThread(int num);
};

} // namespace circuit

#endif // SRC_CIRCUIT_UTIL_SCHEDULER_H_
