#include "ProvinceMappings/ProvinceMapping.h"
#include "gmock/gmock-matchers.h"
#include "gtest/gtest.h"

TEST(Mappers_ProvinceMappingTests, provincesDefaultToEmpty)
{
	std::stringstream input;
	const mappers::ProvinceMapping mapper(input);

	ASSERT_TRUE(mapper.getEU4Provinces().empty());
	ASSERT_TRUE(mapper.getVic2Provinces().empty());
}

TEST(Mappers_ProvinceMappingTests, Vic2ProvincesKeepTheOrderOfTheLink)
{
	std::stringstream input;
	input << "eu4 = 151 v2 = 860 v2 = 858 v2 = 859"; // Constantinople -> Istanbul, Kirklareli, Gallipoli
	const mappers::ProvinceMapping mapper(input);

	ASSERT_THAT(mapper.getVic2Provinces(), testing::ElementsAre(860, 858, 859));
}

TEST(Mappers_ProvinceMappingTests, provincesCanBeAdded)
{
	std::stringstream input;
	input << "eu4 = 2 eu4 = 1 v2 = 2 v2 = 1";
	const mappers::ProvinceMapping mapper(input);

	ASSERT_THAT(mapper.getEU4Provinces(), testing::UnorderedElementsAre(1, 2));
	ASSERT_THAT(mapper.getVic2Provinces(), testing::UnorderedElementsAre(1, 2));
}

TEST(Mappers_ProvinceMappingTests, exceessProvincesAreDiscarded)
{
	std::stringstream input;
	input << "eu4 = 2 eu4 = 1 v2 = 2 v2 = 1 v2 = 2 v2 = 1"; // some repetition fo error's sake.
	const mappers::ProvinceMapping mapper(input);

	ASSERT_THAT(mapper.getEU4Provinces(), testing::UnorderedElementsAre(1, 2));
	ASSERT_THAT(mapper.getVic2Provinces(), testing::ElementsAre(2, 1));
}
