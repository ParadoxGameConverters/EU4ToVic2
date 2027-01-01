#include "StartingTechMapper/StartingTechMapper.h"
#include "gmock/gmock-matchers.h"
#include "gtest/gtest.h"
using testing::ElementsAre;

TEST(Mappers_StartingTechMapperTests, techsAreGivenByGroupAndScore)
{
	std::stringstream input;
	input << "tech = { group = army name = flintlock_rifles score = -1 }\n";
	input << "tech = { group = army name = bronze_muzzle_loaded_artillery score = 0.2 }\n";
	input << "tech = { group = army name = military_staff_system score = 0.8 }\n";
	input << "tech = { group = navy name = clipper_design score = -1 }\n";
	const mappers::StartingTechMapper mapper(input);

	ASSERT_THAT(mapper.getTechsForGroupAndScore("army", 0.2), ElementsAre("flintlock_rifles", "bronze_muzzle_loaded_artillery"));
	ASSERT_THAT(mapper.getTechsForGroupAndScore("navy", 1), ElementsAre("clipper_design"));
}

TEST(Mappers_StartingTechMapperTests, unknownGroupHasNoTechs)
{
	std::stringstream input;
	input << "tech = { group = army name = flintlock_rifles score = -1 }\n";
	const mappers::StartingTechMapper mapper(input);

	ASSERT_TRUE(mapper.getTechsForGroupAndScore("culture", 1).empty());
}
