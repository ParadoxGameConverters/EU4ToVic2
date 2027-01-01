#include "StartingInventionMapper/StartingInventionLimit.h"
#include "gtest/gtest.h"

TEST(Mappers_StartingInventionLimitTests, techIsReadFromLimit)
{
	std::stringstream input;
	input << "news = no\n";
	input << "limit = { flintlock_rifles = 1 }\n";
	input << "chance = { base = 100 }\n";
	const mappers::StartingInventionLimit limit(input);

	ASSERT_EQ("flintlock_rifles", limit.getTechName());
}

TEST(Mappers_StartingInventionLimitTests, missingLimitLeavesTechEmpty)
{
	std::stringstream input;
	input << "chance = { base = 100 }\n";
	const mappers::StartingInventionLimit limit(input);

	ASSERT_TRUE(limit.getTechName().empty());
}
