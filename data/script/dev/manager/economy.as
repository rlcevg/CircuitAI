#include "../../define.as"


// Economy-manager hooks. This profile leaves unit and save/load hooks empty;
// AiUpdateEconomy supplies the resource-state flags used by native managers.
namespace Economy {

// To not reset army requirement on factory switch, @see Factory::AiIsSwitchAllowed
bool isSwitchAssist = false;

void AiUnitAdded(CCircuitUnit@ unit, Unit::UseAs usage)
{
}

void AiUnitRemoved(CCircuitUnit@ unit, Unit::UseAs usage)
{
}

void AiLoad(IStream& istream)
{
}

void AiSave(OStream& ostream)
{
}

/*
 * struct SResourceInfo {
 *   const float current;
 *   const float storage;
 *   const float pull;
 *   const float income;
 * }
 */
// current/storage are amounts, while income/pull are the reported resource
// flow rates. These thresholds are heuristics, not engine guarantees that a
// particular order can be paid for.
void AiUpdateEconomy()
{
	const SResourceInfo@ metal = aiEconomyMgr.metal;
	const SResourceInfo@ energy = aiEconomyMgr.energy;
	aiEconomyMgr.isMetalEmpty = metal.current < metal.storage * 0.2f;
	aiEconomyMgr.isMetalFull = metal.current > metal.storage * 0.8f;
	aiEconomyMgr.isEnergyEmpty = energy.current < energy.storage * 0.2f;
	// Use a lower energy threshold for stalling when metal is already scarce.
	if (aiEconomyMgr.isMetalEmpty) {
		aiEconomyMgr.isEnergyStalling = aiEconomyMgr.isEnergyEmpty
			|| ((energy.income < energy.pull) && (energy.current < energy.storage * 0.6f));
	} else {
		aiEconomyMgr.isEnergyStalling = aiEconomyMgr.isEnergyEmpty
			|| ((energy.income < energy.pull) && (energy.current < energy.storage * 0.7f));
	}
	// NOTE: Default energy-to-metal conversion TeamRulesParam "mmLevel" = 0.75
	aiEconomyMgr.isEnergyFull = energy.current > energy.storage * 0.88f;

	isSwitchAssist = isSwitchAssist && aiFactoryMgr.isAssistRequired;
	aiFactoryMgr.isAssistRequired = isSwitchAssist
		|| ((metal.current > metal.storage * 0.2f) && !aiEconomyMgr.isEnergyStalling);
}

}  // namespace Economy
