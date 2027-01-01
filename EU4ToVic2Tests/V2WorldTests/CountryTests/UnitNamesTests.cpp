#include "Country/UnitNames.h"
#include "gmock/gmock-matchers.h"
#include "gtest/gtest.h"
using testing::ElementsAre;

TEST(V2World_UnitNamesTests, shipNamesCanBeLoaded)
{
	std::stringstream input;
	input << "manowar = { Velebit \"Sveti Juraj\" }\n";
	input << "frigate = { Galeb }\n";
	input << "clipper_transport = { Jadran }\n";
	const V2::UnitNames unitNames(input);

	ASSERT_THAT(unitNames.getManowars(), ElementsAre("Velebit", "Sveti Juraj"));
	ASSERT_THAT(unitNames.getFrigates(), ElementsAre("Galeb"));
	ASSERT_THAT(unitNames.getClipperTransports(), ElementsAre("Jadran"));
}

TEST(V2World_UnitNamesTests, usedNamesAreRemembered)
{
	V2::UnitNames unitNames;
	unitNames.addUsedName("Galeb");

	ASSERT_TRUE(unitNames.isNameUsed("Galeb"));
	ASSERT_FALSE(unitNames.isNameUsed("Jadran"));
}

TEST(V2World_UnitNamesTests, namesWithSpacesAreQuotedInOutput)
{
	const V2::UnitNames unitNames;

	ASSERT_EQ("\t\tVelebit \"Sveti Juraj\" Galeb\n", unitNames.outputType({"Velebit", "Sveti Juraj", "Galeb"}));
}

TEST(V2World_UnitNamesTests, allShipTypesAreOutput)
{
	std::stringstream input;
	input << "dreadnought = { A }\n";
	input << "battleship = { B }\n";
	input << "ironclad = { C }\n";
	input << "manowar = { D }\n";
	input << "cruiser = { E }\n";
	input << "frigate = { F }\n";
	input << "monitor = { G }\n";
	input << "clipper_transport = { H }\n";
	input << "steam_transport = { I }\n";
	input << "commerce_raider = { J }\n";
	const V2::UnitNames unitNames(input);

	std::stringstream output;
	output << unitNames;

	std::stringstream expected;
	expected << "\n";
	expected << "unit_names = {\n";
	expected << "\tdreadnought = {\n\t\tA\n\t}\n";
	expected << "\tbattleship = {\n\t\tB\n\t}\n";
	expected << "\tironclad = {\n\t\tC\n\t}\n";
	expected << "\tmanowar = {\n\t\tD\n\t}\n";
	expected << "\tcruiser = {\n\t\tE\n\t}\n";
	expected << "\tfrigate = {\n\t\tF\n\t}\n";
	expected << "\tmonitor = {\n\t\tG\n\t}\n";
	expected << "\tclipper_transport = {\n\t\tH\n\t}\n";
	expected << "\tsteam_transport = {\n\t\tI\n\t}\n";
	expected << "\tcommerce_raider = {\n\t\tJ\n\t}\n";
	expected << "}";
	ASSERT_EQ(expected.str(), output.str());
}
