#include "TechDefines/TechDefinesMapper.h"
#include "gtest/gtest.h"

TEST(Mappers_TechDefinesMapperTests, definesHaveSensibleDefaults)
{
	std::stringstream input;
	const mappers::TechDefinesMapper defines(input);

	ASSERT_NEAR(0.25, defines.getMajorCountryShare(), 0.001);
	ASSERT_NEAR(0, defines.getMinorCountryCeiling(), 0.001);
	ASSERT_NEAR(2, defines.getGreatPowerBonus(), 0.001);
}

TEST(Mappers_TechDefinesMapperTests, definesCanBeSet)
{
	std::stringstream input;
	input << "major_country_share = 0.5\n";
	input << "minor_country_ceiling = -0.3\n";
	input << "great_power_bonus = 4\n";
	const mappers::TechDefinesMapper defines(input);

	ASSERT_NEAR(0.5, defines.getMajorCountryShare(), 0.001);
	ASSERT_NEAR(-0.3, defines.getMinorCountryCeiling(), 0.001);
	ASSERT_NEAR(4, defines.getGreatPowerBonus(), 0.001);
}

TEST(Mappers_TechDefinesMapperTests, definesStayWithinBounds)
{
	std::stringstream input;
	input << "major_country_share = 7\n";
	input << "minor_country_ceiling = -7\n";
	input << "great_power_bonus = -7\n";
	const mappers::TechDefinesMapper defines(input);

	ASSERT_EQ(1, defines.getMajorCountryShare());
	ASSERT_EQ(-1, defines.getMinorCountryCeiling());
	ASSERT_EQ(0, defines.getGreatPowerBonus());
}
