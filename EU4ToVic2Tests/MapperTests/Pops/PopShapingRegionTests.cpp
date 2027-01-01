#include "Pops/PopShapingRegion.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>
using testing::UnorderedElementsAre;

TEST(Mappers_PopShapingRegionTests, primitivesDefaultToVanillaAndNoProvinces)
{
	std::stringstream input;
	const mappers::PopShapingRegion region(input);

	ASSERT_EQ(mappers::ShapingType::vanilla_type, region.getShapingType());
	ASSERT_TRUE(region.getProvinces().empty());
}

TEST(Mappers_PopShapingRegionTests, shapingAndProvincesCanBeLoaded)
{
	std::stringstream input;
	input << "= { pop_shaping = devPush provinces = { 1 2 } provinces = { 3 } }";
	const mappers::PopShapingRegion region(input);

	ASSERT_EQ(mappers::ShapingType::dev_push_type, region.getShapingType());
	ASSERT_THAT(region.getProvinces(), UnorderedElementsAre(1, 2, 3));
}

TEST(Mappers_PopShapingRegionTests, invalidShapingIsReportedAndStaysVanilla)
{
	std::stringstream input;
	input << "= { pop_shaping = gibberish provinces = { 1 } }";

	const std::stringstream log;
	std::streambuf* coutBuffer = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	const mappers::PopShapingRegion region(input);
	std::cout.rdbuf(coutBuffer);

	ASSERT_THAT(log.str(), testing::HasSubstr("Custom pop_shaping gibberish is not a valid type, using Vanilla"));
	ASSERT_EQ(mappers::ShapingType::vanilla_type, region.getShapingType());
}
