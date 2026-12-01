/*
 * InfluenceMap.h
 *
 *  Created on: Oct 20, 2019
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_TERRAIN_INFLUENCEMAP_H_
#define SRC_CIRCUIT_TERRAIN_INFLUENCEMAP_H_

#include "unit/enemy/EnemyUnit.h"

#include <vector>
#ifdef DEBUG_VIS
#include <stdint.h>
#endif

namespace springai {
	class AIFloat3;
	class Feature;
}

namespace circuit {

#define INFL_BASE		0.f
#define INFL_EPS		0.01f
#define INFL_SAFE		2.f

class CEnemyManager;
class CMapManager;
class CAllyUnit;
class IMainJob;

// A coarse grid for estimating local enemy and friendly strength. Influence
// fades with distance from each contributing unit. Unarmed friendly units
// contribute only if they cannot fly and only to the defensive layer.
// The grid uses cells four terrain sectors wide in each direction.
class CInfluenceMap final {
public:
	CInfluenceMap(CMapManager* manager);
	~CInfluenceMap();

	void ReadConfig();
	// Start rebuilding the inactive grid. A worker paints the hostile contact
	// snapshot. A game-thread job adds friendly units and publishes the grid.
	void EnqueueUpdate();
	bool IsUpdating() const { return isUpdating; }

	// Positions must map to a valid cell. The combined influence is ally minus
	// enemy influence; positive values favor allies and negative values enemies.
	float GetEnemyInflAt(const springai::AIFloat3& position) const;
	float GetAllyInflAt(const springai::AIFloat3& position) const;
	// Defensive influence counts stationary attackers and unarmed non-flying
	// friendly units. Combined influence uses the separate ally and enemy layers.
	float GetAllyDefendInflAt(const springai::AIFloat3& position) const;
	float GetInfluenceAt(const springai::AIFloat3& position) const;

	int Pos2Index(const springai::AIFloat3& pos) const;

private:
	struct SInfluenceData {
		FloatVec enemyInfl;
		FloatVec allyInfl;
		FloatVec allyDefendInfl;
		FloatVec influence;
//		FloatVec tension;
//		FloatVec vulnerability;
//		FloatVec featureInfl;
	};

	CMapManager* manager;

	int GetUnitRange(CAllyUnit* u) const;

	void AddMobileArmed(CAllyUnit* u);
	void AddStaticArmed(CAllyUnit* u);
	void AddUnarmed(CAllyUnit* u);
	void AddEnemy(const SEnemyData& e);
//	void AddFeature(springai::Feature* f);
	inline void PosToXZ(const springai::AIFloat3& pos, int& x, int& z) const;

	void Prepare(SInfluenceData& inflData);
	std::shared_ptr<IMainJob> Update(CEnemyManager* enemyMgr);
	void Apply();
	void SwapBuffers();
	SInfluenceData* GetNextInflData() {
		return (pInflData.load() == &inflData0) ? &inflData1 : &inflData0;
	}

	int squareSize;
	int width;
	int height;
	int mapSize;

//	float vulnMax;

	// Double buffer for threading. The worker fills enemy influence in the
	// inactive buffer; the game job adds friendly influence and publishes it
	// after computing the difference.
	SInfluenceData inflData0, inflData1;
	std::atomic<SInfluenceData*> pInflData;
	float* drawEnemyInfl;
	float* drawAllyInfl;
	float* drawAllyDefendInfl;
	float* drawInfluence;
//	float* drawTension;
//	float* drawVulnerability;
//	float* drawFeatureInfl;
	bool isUpdating;

	float* enemyInfl;
	float* allyInfl;
	float* allyDefendInfl;
	float* influence;
//	float* tension;
//	float* vulnerability;
//	float* featureInfl;

	float rangeScale = 1.f;  // thread var
	float defRadius = 0.f;

#ifdef DEBUG_VIS
private:
	std::vector<std::pair<uint32_t, float*>> sdlWindows;
	bool isWidgetDrawing = false;
	bool isWidgetPrinting = false;
	void UpdateVis();
public:
	void ToggleSDLVis();
	void ToggleWidgetDraw();
	void ToggleWidgetPrint();
	void SetMaxThreat(float maxThreat);
#endif
};

} // namespace circuit

#endif // SRC_CIRCUIT_TERRAIN_INFLUENCEMAP_H_
