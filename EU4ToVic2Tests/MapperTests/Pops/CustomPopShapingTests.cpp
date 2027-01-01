#include "Pops/CustomPopShaping.h"
#include "gtest/gtest.h"

TEST(Mappers_CustomPopShapingTests, provincesGetShapingOfTheirRegion)
{
	theConfiguration.setHybridMod(Configuration::HYBRIDMOD::None);
	std::stringstream input;
	input << "vanilla = {\n";
	input << "\tcroatia = { pop_shaping = devPush provinces = { 1 2 } }\n";
	input << "\tbosnia = { pop_shaping = absolute provinces = { 3 } }\n";
	input << "\tserbia = { pop_shaping = vanilla provinces = { 4 } }\n";
	input << "}\n";
	const mappers::CustomPopShaping mapper(input);

	ASSERT_EQ(mappers::ShapingType::dev_push_type, mapper.getPopShapeType(1));
	ASSERT_EQ(mappers::ShapingType::dev_push_type, mapper.getPopShapeType(2));
	ASSERT_EQ(mappers::ShapingType::absolute_type, mapper.getPopShapeType(3));
	ASSERT_EQ(mappers::ShapingType::vanilla_type, mapper.getPopShapeType(4));
}

TEST(Mappers_CustomPopShapingTests, unknownShapingAndUnlistedProvincesDefaultToVanilla)
{
	theConfiguration.setHybridMod(Configuration::HYBRIDMOD::None);
	std::stringstream input;
	input << "vanilla = {\n";
	input << "\tcroatia = { pop_shaping = gibberish provinces = { 1 } }\n";
	input << "}\n";
	const mappers::CustomPopShaping mapper(input);

	ASSERT_EQ(mappers::ShapingType::vanilla_type, mapper.getPopShapeType(1));
	ASSERT_EQ(mappers::ShapingType::vanilla_type, mapper.getPopShapeType(2));
}

TEST(Mappers_CustomPopShapingTests, shapingDoesNotLeakIntoNextRegion)
{
	theConfiguration.setHybridMod(Configuration::HYBRIDMOD::None);
	std::stringstream input;
	input << "vanilla = {\n";
	input << "\tcroatia = { pop_shaping = absolute provinces = { 1 } }\n";
	input << "\tbosnia = { provinces = { 2 } }\n";
	input << "}\n";
	const mappers::CustomPopShaping mapper(input);

	ASSERT_EQ(mappers::ShapingType::absolute_type, mapper.getPopShapeType(1));
	ASSERT_EQ(mappers::ShapingType::vanilla_type, mapper.getPopShapeType(2));
}

TEST(Mappers_CustomPopShapingTests, HPMUsesItsOwnSection)
{
	theConfiguration.setHybridMod(Configuration::HYBRIDMOD::HPM);
	std::stringstream input;
	input << "vanilla = { croatia = { pop_shaping = devPush provinces = { 1 } } }\n";
	input << "HPM = { croatia = { pop_shaping = absolute provinces = { 1 } } }\n";
	const mappers::CustomPopShaping mapper(input);
	theConfiguration.setHybridMod(Configuration::HYBRIDMOD::None);

	ASSERT_EQ(mappers::ShapingType::absolute_type, mapper.getPopShapeType(1));
}
