#include "Country/Country.h"
#include "Country/EU4Country.h"
#include "Helpers/TechValues.h"
#include "IdeaEffects/IdeaEffectMapper.h"
#include "gtest/gtest.h"

namespace
{
class TestCountry: public V2::Country
{
  public:
	explicit TestCountry(const std::string& eu4Input)
	{
		std::stringstream ideaInput;
		ideaInput << "army_idea = { army = 10 }\n";
		std::stringstream input;
		input << eu4Input;
		eu4Country = std::make_shared<EU4::Country>("CRO", GameVersion("1.37"), input, mappers::IdeaEffectMapper(ideaInput));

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
	const auto best = std::make_shared<TestCountry>("technology = { adm_tech = 30 dip_tech = 30 mil_tech = 30 }");
	const auto middling = std::make_shared<TestCountry>("technology = { adm_tech = 29 dip_tech = 29 mil_tech = 29 }");
	const auto worst = std::make_shared<TestCountry>("technology = { adm_tech = 10 dip_tech = 10 mil_tech = 10 }");
	const auto equallyBad = std::make_shared<TestCountry>("technology = { adm_tech = 10 dip_tech = 10 mil_tech = 10 }");

	const helpers::TechValues techValues({{"AAA", best}, {"BBB", middling}, {"CCC", worst}, {"DDD", equallyBad}});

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
	const auto invested = std::make_shared<TestCountry>("technology = { adm_tech = 10 dip_tech = 10 mil_tech = 10 } active_idea_groups = { army_idea = 7 }");
	const auto advanced = std::make_shared<TestCountry>("technology = { adm_tech = 12 dip_tech = 12 mil_tech = 12 }");

	const helpers::TechValues techValues({{"AAA", invested}, {"BBB", advanced}});

	ASSERT_GT(techValues.getNormalizedArmyTech(*invested->getSourceCountry()), techValues.getNormalizedArmyTech(*advanced->getSourceCountry()));
	ASSERT_LT(techValues.getNormalizedNavyTech(*invested->getSourceCountry()), techValues.getNormalizedNavyTech(*advanced->getSourceCountry()));
}
