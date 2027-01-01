#include "PopShapingRegion.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

mappers::PopShapingRegion::PopShapingRegion(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::PopShapingRegion::registerKeys()
{
	registerKeyword("pop_shaping", [this](std::istream& theStream) {
		const auto type = commonItems::getString(theStream);
		if (type == "vanilla")
			shapingType = ShapingType::vanilla_type;
		else if (type == "devPush")
			shapingType = ShapingType::dev_push_type;
		else if (type == "absolute")
			shapingType = ShapingType::absolute_type;
		else
			Log(LogLevel::Warning) << "Custom pop_shaping " << type << " is not a valid type, using Vanilla";
	});
	registerKeyword("provinces", [this](std::istream& theStream) {
		const auto& provinceIDs = commonItems::getInts(theStream);
		provinces.insert(provinceIDs.begin(), provinceIDs.end());
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
