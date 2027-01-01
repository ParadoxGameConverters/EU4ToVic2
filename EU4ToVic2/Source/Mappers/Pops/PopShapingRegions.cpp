#include "PopShapingRegions.h"
#include "CommonRegexes.h"

mappers::PopShapingRegions::PopShapingRegions(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::PopShapingRegions::registerKeys()
{
	registerRegex(commonItems::catchallRegex, [this](const std::string& unused, std::istream& theStream) {
		const PopShapingRegion region(theStream);
		for (const auto& province: region.getProvinces())
			popShapeTypes.emplace(province, region.getShapingType());
	});
}
