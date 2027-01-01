#include "Country/Countries.h"
#include "gtest/gtest.h"

TEST(EU4World_Country_EU4CountriesTests, countriesAreLoadedByTag)
{
	std::stringstream ideaInput;
	std::stringstream input;
	input << "CRO = { capital = 131 }\n";
	input << "D01 = { capital = 1 }\n";
	const EU4::Countries countries(GameVersion("1.37"), input, mappers::IdeaEffectMapper(ideaInput));

	ASSERT_EQ(2, countries.getTheCountries().size());
	ASSERT_EQ("CRO", countries.getTheCountries().at("CRO")->getTag());
	ASSERT_EQ(131, countries.getTheCountries().at("CRO")->getCapital());
}

TEST(EU4World_Country_EU4CountriesTests, rebelsPiratesAndNativesAreNotCountries)
{
	std::stringstream ideaInput;
	std::stringstream input;
	input << "--- = { }\n";
	input << "REB = { }\n";
	input << "PIR = { }\n";
	input << "NAT = { }\n";
	input << "CRO = { }\n";
	const EU4::Countries countries(GameVersion("1.37"), input, mappers::IdeaEffectMapper(ideaInput));

	ASSERT_EQ(1, countries.getTheCountries().size());
	ASSERT_TRUE(countries.getTheCountries().contains("CRO"));
}
