#include "WarGoalMapper/WarGoalMapper.h"
#include "gtest/gtest.h"

TEST(Mappers_WarGoalMapperTests, eu4WarGoalsAreTranslated)
{
	std::stringstream input;
	input << "conquest = { take_province take_capital }\n";
	input << "humiliate = { superiority }\n";
	const mappers::WarGoalMapper mapper(input);

	ASSERT_EQ("conquest", *mapper.translateWarGoal("take_province"));
	ASSERT_EQ("conquest", *mapper.translateWarGoal("take_capital"));
	ASSERT_EQ("humiliate", *mapper.translateWarGoal("superiority"));
}

TEST(Mappers_WarGoalMapperTests, unknownWarGoalReturnsNullopt)
{
	std::stringstream input;
	input << "conquest = { take_province }\n";
	const mappers::WarGoalMapper mapper(input);

	ASSERT_FALSE(mapper.translateWarGoal("nonsense"));
}
