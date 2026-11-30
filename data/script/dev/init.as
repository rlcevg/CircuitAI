#include "../common.as"
#include "../unit.as"


namespace Init {

// Runs during AI initialization before the main behavior script. Return the
// game's armor/category mapping and the names of JSON parts to load for the
// selected profile. The map_waterislava option tells terrain analysis whether
// to treat water as harmful.
SInitInfo AiInit()
{
	AiLog("dev AngelScript Rules!");

	dictionary@ mo = aiSetupMgr.GetModOptions();
	aiSetupMgr.SetWaterHarmful(string(mo["map_waterislava"]) == "1");

	SInitInfo data;
	data.armor = InitArmordef();
	data.category = InitCategories();
	@data.profile = @(array<string> = {"behaviour", "block_map", "build_chain", "commander", "economy", "factory", "response"});
	return data;
}

}
