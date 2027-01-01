#include "FactoryCounts/FactoryStartingCounts.h"
#include "gtest/gtest.h"

TEST(Mappers_FactoryStartingCountsTests, countsCanBeLoadedAndRetrieved)
{
	std::stringstream input;
	input << "lumber_mill = 3\n";
	input << "liquor_distillery = 5\n";
	const mappers::FactoryStartingCounts counts(input);

	ASSERT_EQ(3, *counts.getCountForFactoryType("lumber_mill"));
	ASSERT_EQ(5, *counts.getCountForFactoryType("liquor_distillery"));
}

TEST(Mappers_FactoryStartingCountsTests, unknownFactoryReturnsNullopt)
{
	std::stringstream input;
	input << "lumber_mill = 3\n";
	const mappers::FactoryStartingCounts counts(input);

	ASSERT_FALSE(counts.getCountForFactoryType("steel_factory"));
}
