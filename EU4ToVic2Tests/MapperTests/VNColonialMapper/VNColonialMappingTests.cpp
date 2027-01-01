#include "VNColonialMapper/VNColonialMapping.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>
using testing::ElementsAre;

TEST(Mappers_VNColonialMappingTests, MappingDefaultsToDefaults)
{
	std::stringstream input;
	const mappers::VNColonialMapping theMapping(input);

	EXPECT_TRUE(theMapping.getName().empty());
	EXPECT_TRUE(theMapping.getDecolonizeBlocker().empty());
	EXPECT_FALSE(theMapping.isOnlyEmpty());
	EXPECT_EQ(0, theMapping.getKeyProvince());
	EXPECT_TRUE(theMapping.getProvinces().empty());
}

TEST(Mappers_VNColonialMappingTests, MappingCanBeLoaded)
{
	std::stringstream input;
	input << R"(name = "British Pacifics" key = 290 provinces = { 2524 2508 } decolonize = RUS )";
	const mappers::VNColonialMapping theMapping(input);

	EXPECT_EQ("British Pacifics", theMapping.getName());
	EXPECT_EQ("RUS", theMapping.getDecolonizeBlocker());
	EXPECT_EQ(290, theMapping.getKeyProvince());
	EXPECT_THAT(theMapping.getProvinces(), ElementsAre(2524, 2508));
}

TEST(Mappers_VNColonialMappingTests, MappingCanBeLimitedToEmptyProvinces)
{
	std::stringstream input;
	input << R"(name = "Najaf" key = 929 only_empty = yes provinces = { 934 })";
	const mappers::VNColonialMapping theMapping(input);

	EXPECT_TRUE(theMapping.isOnlyEmpty());
}
