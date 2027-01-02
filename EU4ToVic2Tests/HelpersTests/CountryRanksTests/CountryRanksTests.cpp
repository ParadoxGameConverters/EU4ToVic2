#include "Country/EU4Country.h"
#include "Helpers/CountryRanks.h"
#include "IdeaEffects/IdeaEffectMapper.h"
#include "gtest/gtest.h"

namespace
{
std::shared_ptr<EU4::Country> prepCountry(const int score, const int development)
{
	std::stringstream input;
	input << "score = " << score << "\n";
	std::stringstream ideaInput;
	auto country = std::make_shared<EU4::Country>("TAG", GameVersion("1.37"), input, mappers::IdeaEffectMapper(ideaInput));
	if (development > 0)
	{
		std::stringstream provinceInput;
		provinceInput << "base_tax = 1 base_production = 1 base_manpower = " << development - 2 << "\n";
		country->addProvince(std::make_shared<EU4::Province>("-1", provinceInput));
	}
	return country;
}

std::map<std::string, std::shared_ptr<EU4::Country>> prepGreatPowers()
{
	std::map<std::string, std::shared_ptr<EU4::Country>> countries;
	for (const auto* tag: {"GP1", "GP2", "GP3", "GP4", "GP5", "GP6", "GP7"})
		countries.emplace(tag, prepCountry(1000, 1050));
	countries.emplace("GP8", prepCountry(1000, 650)); // For an average of 1000.
	return countries;
}
} // namespace

TEST(Helpers_CountryRanksTests, eightHighestScoresAreGreatPowers)
{
	auto countries = prepGreatPowers();
	countries.emplace("BIG", prepCountry(999, 5000));
	const helpers::CountryRanks ranks(countries, 0.25);

	ASSERT_TRUE(ranks.isGreatPower("GP1"));
	ASSERT_TRUE(ranks.isGreatPower("GP8"));
	ASSERT_FALSE(ranks.isGreatPower("BIG"));
	ASSERT_TRUE(ranks.isMajor("BIG"));
}

TEST(Helpers_CountryRanksTests, majorCountriesHaveShareOfAverageGreatPowerDevelopment)
{
	auto countries = prepGreatPowers();
	countries.emplace("BAV", prepCountry(5, 250));
	countries.emplace("LIE", prepCountry(5, 249));
	const helpers::CountryRanks ranks(countries, 0.25);

	ASSERT_TRUE(ranks.isMajor("BAV"));
	ASSERT_FALSE(ranks.isMajor("LIE"));
}

TEST(Helpers_CountryRanksTests, greatPowersAreAlwaysMajor)
{
	auto countries = prepGreatPowers();
	countries.emplace("TIN", prepCountry(5000, 10));
	const helpers::CountryRanks ranks(countries, 0.25);

	ASSERT_TRUE(ranks.isGreatPower("TIN"));
	ASSERT_TRUE(ranks.isMajor("TIN"));
}

TEST(Helpers_CountryRanksTests, landlessCountriesAreNothing)
{
	const helpers::CountryRanks ranks({{"DED", prepCountry(5000, 0)}}, 0);

	ASSERT_FALSE(ranks.isGreatPower("DED"));
	ASSERT_FALSE(ranks.isMajor("DED"));
}
