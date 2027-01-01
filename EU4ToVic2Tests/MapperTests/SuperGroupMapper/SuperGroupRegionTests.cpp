#include "SuperGroupMapper/SuperRegion.h"
#include "gmock/gmock-matchers.h"
#include "gtest/gtest.h"
using testing::UnorderedElementsAre;

TEST(Mappers_SuperGroupRegionTests, superRegionsAreLoadedWithAssimilationRates)
{
	std::stringstream input;
	input << "europe_superregion = { assimilation = 3 }\n";
	input << "india_superregion = { }\n";
	const mappers::SuperRegion superRegion(input);

	ASSERT_THAT(superRegion.getSuperRegionNames(), UnorderedElementsAre("europe_superregion", "india_superregion"));
	ASSERT_EQ(3, superRegion.getSuperRegionAssimilationMap().at("europe_superregion"));
	ASSERT_EQ(1, superRegion.getSuperRegionAssimilationMap().at("india_superregion"));
}
