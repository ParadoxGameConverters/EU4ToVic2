#include "RGORandomization/BucketList.h"
#include "gmock/gmock-matchers.h"
#include "gtest/gtest.h"
using testing::UnorderedElementsAre;

namespace
{
// Provinces 1, 2 and 3 are mild hills, province 4 is mild plains.
std::shared_ptr<V2::Province> prepProvince(const int id, const std::string& rgo)
{
	std::stringstream climateInput;
	climateInput << "mild_climate = { farm_rgo_size = 0 }\n"; // First come the modifiers, then the provinces.
	climateInput << "mild_climate = { 1 2 3 4 }\n";
	std::stringstream terrainInput;
	terrainInput << "1 = hills\n";
	terrainInput << "2 = hills\n";
	terrainInput << "3 = hills\n";
	terrainInput << "4 = plains\n";
	std::stringstream emptyInput;
	auto province = std::make_shared<V2::Province>(std::to_string(id) + " - Province.txt",
		 mappers::ClimateMapper(climateInput),
		 mappers::TerrainDataMapper(terrainInput),
		 V2::ProvinceNameParser(emptyInput),
		 mappers::NavalBaseMapper(emptyInput));
	province->setRgoType(rgo);
	return province;
}
} // namespace

TEST(Mappers_BucketListTests, bucketsCanBeLoaded)
{
	std::stringstream input;
	input << "bucket = { climate = any terrain = hills fraction = 1 }\n";
	std::stringstream emptyInput;

	ASSERT_FALSE(mappers::BucketList(input).empty());
	ASSERT_TRUE(mappers::BucketList(emptyInput).empty());
}

TEST(Mappers_BucketListTests, rgosAreShuffledOnlyWithinTheirBucket)
{
	std::stringstream input;
	input << "bucket = { climate = mild_climate terrain = hills fraction = 1 }\n";
	input << "bucket = { climate = mild_climate terrain = plains fraction = 1 }\n";
	mappers::BucketList bucketList(input);
	const auto province1 = prepProvince(1, "iron");
	const auto province2 = prepProvince(2, "coal");
	const auto province3 = prepProvince(3, "precious_metal");
	const auto province4 = prepProvince(4, "grain");
	for (const auto& province: {province1, province2, province3, province4})
		bucketList.putInBucket(province);

	bucketList.shuffle();

	const std::vector hills = {province1->getRgoType(), province2->getRgoType(), province3->getRgoType()};
	ASSERT_THAT(hills, UnorderedElementsAre("iron", "coal", "precious_metal"));
	ASSERT_EQ("grain", province4->getRgoType());
}
