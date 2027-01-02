#include "IndustryDefinesMapper.h"
#include "CommonRegexes.h"
#include "Configuration.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <algorithm>

mappers::IndustryDefinesMapper::IndustryDefinesMapper()
{
	Log(LogLevel::Info) << "Parsing industry defines.";
	registerKeys();
	parseFile("configurables/industry_defines.txt");
	clearRegisteredKeywords();
}

mappers::IndustryDefinesMapper::IndustryDefinesMapper(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::IndustryDefinesMapper::registerKeys()
{
	registerKeyword("dev_push_strength", [this](std::istream& theStream) {
		devPushStrength = std::max(commonItems::getDouble(theStream), 0.0);
	});
	registerKeyword("max_factories_per_million", [this](std::istream& theStream) {
		maxFactoriesPerMillion = std::max(commonItems::getDouble(theStream), 0.0);
	});
	registerKeyword("max_industrial_countries", [this](std::istream& theStream) {
		maxIndustrialCountries = std::max(commonItems::getInt(theStream), 0);
	});
	registerKeyword(theConfiguration.isHpmEnabled() ? "hpm_machine_parts_technologies" : "machine_parts_technologies", [this](std::istream& theStream) {
		const auto& technologies = commonItems::getStrings(theStream);
		machinePartsTechnologies = std::set(technologies.begin(), technologies.end());
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
