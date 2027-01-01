#include "StartingInventionMapper/StartingInventionMapper.h"
#include "gmock/gmock-matchers.h"
#include "gtest/gtest.h"
using testing::UnorderedElementsAre;

TEST(Mappers_StartingInventionMapperTests, inventionsAreFoundForKnownTechs)
{
	std::stringstream input;
	input << "flintlock_rifle_armament = { limit = { flintlock_rifles = 1 } }\n";
	input << "post_napoleonic_army_doctrine = { limit = { post_napoleonic_thought = 1 } }\n";
	input << "army_warfighting = { limit = { post_napoleonic_thought = 1 } }\n";
	input << "ironclads = { limit = { iron_steamers = 1 } }\n";
	const mappers::StartingInventionMapper mapper(input);

	ASSERT_THAT(mapper.getInventionsForTechs({"flintlock_rifles", "post_napoleonic_thought"}),
		 UnorderedElementsAre("flintlock_rifle_armament", "post_napoleonic_army_doctrine", "army_warfighting"));
}

TEST(Mappers_StartingInventionMapperTests, noTechsMeansNoInventions)
{
	std::stringstream input;
	input << "flintlock_rifle_armament = { limit = { flintlock_rifles = 1 } }\n";
	const mappers::StartingInventionMapper mapper(input);

	ASSERT_TRUE(mapper.getInventionsForTechs({}).empty());
}
