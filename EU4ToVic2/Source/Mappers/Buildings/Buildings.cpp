#include "Buildings.h"
#include "CommonRegexes.h"
#include "Configuration.h"
#include "OSCompatibilityLayer.h"
#include "ParserHelpers.h"

mappers::Buildings::Buildings()
{
	registerKeys();

	for (const auto& filename: commonItems::GetAllFilesInFolder(theConfiguration.getEU4Path() / "common/buildings"))
		parseFile(theConfiguration.getEU4Path() / "common/buildings" / filename);

	for (const auto& mod: theConfiguration.getMods())
		for (const auto& filename: commonItems::GetAllFilesInFolder(mod.path / "common/buildings"))
			parseFile(mod.path / "common/buildings" / filename);

	clearRegisteredKeywords();
}

mappers::Buildings::Buildings(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::Buildings::registerKeys()
{
	registerRegex("[a-zA-Z0-9_]+", [this](const std::string& buildingName, std::istream& theStream) {
		const Building building(theStream);
		buildings.insert_or_assign(buildingName, building); // Mods override vanilla.
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

double mappers::Buildings::getCost(const std::string& buildingName) const
{
	const auto& building = buildings.find(buildingName);
	if (building == buildings.end())
		return 0;
	// Manufactories without a cost of their own cost as much as the generic one.
	if (building->second.getCost() <= 0 && building->second.isManufactory() && buildings.contains("manufactory"))
		return buildings.at("manufactory").getCost();
	return building->second.getCost();
}

bool mappers::Buildings::isManufactory(const std::string& buildingName) const
{
	const auto& building = buildings.find(buildingName);
	return building != buildings.end() && building->second.isManufactory();
}
