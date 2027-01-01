#include "Configuration.h"
#include "ReligiousGroups/ReligiousGroups.h"
#include "gtest/gtest.h"

TEST(Mappers_ReligiousGroupsTests, groupsCanBeLoaded)
{
	theConfiguration.setHybridMod(Configuration::HYBRIDMOD::None);
	std::stringstream input;
	input << "christian = { catholic = { icon = 1 } }\n";
	input << "muslim = { sunni = { icon = 2 } }\n";
	const mappers::ReligiousGroups groups(input);

	ASSERT_EQ(2, groups.getReligiousGroupsMap().size());
	ASSERT_TRUE(groups.getReligiousGroupsMap().contains("christian"));
	ASSERT_TRUE(groups.getReligiousGroupsMap().contains("muslim"));
}

TEST(Mappers_ReligiousGroupsTests, HPMGroupsAreSkippedInVanilla)
{
	theConfiguration.setHybridMod(Configuration::HYBRIDMOD::None);
	std::stringstream input;
	input << "christian = { hpm = no }\n";
	input << "hpm_group = { hpm = yes }\n";
	const mappers::ReligiousGroups groups(input);

	ASSERT_EQ(1, groups.getReligiousGroupsMap().size());
	ASSERT_TRUE(groups.getReligiousGroupsMap().contains("christian"));
}

TEST(Mappers_ReligiousGroupsTests, HPMSkipsOrRenamesGroups)
{
	theConfiguration.setHybridMod(Configuration::HYBRIDMOD::HPM);
	std::stringstream input;
	input << "christian = { hpm = no }\n";
	input << "hpm_group = { hpm = yes }\n";
	input << "old_name = { hpm = new_name }\n";
	const mappers::ReligiousGroups groups(input);
	theConfiguration.setHybridMod(Configuration::HYBRIDMOD::None);

	ASSERT_EQ(2, groups.getReligiousGroupsMap().size());
	ASSERT_TRUE(groups.getReligiousGroupsMap().contains("hpm_group"));
	ASSERT_TRUE(groups.getReligiousGroupsMap().contains("new_name"));
}
