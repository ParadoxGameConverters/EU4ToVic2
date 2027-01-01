#include "SuperGroupMapper/SuperGroupMapper.h"
#include "gtest/gtest.h"

TEST(Mappers_SuperGroupMapperTests, superRegionsBelongToTheirGroup)
{
	std::stringstream input;
	input << "old_world = { europe_superregion = { assimilation = 1 } }\n";
	input << "new_world = { north_america_superregion = { assimilation = 2 } }\n";
	const mappers::SuperGroupMapper mapper(input);

	ASSERT_EQ("old_world", *mapper.getGroupForSuperRegion("europe_superregion"));
	ASSERT_EQ("new_world", *mapper.getGroupForSuperRegion("north_america_superregion"));
	ASSERT_FALSE(mapper.getGroupForSuperRegion("atlantis_superregion"));
}

TEST(Mappers_SuperGroupMapperTests, assimilationFactorFollowsTheRate)
{
	std::stringstream input;
	input << "new_world = {\n";
	input << "\tnorth_america_superregion = { assimilation = 2 }\n";
	input << "\tsouth_america_superregion = { assimilation = 0 }\n";
	input << "}\n";
	const mappers::SuperGroupMapper mapper(input);

	ASSERT_NEAR(0.0051, mapper.getAssimilationFactor("north_america_superregion"), 0.00001); // (1 - 0.7^2) / 100
	ASSERT_NEAR(0, mapper.getAssimilationFactor("south_america_superregion"), 0.00001);
}

TEST(Mappers_SuperGroupMapperTests, unknownSuperRegionAssimilatesAtRateOne)
{
	std::stringstream input;
	const mappers::SuperGroupMapper mapper(input);

	ASSERT_NEAR(0.003, mapper.getAssimilationFactor("atlantis_superregion"), 0.00001); // (1 - 0.7) / 100
}
