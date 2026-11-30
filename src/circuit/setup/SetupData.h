/*
 * SetupData.h
 *
 *  Created on: Aug 10, 2014
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_STATIC_SETUPDATA_H_
#define SRC_CIRCUIT_STATIC_SETUPDATA_H_

#include "util/math/Region.h"

#include "Game/GameSetup.h"

#include <map>
#include <vector>

namespace springai {
	class Game;
}

namespace circuit {

class CCircuitAI;
class CAllyTeam;
class CMap;

// Parsed setup options, ally teams and start regions shared by the AI.
class CSetupData final {
public:
	using ModOptions = std::unordered_map<std::string, std::string>;
	using BoxMap = std::map<int, geom::CRegion*>;  // <start_box_id, box>
	using AllyMap = std::vector<CAllyTeam*>;

	CSetupData();
	~CSetupData();
	// Parse the engine's setup-script text for mod options, team assignments,
	// and starting regions. Region coordinates are converted to world units.
	// The resulting ally teams and regions are owned by this object.
	void ParseSetupScript(CCircuitAI* circuit, const char* setupScript);

	bool IsInitialized() const { return isInitialized; }
	// The automatic start-position capability check always returns false.
	// The parsed start-position type is still stored.
	bool CanChooseStartPos() const { return false/*startPosType == CGameSetup::StartPos_ChooseInGame*/; }

	// Returned objects are borrowed. allyTeamId must be a valid vector index.
	CAllyTeam* GetAllyTeam(int allyTeamId) { return allyTeams[allyTeamId]; }
	// A missing boxId inserts an empty map entry and returns nullptr.
	const geom::CRegion* GetStartBox(int boxId) { return boxes[boxId]; }

	const ModOptions& GetModOptions() const { return modoptions; }

private:
	void Init(AllyMap&& ats, BoxMap&& bm,
			  CGameSetup::StartPosType spt = CGameSetup::StartPosType::StartPos_ChooseInGame);
	BoxMap ReadStartBoxes(const std::string& script, CMap* map, springai::Game* game);

	bool isInitialized;
	CGameSetup::StartPosType startPosType;
	AllyMap allyTeams;  // owner
	BoxMap boxes;  // owner

	ModOptions modoptions;
};

} // namespace circuit

#endif // SRC_CIRCUIT_STATIC_SETUPDATA_H_
