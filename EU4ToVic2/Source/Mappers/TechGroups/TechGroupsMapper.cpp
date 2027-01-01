#include "TechGroupsMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "TechGroups.h"

mappers::TechGroupsMapper::TechGroupsMapper()
{
	Log(LogLevel::Info) << "Parsing technology groups.";
	registerKeys();
	parseFile("configurables/tech_groups.txt");
	clearRegisteredKeywords();
}

mappers::TechGroupsMapper::TechGroupsMapper(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::TechGroupsMapper::registerKeys()
{
	registerRegex(commonItems::catchallRegex, [this](const std::string& techGroup, std::istream& theStream) {
		const TechGroups techGroups(theStream);

		westernizations[techGroup] = techGroups.getWesternization();
		if (techGroups.getForeignWeaponsProgress())
			foreignWeapons[techGroup] = *techGroups.getForeignWeaponsProgress();
		if (techGroups.getForeignArtilleryProgress())
			foreignArtillery[techGroup] = *techGroups.getForeignArtilleryProgress();
		literacies[techGroup] = techGroups.getLiteracyBoost();
		industries[techGroup] = techGroups.getIndustry();
		for (const auto& culture: techGroups.getCultures())
		{
			const auto& culWestItr = cultureWesternization.find(culture);
			if (culWestItr != cultureWesternization.end())
				Log(LogLevel::Warning) << "Culture: " << culture << " already has a westernization score of " << culWestItr->second << "! Overriding with "
											  << techGroups.getWesternization() << ".";
			cultureWesternization[culture] = techGroups.getWesternization();
		}
	});
}

int mappers::TechGroupsMapper::getWesternizationFromTechGroup(const std::string& techGroupName) const
{
	const auto& techGroup = westernizations.find(techGroupName);
	if (techGroup != westernizations.end())
		return techGroup->second;
	Log(LogLevel::Warning) << "Unknown tech group: " << techGroupName;
	return 0;
}

bool mappers::TechGroupsMapper::hasForeignWeapons(const std::string& techGroupName, const double progress) const
{
	const auto& required = foreignWeapons.find(techGroupName);
	return required != foreignWeapons.end() && progress >= required->second;
}

bool mappers::TechGroupsMapper::hasForeignArtillery(const std::string& techGroupName, const double progress) const
{
	const auto& required = foreignArtillery.find(techGroupName);
	return required != foreignArtillery.end() && progress >= required->second;
}

int mappers::TechGroupsMapper::getIndustryFromTechGroup(const std::string& techGroupName) const
{
	const auto& industryItr = industries.find(techGroupName);
	if (industryItr != industries.end())
		return industryItr->second;
	Log(LogLevel::Warning) << "Unknown tech group: " << techGroupName;
	return 0;
}

int mappers::TechGroupsMapper::getWesternizationFromCulture(const std::string& culture) const
{
	const auto& westItr = cultureWesternization.find(culture);
	if (westItr != cultureWesternization.end())
		return westItr->second;
	// dynamic and neocultures will not have defined westernizations. Always return 10 for unknowns as they are in new world and likely civilized.
	return 10;
}

int mappers::TechGroupsMapper::getLiteracyFromTechGroup(const std::string& techGroupName) const
{
	const auto& techGroup = literacies.find(techGroupName);
	if (techGroup != literacies.end())
		return techGroup->second;
	Log(LogLevel::Warning) << "Unknown tech group: " << techGroupName;
	return 0;
}
