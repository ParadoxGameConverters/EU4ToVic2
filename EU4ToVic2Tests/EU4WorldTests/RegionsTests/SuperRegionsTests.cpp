#include "Regions/SuperRegions.h"
#include "gmock/gmock-matchers.h"
#include "gtest/gtest.h"
using testing::UnorderedElementsAre;

TEST(EU4World_Regions_SuperRegionsTests, superRegionsAreLoadedWithTheirRegions)
{
	std::stringstream input;
	input << "europe_superregion = { balkan_region italy_region }\n";
	input << "india_superregion = { bengal_region }\n";
	const EU4::SuperRegions superRegions(input);

	ASSERT_EQ(2, superRegions.getSuperRegions().size());
	ASSERT_THAT(superRegions.getSuperRegions().at("europe_superregion"), UnorderedElementsAre("balkan_region", "italy_region"));
	ASSERT_THAT(superRegions.getSuperRegions().at("india_superregion"), UnorderedElementsAre("bengal_region"));
}

TEST(EU4World_Regions_SuperRegionsTests, charterRestrictionAndOtherKeysAreIgnored)
{
	std::stringstream input;
	input << "india_superregion = { restrict_charter bengal_region }\n";
	input << "something_else = { nonsense_region }\n";
	const EU4::SuperRegions superRegions(input);

	ASSERT_EQ(1, superRegions.getSuperRegions().size());
	ASSERT_THAT(superRegions.getSuperRegions().at("india_superregion"), UnorderedElementsAre("bengal_region"));
}
