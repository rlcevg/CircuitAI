/*
 * MultiQueue.h
 *
 *  Created on: Aug 28, 2014
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_UTIL_MULTIQUEUE_H_
#define SRC_CIRCUIT_UTIL_MULTIQUEUE_H_

#include "System/Threading/SpringThreading.h"

#include <deque>
#include <functional>

namespace circuit {

// Mutex-protected queue shared by producers and consumers, used by the job
// scheduler. Pop waits for an item; PushBack preserves FIFO order while
// PushFront lets an item take priority. Operations copy items of type T.
// This class has no shutdown state: callers must arrange to wake blocked pops.
template <typename T>
class CMultiQueue final {
public:
	typedef std::function<void (T& item)> ProcessFunction;
	using ConditionFunction = std::function<bool (T& item)>;

	CMultiQueue() = default;
	CMultiQueue(const CMultiQueue&) = delete; // disable copying

	/*
	 * Pop object from queue if any exists and return it,
	 * otherwise wait for object to appear in queue.
	 */
	T Pop();
	/*
	 * @see Pop()
	 */
	void Pop(T& item);
	void PushBack(const T& item);
	void PushFront(const T& item);
	// These report a snapshot under the lock; another thread can change the
	// queue immediately after the call returns.
	bool IsEmpty();
	size_t Size();
	// Remove one item without waiting; run process after releasing the lock.
	// Returns false when the queue was empty.
	bool PopAndProcess(ProcessFunction process);
	// Drain the queue while holding the lock, including during each callback.
	// The callback must not call back into this queue.
	void PopAndProcessAll(ProcessFunction process);
	// Evaluate condition under the lock and remove items for which it returns
	// true. Replacing them with the back item can change the remaining order.
	// Removing the last slot currently leaves an invalid iterator in the loop.
	void RemoveAllIf(ConditionFunction condition);
	// Clearing does not wake waiting consumers or shut the queue down.
	void Clear();

	CMultiQueue& operator=(const CMultiQueue&) = delete; // disable assignment

private:
	std::deque<T> _queue;
	spring::mutex _mutex;
	spring::condition_variable_any _cond;
};

} // namespace circuit

#include "util/MultiQueue.hpp"

#endif // SRC_CIRCUIT_UTIL_MULTIQUEUE_H_
