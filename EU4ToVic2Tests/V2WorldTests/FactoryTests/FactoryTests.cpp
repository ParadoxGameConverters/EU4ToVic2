#include "Factory/Factory.h"
#include "gtest/gtest.h"

TEST(V2World_FactoryTests, factoryTakesPropertiesFromItsType)
{
	std::stringstream input;
	input << "is_coastal = yes\n";
	input << "input_goods = { timber = 2 }\n";
	input << "output_goods = clipper_convoy\n";
	mappers::FactoryType factoryType(input, "clipper_shipyard");
	factoryType.assignTechsAndCounts("basic_shipyards", "dry_docks", 1);

	const V2::Factory factory(factoryType);

	ASSERT_EQ("clipper_shipyard", factory.getTypeName());
	ASSERT_EQ("basic_shipyards", factory.getRequiredTech());
	ASSERT_EQ("dry_docks", factory.getRequiredInvention());
	ASSERT_EQ("clipper_convoy", factory.getOutputs());
	ASSERT_EQ(2, factory.getInputs().at("timber"));
	ASSERT_TRUE(factory.requiresCoastal());
}

TEST(V2World_FactoryTests, factoryIsOutputWithItsLevel)
{
	std::stringstream input;
	V2::Factory factory(mappers::FactoryType(input, "lumber_mill"));
	factory.increaseLevel();

	std::stringstream output;
	output << factory;

	std::stringstream expected;
	expected << "state_building=\n";
	expected << "{\n";
	expected << "\tlevel=2\n";
	expected << "\tbuilding = lumber_mill\n";
	expected << "\tupgrade = yes\n";
	expected << "}\n";
	ASSERT_EQ(expected.str(), output.str());
}
