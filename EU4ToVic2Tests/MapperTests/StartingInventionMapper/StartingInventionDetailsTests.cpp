#include "StartingInventionMapper/StartingInventionDetails.h"
#include "gtest/gtest.h"

TEST(Mappers_StartingInventionDetailsTests, requiredTechIsFound)
{
	std::stringstream input;
	input << "flintlock_rifles = 1\n";
	const mappers::StartingInventionDetails details(input);

	ASSERT_EQ("flintlock_rifles", details.getTechName());
}

TEST(Mappers_StartingInventionDetailsTests, conditionsThatAreNotTechsAreIgnored)
{
	std::stringstream input;
	input << "flintlock_rifles = 1\n";
	input << "year = 1850\n";
	input << "NOT = { muzzle_loaded_rifles = 1 }\n";
	input << "OR = { breech_loaded_rifles = 1 }\n";
	const mappers::StartingInventionDetails details(input);

	ASSERT_EQ("flintlock_rifles", details.getTechName());
}
