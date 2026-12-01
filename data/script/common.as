namespace Side {

/*
 * Register factions
 */
TypeMask ARMADA = aiSideMasker.GetTypeMask("armada");
TypeMask CORTEX = aiSideMasker.GetTypeMask("cortex");
// TypeMask LEGION = aiSideMasker.GetTypeMask("legion");  // requires proper default values in config, or won't initialize

}  // namespace Side

namespace Init {

// Game category names describe which targets the AI treats as air, surface,
// underwater, undesirable or desirable. They must match this game's data.
SCategoryInfo InitCategories()
{
	SCategoryInfo category;
	category.air   = "VTOL NOTSUB";
	category.land  = "SURFACE NOTSUB";
	category.water = "UNDERWATER NOTHOVER";
	category.bad   = "MINE";
	category.good  = "";
	return category;
}

// Build armor-type ID lists used to estimate weapon damage against each layer.
// This table describes the expected game data, not a query of its current IDs.
SArmorInfo InitArmordef()
{
	// NOTE: Keep these names in sync with the game's armor definitions. The list
	//       is intentionally unsorted, as in bar.sdd/gamedata/armordefs.lua.
	//       Sorting it and then inserting "default" at index zero replicates the
	//       engine's string<=>int assignment, so the list itself must not
	//       include the "default" keyword.
	array<string> armors = {
		"commanders",
		"scavboss",
		"indestructable",
		"crawlingbombs",
		"walls",
		"standard",
		"space",
		"mines",
		"nanos",
		"vtol",
		"shields",
		"lboats",
		"hvyboats",
		"subs",
		"raptor"
	};
	armors.sortAsc();
	armors.insertAt(0, "default");

	dictionary armorTypes;
	for (uint i = 0; i < armors.length(); ++i) {
		armorTypes[armors[i]] = i;
	}

	array<string> airTypes = {"vtol"};
	array<string> surfaceTypes = {"default"};
	array<string> waterTypes = {"subs"};

	SArmorInfo armor;
	for (uint i = 0; i < airTypes.length(); ++i) {
		armor.AddAir(int(armorTypes[airTypes[i]]));
	}
	for (uint i = 0; i < surfaceTypes.length(); ++i) {
		armor.AddSurface(int(armorTypes[surfaceTypes[i]]));
	}
	for (uint i = 0; i < waterTypes.length(); ++i) {
		armor.AddWater(int(armorTypes[waterTypes[i]]));
	}
	return armor;
}

}  // namespace Init
