#include "Country/EU4Country.h"
#include "IdeaEffects/IdeaEffectMapper.h"
#include "gtest/gtest.h"

TEST(EU4World_Country_EU4CountryTests, win1252NameIsNormalizedWhole)
{
	// Names in EU4 saves are Windows-1252. 0xE2 is "â".
	std::stringstream input;
	input << "name = \"Eyalet-i Cezayir-i G\xe2rb\"";
	std::stringstream ieInput;
	const mappers::IdeaEffectMapper ideaEffectMapper(ieInput);
	const EU4::Country country("D01", GameVersion(1, 37, 0, 0), input, ideaEffectMapper);

	EXPECT_TRUE(country.getName().starts_with("Eyalet-i Cezayir-i G"));
	EXPECT_TRUE(country.getName().ends_with("rb"));
	EXPECT_EQ(std::string::npos, country.getName().find('\xe2'));
	EXPECT_EQ(23, country.getName().size()); // "â" stays one character, it is not dropped.
}
