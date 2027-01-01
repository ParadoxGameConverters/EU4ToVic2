#include "ProvinceMapping.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"
#include <algorithm>

mappers::ProvinceMapping::ProvinceMapping(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::ProvinceMapping::registerKeys()
{
	registerKeyword("eu4", [this](const std::string& unused, std::istream& theStream) {
		eu4Provinces.insert(commonItems::singleInt(theStream).getInt());
	});
	registerKeyword("v2", [this](const std::string& unused, std::istream& theStream) {
		const auto vic2Province = commonItems::singleInt(theStream).getInt();
		if (std::ranges::find(vic2Provinces, vic2Province) == vic2Provinces.end())
			vic2Provinces.push_back(vic2Province);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
