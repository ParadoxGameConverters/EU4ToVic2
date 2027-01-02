#include "Country/Country.h"
#include "Country/EU4Country.h"
#include "Helpers/TechValues.h"
#include "IdeaEffects/IdeaEffectMapper.h"
#include "TechDefines/TechDefinesMapper.h"
#include "gtest/gtest.h"

namespace
{
class TestCountry: public V2::Country
{
  public:
	explicit TestCountry(const std::string& eu4Input, const std::string& eu4Tag = "CRO", const int development = 100)
	{
		std::stringstream ideaInput;
		ideaInput << "army_idea = { army = 10 }\n";
		std::stringstream input;
		input << eu4Input;
		eu4Country = std::make_shared<EU4::Country>(eu4Tag, GameVersion("1.37"), input, mappers::IdeaEffectMapper(ideaInput));
		std::stringstream provinceInput;
		provinceInput << "base_tax = 1 base_production = 1 base_manpower = " << development - 2 << "\n";
		eu4Country->addProvince(std::make_shared<EU4::Province>("-1", provinceInput));

		std::stringstream emptyInput;
		addProvince(std::make_shared<V2::Province>("1 - Province.txt",
			 mappers::ClimateMapper(emptyInput),
			 mappers::TerrainDataMapper(emptyInput),
			 V2::ProvinceNameParser(emptyInput),
			 mappers::NavalBaseMapper(emptyInput)));
		setCivilized(true);
	}
	[[nodiscard]] std::shared_ptr<EU4::Country> getSourceCountry() const override { return eu4Country; }

  private:
	std::shared_ptr<EU4::Country> eu4Country;
};

// Eight great powers leave no room for anyone else, so others have to be large to matter.
std::vector<std::shared_ptr<TestCountry>> prepGreatPowers()
{
	std::vector<std::shared_ptr<TestCountry>> greatPowers;
	for (const auto* tag: {"GP1", "GP2", "GP3", "GP4", "GP5", "GP6", "GP7", "GP8"})
		greatPowers.push_back(std::make_shared<TestCountry>("score = 100 technology = { adm_tech = 29 dip_tech = 29 mil_tech = 29 }", tag));
	return greatPowers;
}

helpers::TechValues prepTechValues(const std::vector<std::shared_ptr<TestCountry>>& testCountries, const std::string& defines = {})
{
	std::map<std::string, std::shared_ptr<V2::Country>> countries;
	std::map<std::string, std::shared_ptr<EU4::Country>> eu4Countries;
	for (const auto& country: testCountries)
	{
		const auto& sourceCountry = country->getSourceCountry();
		countries.emplace(sourceCountry->getTag(), country);
		eu4Countries.emplace(sourceCountry->getTag(), sourceCountry);
	}
	std::stringstream input;
	input << defines;
	const mappers::TechDefinesMapper techDefines(input);
	return helpers::TechValues(countries, helpers::CountryRanks(eu4Countries, techDefines.getMajorCountryShare()), techDefines);
}
} // namespace

TEST(Helpers_TechValuesTests, onlyCivilizedLandedConvertedNationsAreValid)
{
	TestCountry country("");
	ASSERT_TRUE(helpers::TechValues::isValidCountryForTechConversion(country));

	country.setCivilized(false);
	ASSERT_FALSE(helpers::TechValues::isValidCountryForTechConversion(country));

	TestCountry landlessCountry("");
	landlessCountry.removeProvinceID(1);
	ASSERT_FALSE(helpers::TechValues::isValidCountryForTechConversion(landlessCountry));

	V2::Country dynamicCountry;
	dynamicCountry.setCivilized(true);
	ASSERT_FALSE(helpers::TechValues::isValidCountryForTechConversion(dynamicCountry));
}

