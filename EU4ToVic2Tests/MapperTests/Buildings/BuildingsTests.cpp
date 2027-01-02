#include "Buildings/Buildings.h"
#include "gtest/gtest.h"

TEST(Mappers_BuildingsTests, nonExistentBuildingCostsNothing)
{
	std::stringstream input;
	const mappers::Buildings theBuildings(input);

	ASSERT_EQ(0, theBuildings.getCost("nonBuilding"));
	ASSERT_FALSE(theBuildings.isManufactory("nonBuilding"));
}

TEST(Mappers_BuildingsTests, buildingCostsAreReturned)
{
	std::stringstream input;
	input << "testBuilding = {\n";
	input << "\tcost = 100\n";
	input << "}";
	input << "testBuilding2 = {\n";
	input << "\tcost = 200\n";
	input << "}";
	const mappers::Buildings theBuildings(input);

	ASSERT_NEAR(100, theBuildings.getCost("testBuilding"), 0.001);
	ASSERT_NEAR(200, theBuildings.getCost("testBuilding2"), 0.001);
}

TEST(Mappers_BuildingsTests, laterDefinitionsOverrideEarlierOnes)
{
	std::stringstream input;
	input << "testBuilding = { cost = 100 }\n";
	input << "testBuilding = { cost = 200 }\n";
	const mappers::Buildings theBuildings(input);

	ASSERT_NEAR(200, theBuildings.getCost("testBuilding"), 0.001);
}

TEST(Mappers_BuildingsTests, manufactoriesInheritCostFromGenericOne)
{
	std::stringstream input;
	input << "manufactory = { cost = 500 }\n";
	input << "mills = { manufactory = { grain } }\n";
	input << "furnace = { cost = 900 manufactory = { coal } }\n"; // mods can set their own
	input << "temple = { }\n";
	const mappers::Buildings theBuildings(input);

	ASSERT_NEAR(500, theBuildings.getCost("mills"), 0.001);
	ASSERT_NEAR(900, theBuildings.getCost("furnace"), 0.001);
	ASSERT_EQ(0, theBuildings.getCost("temple"));
	ASSERT_TRUE(theBuildings.isManufactory("mills"));
	ASSERT_TRUE(theBuildings.isManufactory("furnace"));
	ASSERT_FALSE(theBuildings.isManufactory("temple"));
}
