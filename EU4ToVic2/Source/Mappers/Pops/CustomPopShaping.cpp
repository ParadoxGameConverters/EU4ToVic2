#include "CustomPopShaping.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "PopShapingRegions.h"

mappers::CustomPopShaping::CustomPopShaping(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::CustomPopShaping::loadFile(const std::filesystem::path& fileName)
{
	registerKeys();
	parseFile(fileName);
	clearRegisteredKeywords();
}

void mappers::CustomPopShaping::registerKeys()
{
	if (theConfiguration.isHpmEnabled())
		registerKeyword("HPM", [this](std::istream& theStream) {
			popShapeTypes = PopShapingRegions(theStream).getPopShapeTypes();
		});
	else
		registerKeyword("vanilla", [this](std::istream& theStream) {
			popShapeTypes = PopShapingRegions(theStream).getPopShapeTypes();
		});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

mappers::ShapingType mappers::CustomPopShaping::getPopShapeType(int provinceID) const
{
	if (const auto type = popShapeTypes.find(provinceID); type != popShapeTypes.end())
	{
		return type->second;
	}

	Log(LogLevel::Warning) << "Custom pop_shaping for Province " << provinceID << " is not set correctly, switching to Vanilla";
	return ShapingType::vanilla_type;
}