TEST(Helpers_TechValuesTests, techsAreNormalizedByRank)
{
	const auto best = std::make_shared<TestCountry>("technology = { adm_tech = 30 dip_tech = 30 mil_tech = 30 }", "AAA");
	const auto middling = std::make_shared<TestCountry>("technology = { adm_tech = 29 dip_tech = 29 mil_tech = 29 }", "BBB");
	const auto worst = std::make_shared<TestCountry>("technology = { adm_tech = 10 dip_tech = 10 mil_tech = 10 }", "CCC");
	const auto equallyBad = std::make_shared<TestCountry>("technology = { adm_tech = 10 dip_tech = 10 mil_tech = 10 }", "DDD");

	const auto techValues = prepTechValues({best, middling, worst, equallyBad});

	ASSERT_NEAR(1, techValues.getNormalizedArmyTech(*best->getSourceCountry()), 0.001);
	ASSERT_NEAR(1.0 / 3.0, techValues.getNormalizedArmyTech(*middling->getSourceCountry()), 0.001);
	ASSERT_NEAR(-1.0 / 3.0, techValues.getNormalizedArmyTech(*worst->getSourceCountry()), 0.001);
	ASSERT_NEAR(-1.0 / 3.0, techValues.getNormalizedArmyTech(*equallyBad->getSourceCountry()), 0.001);
	ASSERT_NEAR(1.0 / 3.0, techValues.getNormalizedNavyTech(*middling->getSourceCountry()), 0.001);
	ASSERT_NEAR(1.0 / 3.0, techValues.getNormalizedCommerceTech(*middling->getSourceCountry()), 0.001);
	ASSERT_NEAR(1.0 / 3.0, techValues.getNormalizedCultureTech(*middling->getSourceCountry()), 0.001);
	ASSERT_NEAR(1.0 / 3.0, techValues.getNormalizedIndustryTech(*middling->getSourceCountry()), 0.001);
}

TEST(Helpers_TechValuesTests, investmentsIncreaseTechScores)
{
	const auto invested =
		 std::make_shared<TestCountry>("technology = { adm_tech = 10 dip_tech = 10 mil_tech = 10 } active_idea_groups = { army_idea = 7 }", "AAA");
	const auto advanced = std::make_shared<TestCountry>("technology = { adm_tech = 12 dip_tech = 12 mil_tech = 12 }", "BBB");

	const auto techValues = prepTechValues({invested, advanced});

	ASSERT_GT(techValues.getNormalizedArmyTech(*invested->getSourceCountry()), techValues.getNormalizedArmyTech(*advanced->getSourceCountry()));
	ASSERT_LT(techValues.getNormalizedNavyTech(*invested->getSourceCountry()), techValues.getNormalizedNavyTech(*advanced->getSourceCountry()));
}

TEST(Helpers_TechValuesTests, minorCountriesDoNotSetTheScaleNorLeadIt)
{
	auto countries = prepGreatPowers();
	const auto laggard = std::make_shared<TestCountry>("technology = { adm_tech = 20 dip_tech = 20 mil_tech = 20 }", "AAA");
	const auto advancedCity = std::make_shared<TestCountry>("technology = { adm_tech = 30 dip_tech = 30 mil_tech = 30 }", "BBB", 5);
	const auto backwardCity = std::make_shared<TestCountry>("technology = { adm_tech = 10 dip_tech = 10 mil_tech = 10 }", "CCC", 5);
	countries.insert(countries.end(), {laggard, advancedCity, backwardCity});

	const auto techValues = prepTechValues(countries, "great_power_bonus = 0");

	ASSERT_NEAR(1, techValues.getNormalizedArmyTech(*countries.front()->getSourceCountry()), 0.001);
	ASSERT_NEAR(0, techValues.getNormalizedArmyTech(*laggard->getSourceCountry()), 0.001);
	ASSERT_NEAR(0, techValues.getNormalizedArmyTech(*advancedCity->getSourceCountry()), 0.001); // that's the ceiling
	ASSERT_NEAR(-1, techValues.getNormalizedArmyTech(*backwardCity->getSourceCountry()), 0.001);
}

TEST(Helpers_TechValuesTests, minorCountryCeilingCanBeLifted)
{
	auto countries = prepGreatPowers();
	const auto advancedCity = std::make_shared<TestCountry>("technology = { adm_tech = 30 dip_tech = 30 mil_tech = 30 }", "AAA", 5);
	countries.push_back(advancedCity);

	const auto techValues = prepTechValues(countries, "great_power_bonus = 0 minor_country_ceiling = 1");

	ASSERT_NEAR(1, techValues.getNormalizedArmyTech(*advancedCity->getSourceCountry()), 0.001);
}

TEST(Helpers_TechValuesTests, greatPowersAreRankedAheadOfTheirTechLevel)
{
	auto countries = prepGreatPowers();
	const auto regular = std::make_shared<TestCountry>("technology = { adm_tech = 30 dip_tech = 30 mil_tech = 30 }", "ZZZ");
	countries.push_back(regular);

	const auto techValues = prepTechValues(countries, "great_power_bonus = 2");
	ASSERT_GT(techValues.getNormalizedCultureTech(*countries.front()->getSourceCountry()), techValues.getNormalizedCultureTech(*regular->getSourceCountry()));

	const auto plainTechValues = prepTechValues(countries, "great_power_bonus = 0");
	ASSERT_LT(plainTechValues.getNormalizedCultureTech(*countries.front()->getSourceCountry()),
		 plainTechValues.getNormalizedCultureTech(*regular->getSourceCountry()));
}
