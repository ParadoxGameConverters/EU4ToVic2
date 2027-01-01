#include "RGORandomization/Bucket.h"
#include "gtest/gtest.h"

TEST(Mappers_BucketTests, bucketMatchesItsClimatesAndTerrains)
{
	std::stringstream input;
	input << "name = temperate_hills\n";
	input << "climate = mild_climate\n";
	input << "climate = temperate_climate\n";
	input << "terrain = hills\n";
	input << "terrain = mountain\n";
	input << "fraction = 0.5\n";
	mappers::Bucket bucket(input);

	ASSERT_TRUE(bucket.match("mild_climate", "hills"));
	ASSERT_TRUE(bucket.match("temperate_climate", "mountain"));
	ASSERT_FALSE(bucket.match("harsh_climate", "hills"));
	ASSERT_FALSE(bucket.match("mild_climate", "plains"));
}

TEST(Mappers_BucketTests, anyMatchesEverything)
{
	std::stringstream anyClimateInput;
	anyClimateInput << "climate = any\n";
	anyClimateInput << "terrain = hills\n";
	mappers::Bucket anyClimate(anyClimateInput);
	std::stringstream anyTerrainInput;
	anyTerrainInput << "climate = mild_climate\n";
	anyTerrainInput << "terrain = any\n";
	mappers::Bucket anyTerrain(anyTerrainInput);

	ASSERT_TRUE(anyClimate.match("harsh_climate", "hills"));
	ASSERT_FALSE(anyClimate.match("harsh_climate", "plains"));
	ASSERT_TRUE(anyTerrain.match("mild_climate", "plains"));
	ASSERT_FALSE(anyTerrain.match("harsh_climate", "plains"));
}

TEST(Mappers_BucketTests, emptyBucketMatchesNothing)
{
	std::stringstream input;
	mappers::Bucket bucket(input);

	ASSERT_FALSE(bucket.match("mild_climate", "hills"));
}
