#include "Configuration.h"
#include "TechGroups/TechGroups.h"
#include "gmock/gmock-matchers.h"
#include "gtest/gtest.h"
using testing::UnorderedElementsAre;

TEST(Mappers_TechGroupsTests, scoresDefaultToFive)
{
	std::stringstream input;
	const mappers::TechGroups techGroups(input);

	ASSERT_EQ(5, techGroups.getWesternization());
	ASSERT_EQ(5, techGroups.getLiteracyBoost());
	ASSERT_EQ(5, techGroups.getIndustry());
	ASSERT_TRUE(techGroups.getCultures().empty());
}

TEST(Mappers_TechGroupsTests, scoresCanBeLoaded)
{
	theConfiguration.setHybridMod(Configuration::HYBRIDMOD::None);
	std::stringstream input;
	input << "westernization = 1\n";
	input << "literacy = 2\n";
	input << "industry = 3\n";
	input << "cultures = { croat serb }\n";
	input << "hpm_westernization = 9\n";
	input << "hpm_cultures = { bosniak }\n";
	const mappers::TechGroups techGroups(input);

	ASSERT_EQ(1, techGroups.getWesternization());
	ASSERT_EQ(2, techGroups.getLiteracyBoost());
	ASSERT_EQ(3, techGroups.getIndustry());
	ASSERT_THAT(techGroups.getCultures(), UnorderedElementsAre("croat", "serb"));
}

TEST(Mappers_TechGroupsTests, HPMOverridesWesternizationAndCultures)
{
	theConfiguration.setHybridMod(Configuration::HYBRIDMOD::HPM);
	std::stringstream input;
	input << "westernization = 1\n";
	input << "cultures = { croat serb }\n";
	input << "hpm_westernization = 9\n";
	input << "hpm_cultures = { bosniak }\n";
	const mappers::TechGroups techGroups(input);
	theConfiguration.setHybridMod(Configuration::HYBRIDMOD::None);

	ASSERT_EQ(9, techGroups.getWesternization());
	ASSERT_THAT(techGroups.getCultures(), UnorderedElementsAre("bosniak"));
}
