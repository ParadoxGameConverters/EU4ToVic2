#include "MappingChecker.h"
#include "../../EU4World/World.h"
#include "../../Mappers/CultureMapper/CultureMapper.h"
#include "../../Mappers/ReligionMapper/ReligionMapper.h"
#include "CultureGroups/Culture.h"
#include "CultureGroups/CultureGroup.h"
#include "Log.h"

void V2::MappingChecker::check(const EU4::World& sourceWorld, const mappers::ReligionMapper& religionMapper, const mappers::CultureMapper& cultureMapper) const
{
	Log(LogLevel::Info) << "-> Checking all Cultures Mapped";
	checkAllEU4CulturesMapped(sourceWorld, cultureMapper);
	Log(LogLevel::Info) << "-> Checking all Religions Mapped";
	checkAllEU4ReligionsMapped(sourceWorld, religionMapper);
}

void V2::MappingChecker::checkAllEU4ReligionsMapped(const EU4::World& sourceWorld, const mappers::ReligionMapper& religionMapper)
{
	for (const auto& EU4Religion: sourceWorld.getReligions().getAllReligions())
	{
		if (!religionMapper.getVic2Religion(EU4Religion))
		{
			Log(LogLevel::Warning) << "No religion mapping for EU4 religion " << EU4Religion;
		}
	}
}

void V2::MappingChecker::checkAllEU4CulturesMapped(const EU4::World& sourceWorld, const mappers::CultureMapper& cultureMapper)
{
	for (const auto& cultureGroupItr: sourceWorld.getCultureGroupsMapper()->getCultureGroupsMap())
	{
		for (const auto& cultureItr: cultureGroupItr.second->getCultures())
		{
			if (cultureItr.second->isNeoCulture())
				continue; // no mapping for these.

			const auto& matched = cultureMapper.cultureMatch(sourceWorld.getRegions(), cultureItr.first, "", 0, "");
			if (!matched)
			{
				Log(LogLevel::Warning) << "No Vic2 culture mapping for EU4 culture " << cultureItr.first;
			}
		}
	}
}
