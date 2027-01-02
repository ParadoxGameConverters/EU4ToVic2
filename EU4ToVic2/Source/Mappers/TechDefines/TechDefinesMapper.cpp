#include "TechDefinesMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <algorithm>

mappers::TechDefinesMapper::TechDefinesMapper()
{
	Log(LogLevel::Info) << "Parsing tech defines.";
	registerKeys();
	parseFile("configurables/tech_defines.txt");
	clearRegisteredKeywords();
}

mappers::TechDefinesMapper::TechDefinesMapper(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::TechDefinesMapper::registerKeys()
{
	registerKeyword("major_country_share", [this](std::istream& theStream) {
		majorCountryShare = std::clamp(commonItems::getDouble(theStream), 0.0, 1.0);
	});
	registerKeyword("minor_country_ceiling", [this](std::istream& theStream) {
		minorCountryCeiling = std::clamp(commonItems::getDouble(theStream), -1.0, 1.0);
	});
	registerKeyword("great_power_bonus", [this](std::istream& theStream) {
		greatPowerBonus = std::max(commonItems::getDouble(theStream), 0.0);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
