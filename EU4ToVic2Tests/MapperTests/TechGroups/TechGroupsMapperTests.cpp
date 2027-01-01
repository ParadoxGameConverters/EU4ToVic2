#include "Configuration.h"
#include "TechGroups/TechGroupsMapper.h"
#include "gtest/gtest.h"

namespace
{
mappers::TechGroupsMapper loadTechGroups(const std::string& techGroups, const Configuration::HYBRIDMOD hybridMod)
{
	std::stringstream input(techGroups);
	theConfiguration.setHybridMod(hybridMod);
	mappers::TechGroupsMapper mapper(input);
	theConfiguration.setHybridMod(Configuration::HYBRIDMOD::None);
	return mapper;
}
constexpr auto muslimGroup = "muslim = { westernization = 6 hpm_westernization = 2 hpm_foreign_weapons = 0 hpm_foreign_artillery = 50 }";
} // namespace

TEST(Mappers_TechGroupsMapperTests, scoresAreFoundByTechGroup)
{
	std::stringstream input;
	input << "western = { westernization = 10 literacy = 9 industry = 8 }\n";
	input << "indian = { westernization = 4 literacy = 3 industry = 2 }\n";
	const mappers::TechGroupsMapper mapper(input);

	ASSERT_EQ(10, mapper.getWesternizationFromTechGroup("western"));
	ASSERT_EQ(9, mapper.getLiteracyFromTechGroup("western"));
	ASSERT_EQ(8, mapper.getIndustryFromTechGroup("western"));
	ASSERT_EQ(4, mapper.getWesternizationFromTechGroup("indian"));
	ASSERT_EQ(3, mapper.getLiteracyFromTechGroup("indian"));
	ASSERT_EQ(2, mapper.getIndustryFromTechGroup("indian"));
}

TEST(Mappers_TechGroupsMapperTests, unknownTechGroupScoresZero)
{
	std::stringstream input;
	const mappers::TechGroupsMapper mapper(input);

	ASSERT_EQ(0, mapper.getWesternizationFromTechGroup("martian"));
	ASSERT_EQ(0, mapper.getLiteracyFromTechGroup("martian"));
	ASSERT_EQ(0, mapper.getIndustryFromTechGroup("martian"));
}

TEST(Mappers_TechGroupsMapperTests, culturesShareWesternizationOfTheirTechGroup)
{
	std::stringstream input;
	input << "indian = { westernization = 4 cultures = { marathi } }\n";
	const mappers::TechGroupsMapper mapper(input);

	ASSERT_EQ(4, mapper.getWesternizationFromCulture("marathi"));
}

TEST(Mappers_TechGroupsMapperTests, unknownCulturesAreConsideredWesternized)
{
	// These are dynamic and neocultures, likely from the new world.
	std::stringstream input;
	const mappers::TechGroupsMapper mapper(input);

	ASSERT_EQ(10, mapper.getWesternizationFromCulture("croat_north_america_culture"));
}

TEST(Mappers_TechGroupsMapperTests, lastTechGroupWinsForRepeatedCulture)
{
	std::stringstream input;
	input << "indian = { westernization = 4 cultures = { marathi } }\n";
	input << "western = { westernization = 10 cultures = { marathi } }\n";
	const mappers::TechGroupsMapper mapper(input);

	ASSERT_EQ(10, mapper.getWesternizationFromCulture("marathi"));
}

TEST(Mappers_TechGroupsMapperTests, laggingCountriesGetForeignWeaponsButNoArtillery)
{
	const auto mapper = loadTechGroups(muslimGroup, Configuration::HYBRIDMOD::HPM);

	EXPECT_TRUE(mapper.hasForeignWeapons("muslim", 0));
	EXPECT_FALSE(mapper.hasForeignArtillery("muslim", 49.9));
}

TEST(Mappers_TechGroupsMapperTests, advancedCountriesGetForeignArtillery)
{
	const auto mapper = loadTechGroups(muslimGroup, Configuration::HYBRIDMOD::HPM);

	EXPECT_TRUE(mapper.hasForeignWeapons("muslim", 50));
	EXPECT_TRUE(mapper.hasForeignArtillery("muslim", 50));
}

TEST(Mappers_TechGroupsMapperTests, foreignReformsAreNotGivenOutsideHPM)
{
	const auto mapper = loadTechGroups(muslimGroup, Configuration::HYBRIDMOD::None);

	EXPECT_FALSE(mapper.hasForeignWeapons("muslim", 100));
	EXPECT_FALSE(mapper.hasForeignArtillery("muslim", 100));
}

TEST(Mappers_TechGroupsMapperTests, groupsWithoutForeignReformsDoNotGetThem)
{
	const auto mapper = loadTechGroups("indian = { westernization = 5 }", Configuration::HYBRIDMOD::HPM);

	EXPECT_FALSE(mapper.hasForeignWeapons("indian", 100));
	EXPECT_FALSE(mapper.hasForeignArtillery("indian", 100));
}
