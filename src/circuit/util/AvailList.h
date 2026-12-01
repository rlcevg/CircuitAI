/*
 * AvailList.h
 *
 *  Created on: May 25, 2021
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_UTIL_AVAILLIST_H_
#define SRC_CIRCUIT_UTIL_AVAILLIST_H_

#include "unit/CircuitDef.h"

#include <set>
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <iterator>

namespace circuit {

// Keeps a scored catalog of unit definitions and a separate available subset.
// T is caller-defined information stored with each candidate; S scores a
// definition and can fill that information. Definition pointers are borrowed.
// A manager can give higher-tech options higher scores, then activate options
// as builders become available and ask for the best eligible match.
template <typename T, typename S = std::function<float (CCircuitDef*, T&)>>
class CAvailList final {
public:
	struct SAvailInfo {
		CCircuitDef* cdef;
		float score;
		bool operator==(const CCircuitDef* d) const { return cdef == d; }
		T data;
	};

	CAvailList() {}
	~CAvailList() {}

	// Add all candidate definitions before Init. Scores and per-builder build
	// lists are computed once; they are not refreshed by AddDefs/RemoveDefs.
	void Init(const std::vector<CCircuitDef*>& builders, S func);

	void AddDef(CCircuitDef* cdef) { all.insert(cdef); }

	// Activate/deactivate the intersection with the catalog, not arbitrary new
	// definitions. These do not change the catalog returned by GetAll().
	void AddDefs(const std::set<CCircuitDef*>& buildDefs);
	void RemoveDefs(const std::set<CCircuitDef*>& buildDefs);

	const std::set<CCircuitDef*>& GetAll() const { return all; }
	bool IsAvail(CCircuitDef* buildDef) const { return avail.find(buildDef) != avail.end(); }
	bool HasAvail() const { return !infos.empty(); }
	// Return a pointer to the stored data for an initialized candidate, even
	// if it is currently unavailable. Return nullptr for an unknown definition.
	const T* GetAvailInfo(const CCircuitDef* cdef) const;
	CCircuitDef* GetFirstDef() const { return infos.front().cdef; } // requires HasAvail()
	// Return the highest/lowest scoring active definition accepted by
	// filterFunc(cdef, data), or nullptr if none is accepted.
	template <typename F> CCircuitDef* GetBestDef(F filterFunc) const;
	template <typename F> CCircuitDef* GetWorstDef(F filterFunc) const;
	const std::vector<SAvailInfo>& GetInfos() const { return infos; }

	// Return the cataloged definitions that conDef can build, highest score first.
	// Only builders supplied to Init have a populated list. The list includes
	// currently unavailable definitions.
	const std::vector<CCircuitDef*>& GetBuildDefs(CCircuitDef* conDef) {
		return builderInfos[conDef->GetId()];
	}

private:
	std::map<const CCircuitDef*, SAvailInfo> allInfos;  // for external queries
	std::set<CCircuitDef*> all;
	std::set<CCircuitDef*> avail;
	std::vector<SAvailInfo> infos;  // sorted high-score first

	S scoreFunc;
	std::unordered_map<CCircuitDef::Id, std::vector<CCircuitDef*>> builderInfos;
};

template <typename T, typename S>
void CAvailList<T, S>::Init(const std::vector<CCircuitDef*>& builders, S func)
{
	scoreFunc = func;

	std::vector<SAvailInfo> sortedInfos;
	for (CCircuitDef* cdef : all) {
		SAvailInfo info;
		info.cdef = cdef;
		info.score = scoreFunc(cdef, info.data);
		sortedInfos.push_back(info);
		allInfos[cdef] = info;
	}
	// Higher scores first; the scoring function defines what the score means.
	auto compare = [](const SAvailInfo& e1, const SAvailInfo& e2) {
		return e1.score > e2.score;
	};
	std::sort(sortedInfos.begin(), sortedInfos.end(), compare);

	for (CCircuitDef const* bdef : builders) {
		for (const SAvailInfo& info : sortedInfos) {
			if (bdef->CanBuild(info.cdef)) {
				builderInfos[bdef->GetId()].push_back(info.cdef);
			}
		}
	}
}

template <typename T, typename S>
void CAvailList<T, S>::AddDefs(const std::set<CCircuitDef*>& buildDefs)
{
	std::set<CCircuitDef*> newDefs;
	std::set_intersection(all.begin(), all.end(),
						  buildDefs.begin(), buildDefs.end(),
						  std::inserter(newDefs, newDefs.begin()));
	if (newDefs.empty()) {
		return;
	}
	std::set<CCircuitDef*> diffDefs;
	std::set_difference(newDefs.begin(), newDefs.end(),
						avail.begin(), avail.end(),
						std::inserter(diffDefs, diffDefs.begin()));
	if (diffDefs.empty()) {
		return;
	}
	avail.insert(diffDefs.begin(), diffDefs.end());

	for (CCircuitDef* cdef : diffDefs) {
		infos.push_back(allInfos[cdef]);
	}

	// Keep the active candidates in descending score order.
	auto compare = [](const SAvailInfo& e1, const SAvailInfo& e2) {
		return e1.score > e2.score;
	};
	std::sort(infos.begin(), infos.end(), compare);
}

template <typename T, typename S>
void CAvailList<T, S>::RemoveDefs(const std::set<CCircuitDef*>& buildDefs)
{
	std::set<CCircuitDef*> oldDefs;
	std::set_intersection(all.begin(), all.end(),
						  buildDefs.begin(), buildDefs.end(),
						  std::inserter(oldDefs, oldDefs.begin()));
	if (oldDefs.empty()) {
		return;
	}
	std::set<CCircuitDef*> diffDefs;
	std::set_difference(avail.begin(), avail.end(),
						oldDefs.begin(), oldDefs.end(),
						std::inserter(diffDefs, diffDefs.begin()));
	std::swap(avail, diffDefs);

	auto it = infos.end();
	while (it > infos.begin()) {
		--it;
		auto search = oldDefs.find(it->cdef);
		if (search != oldDefs.end()) {
			it = infos.erase(it);
		}
	}
}

template <typename T, typename S>
const T* CAvailList<T, S>::GetAvailInfo(const CCircuitDef* cdef) const
{
	auto it = allInfos.find(cdef);
	return (it != allInfos.end()) ? &it->second.data : nullptr;
}

template <typename T, typename S>
template <typename F>
CCircuitDef* CAvailList<T, S>::GetBestDef(F filterFunc) const
{
	for (auto& info : infos) {
		if (filterFunc(info.cdef, info.data)) {
			return info.cdef;
		}
	}
	return nullptr;
}

template <typename T, typename S>
template <typename F>
CCircuitDef* CAvailList<T, S>::GetWorstDef(F filterFunc) const
{
	auto it = infos.rbegin();
	while (it != infos.rend()) {
		if (filterFunc(it->cdef, it->data)) {
			return it->cdef;
		}
		++it;
	}
	return nullptr;
}

} // namespace circuit

#endif // SRC_CIRCUIT_UTIL_AVAILLIST_H_
