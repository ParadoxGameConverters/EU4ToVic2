#include "Pops/PopShapingRegions.h"
#include "gtest/gtest.h"

TEST(Mappers_PopShapingRegionsTests, regionsAreFlattenedToProvinces)
{
	std::stringstream input;
	input << "= {\n";
	input << "\tcroatia = { pop_shaping = devPush provinces = { 1 2 } }\n";
	input << "\tbosnia = { pop_shaping = absolute provinces = { 2 3 } }\n"; // Province 2 already belongs to croatia.
	input << "}\n";
	const mappers::PopShapingRegions regions(input);

	ASSERT_EQ(3, regions.getPopShapeTypes().size());
	ASSERT_EQ(mappers::ShapingType::dev_push_type, regions.getPopShapeTypes().at(1));
	ASSERT_EQ(mappers::ShapingType::dev_push_type, regions.getPopShapeTypes().at(2));
	ASSERT_EQ(mappers::ShapingType::absolute_type, regions.getPopShapeTypes().at(3));
}
