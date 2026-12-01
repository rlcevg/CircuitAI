/*
 * SpringCallback.h
 *
 *  Created on: Nov 8, 2019
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_SPRING_SPRINGCALLBACK_H_
#define SRC_CIRCUIT_SPRING_SPRINGCALLBACK_H_

#include "OOAICallback.h"  // C++ wrapper

#include <vector>

struct SSkirmishAICallback;

namespace circuit {

// Combines the generated C++ callback with direct C calls for queries where
// this class reuses buffers or needs a count without allocating wrappers.
// Neither callback pointer is owned here; Init supplies the direct callback.
class COOAICallback final {
public:
	COOAICallback(springai::OOAICallback* clb);
	~COOAICallback();

	void Init(const struct SSkirmishAICallback* clb);

	springai::Debug*    GetDebug()    const { return callback->GetDebug(); }
	springai::DataDirs* GetDataDirs() const { return callback->GetDataDirs(); }
	springai::File*     GetFile()     const { return callback->GetFile(); }

	springai::Economy* GetEconomy() const { return callback->GetEconomy(); }
	springai::Map*     GetMap()     const { return callback->GetMap(); }
	springai::Mod*     GetMod()     const { return callback->GetMod(); }
	springai::Resource* GetResourceByName(const char* resourceName) const {
		return callback->GetResourceByName(resourceName);
	}

	int GetEnemyTeamSize() const;

	std::vector<springai::Unit*> GetTeamUnits() const { return callback->GetTeamUnits(); }

	// These queries reuse scratch vectors; a later query on this object may
	// overwrite their contents. Unit-pointer results contain generated wrappers
	// that callers must delete or transfer to an owner before losing them.
	// For *In queries, pos and radius use world units. spherical selects 3D
	// distance when true, X/Z distance when false; the engine includes each
	// unit's radius in the test.
	const std::vector<springai::Unit*>& GetFriendlyUnits();
	const std::vector<springai::Unit*>& GetFriendlyUnitsIn(const springai::AIFloat3& pos, float radius, bool spherical = true);
	bool IsFriendlyUnitsIn(const springai::AIFloat3& pos, float radius, bool spherical = true) const;
	const std::vector<int>& GetFriendlyUnitIdsIn(const springai::AIFloat3& pos, float radius, bool spherical = true);

	// The ordinary engine callbacks require direct line of sight. Enabling
	// engine cheats bypasses that sensor check.
	const std::vector<springai::Unit*>& GetEnemyUnits();
	const std::vector<springai::Unit*>& GetEnemyUnitsIn(const springai::AIFloat3& pos, float radius, bool spherical = true);
	bool IsEnemyUnitsIn(const springai::AIFloat3& pos, float radius, bool spherical = true) const;
	const std::vector<int>& GetEnemyUnitIdsIn(const springai::AIFloat3& pos, float radius, bool spherical = true);

	const std::vector<springai::Unit*>& GetNeutralUnits();
	const std::vector<springai::Unit*>& GetNeutralUnitsIn(const springai::AIFloat3& pos, float radius, bool spherical = true);
	bool IsNeutralUnitsIn(const springai::AIFloat3& pos, float radius, bool spherical = true) const;

	std::vector<springai::Unit*> GetSelectedUnits() const { return callback->GetSelectedUnits(); }

	springai::UnitDef* GetUnitDefByName(const char* unitName) const { return callback->GetUnitDefByName(unitName); }
	std::vector<springai::UnitDef*> GetUnitDefs() const { return callback->GetUnitDefs(); }
	std::vector<springai::WeaponDef*> GetWeaponDefs() const { return callback->GetWeaponDefs(); }

	std::vector<springai::Feature*> GetFeatures() const { return callback->GetFeatures(); }
	std::vector<springai::Feature*> GetFeaturesIn(const springai::AIFloat3& pos, float radius, bool spherical = true) const {
		return callback->GetFeaturesIn(pos, radius, spherical);
	}
	bool IsFeatures() const;
	bool IsFeaturesIn(const springai::AIFloat3& pos, float radius, bool spherical = true) const;

	// Thin direct-C queries avoid constructing a wrapper for each lookup.
	int Unit_GetDefId(int unitId) const;
	bool Unit_HasCommands(int unitId) const;

	bool Feature_IsResurrectable(int featureId) const;

	bool UnitDef_HasYardMap(int unitDefId) const;

private:
	const struct SSkirmishAICallback* sAICallback;
	springai::OOAICallback* callback;
	int skirmishAIId;

	std::vector<int> unitIds;
	std::vector<springai::Unit*> units;
};

} // namespace circuit

#endif // SRC_CIRCUIT_SPRING_SPRINGCALLBACK_H_
