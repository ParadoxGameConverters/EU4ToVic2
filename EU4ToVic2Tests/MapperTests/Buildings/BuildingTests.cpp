#include "Buildings/Building.h"
#include "gtest/gtest.h"

TEST(Mappers_BuildingTests, costDefaultsToZero)
{
	std::stringstream input;
	const mappers::Building theBuilding(input);

	ASSERT_EQ(0, theBuilding.getCost());
}

TEST(Mappers_BuildingTests, costCanBeSet)
{
	std::stringstream input;
	input << "cost = 100\n";
	const mappers::Building theBuilding(input);

	ASSERT_NEAR(100, theBuilding.getCost(), 0.001);
}

TEST(Mappers_BuildingTests, buildingForTradeGoodsIsManufactory)
{
	std::stringstream input;
	input << "manufactory = { grain livestock wine }\n";
	const mappers::Building theBuilding(input);

	std::stringstream otherInput;
	otherInput << "cost = 100\n";
	const mappers::Building otherBuilding(otherInput);

	ASSERT_TRUE(theBuilding.isManufactory());
	ASSERT_FALSE(otherBuilding.isManufactory());
}
