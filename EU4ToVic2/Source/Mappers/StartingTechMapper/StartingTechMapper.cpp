#include "StartingTechMapper.h"
#include "Log.h"
#include "ParserHelpers.h"

mappers::StartingTechMapper::StartingTechMapper()
{
	Log(LogLevel::Info) << "Parsing starting techs.";
	registerKeys();
	parseFile("configurables/starting_technologies.txt");
	clearRegisteredKeywords();
}

mappers::StartingTechMapper::StartingTechMapper(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::StartingTechMapper::registerKeys()
{
	registerKeyword("tech", [this](const std::string& techGroup, std::istream& theStream) {
		const StartingTech startingTech(theStream);
		startingTechs.emplace_back(startingTech);
	});
	registerRegex("[a-zA-Z0-9\\_.:]+", commonItems::ignoreItem);
}

std::vector<std::string> mappers::StartingTechMapper::getTechsForGroupAndScore(const std::string& group, const double score) const
{
	std::vector<std::string> toReturn;
	for (const auto& tech: startingTechs)
		if (tech.getGroup() == group && score >= tech.getScore())
			toReturn.emplace_back(tech.getName());
	return toReturn;
}
