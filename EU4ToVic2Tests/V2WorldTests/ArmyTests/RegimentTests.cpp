#include "Army/Regiment.h"
#include "gtest/gtest.h"
#include <memory>

TEST(V2World_RegimentTests, landUnitsAreNotShips)
{
	ASSERT_FALSE(V2::Regiment(V2::REGIMENTTYPE::irregular).getShip());
	ASSERT_FALSE(V2::Regiment(V2::REGIMENTTYPE::infantry).getShip());
	ASSERT_FALSE(V2::Regiment(V2::REGIMENTTYPE::cavalry).getShip());
	ASSERT_FALSE(V2::Regiment(V2::REGIMENTTYPE::artillery).getShip());
}

TEST(V2World_RegimentTests, navalUnitsAreShips)
{
	ASSERT_TRUE(V2::Regiment(V2::REGIMENTTYPE::manowar).getShip());
	ASSERT_TRUE(V2::Regiment(V2::REGIMENTTYPE::frigate).getShip());
	ASSERT_TRUE(V2::Regiment(V2::REGIMENTTYPE::clipper_transport).getShip());
}

TEST(V2World_RegimentTests, regimentIsOutputWithItsHome)
{
	V2::Regiment regiment(V2::REGIMENTTYPE::infantry);
	regiment.setName("1st Zagreb Infantry");
	regiment.setHome(623);

	std::stringstream output;
	output << regiment;

	std::stringstream expected;
	expected << "\tregiment = {\n";
	expected << "\t\tname=\"1st Zagreb Infantry\"\n";
	expected << "\t\ttype=infantry\n";
	expected << "\t\thome=623\n";
	expected << "\t}\n";
	ASSERT_EQ(expected.str(), output.str());
}

TEST(V2World_RegimentTests, shipIsOutputWithoutHome)
{
	V2::Regiment ship(V2::REGIMENTTYPE::frigate);
	ship.setName("Galeb");
	ship.setHome(623);

	std::stringstream output;
	output << ship;

	std::stringstream expected;
	expected << "\tship = {\n";
	expected << "\t\tname=\"Galeb\"\n";
	expected << "\t\ttype=frigate\n";
	expected << "\t}\n";
	ASSERT_EQ(expected.str(), output.str());
}

TEST(V2World_RegimentTests, shipsTakeFirstUnusedNameOfTheirType)
{
	std::stringstream input;
	input << "frigate = { Galeb Jadran }\n";
	input << "manowar = { Velebit }\n";
	const auto unitNames = std::make_shared<V2::UnitNames>(input);
	V2::Regiment firstShip(V2::REGIMENTTYPE::frigate);
	V2::Regiment secondShip(V2::REGIMENTTYPE::frigate);

	firstShip.nameShip(unitNames);
	secondShip.nameShip(unitNames);

	ASSERT_TRUE(unitNames->isNameUsed("Galeb"));
	ASSERT_TRUE(unitNames->isNameUsed("Jadran"));
	ASSERT_FALSE(unitNames->isNameUsed("Velebit"));
}

TEST(V2World_RegimentTests, shipKeepsItsNameWhenAllNamesAreUsed)
{
	std::stringstream input;
	input << "frigate = { Galeb }\n";
	const auto unitNames = std::make_shared<V2::UnitNames>(input);
	unitNames->addUsedName("Galeb");
	V2::Regiment ship(V2::REGIMENTTYPE::frigate);
	ship.setName("1st Croatian Frigate");

	ship.nameShip(unitNames);
	std::stringstream output;
	output << ship;

	ASSERT_NE(std::string::npos, output.str().find("name=\"1st Croatian Frigate\""));
}
