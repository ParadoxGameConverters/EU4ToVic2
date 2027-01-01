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

namespace
{
EU4::Country prepCountry(const std::string& input, const std::string& tag = "CRO", const std::string& version = "1.37", const std::string& ideaEffects = {})
{
	std::stringstream ideaInput;
	ideaInput << ideaEffects;
	std::stringstream countryInput;
	countryInput << input;
	return {tag, GameVersion(version), countryInput, mappers::IdeaEffectMapper(ideaInput)};
}

std::shared_ptr<EU4::Province> prepProvince(const std::string& input)
{
	std::stringstream provinceInput;
	provinceInput << input;
	auto province = std::make_shared<EU4::Province>("-1", provinceInput);
	province->determineProvinceWeight(mappers::Buildings());
	return province;
}
} // namespace

TEST(EU4World_Country_EU4CountryTests, primitivesDefaultToDefaults)
{
	const auto country = prepCountry("");

	ASSERT_EQ("CRO", country.getTag());
	ASSERT_EQ(0, country.getCapital());
	ASSERT_TRUE(country.getPrimaryCulture().empty());
	ASSERT_TRUE(country.getReligion().empty());
	ASSERT_EQ(0, country.getScore());
	ASSERT_EQ(0, country.numEmbracedInstitutions());
	ASSERT_EQ(0, country.getAbsolutism());
	ASSERT_EQ(0, country.getArmyTradition());
	ASSERT_EQ(0, country.getNavyTradition());
	ASSERT_EQ(0, country.getArmyProfessionalism());
	ASSERT_FALSE(country.isColony());
	ASSERT_FALSE(country.isCustom());
	ASSERT_TRUE(country.getProvinces().empty());
}

TEST(EU4World_Country_EU4CountryTests, primitivesCanBeLoaded)
{
	const auto country = prepCountry(
		 "capital = 131 technology_group = western primary_culture = croatian religion = catholic stability = 2 average_autonomy = 30\n"
		 "technology = { adm_tech = 1 dip_tech = 2 mil_tech = 3 } institutions = { 1 0 1 } isolationism = 1 liberty_desire = 40\n"
		 "absolutism = 50 army_tradition = 60 navy_tradition = 70 army_professionalism = 0.8\n");

	ASSERT_EQ(131, country.getCapital());
	ASSERT_EQ("western", country.getTechGroup());
	ASSERT_EQ("croatian", country.getPrimaryCulture());
	ASSERT_EQ("catholic", country.getReligion());
	ASSERT_EQ(2, country.getStability());
	ASSERT_EQ(30, country.getAverageAutonomy());
	ASSERT_EQ(1, country.getAdmTech());
	ASSERT_EQ(2, country.getDipTech());
	ASSERT_EQ(3, country.getMilTech());
	ASSERT_EQ(2, country.numEmbracedInstitutions());
	ASSERT_EQ(1, country.getIsolationism());
	ASSERT_EQ(40, country.getLibertyDesire());
	ASSERT_EQ(50, country.getAbsolutism());
	ASSERT_EQ(60, country.getArmyTradition());
	ASSERT_EQ(70, country.getNavyTradition());
	ASSERT_EQ(0.8, country.getArmyProfessionalism());
}

TEST(EU4World_Country_EU4CountryTests, modifiersFlagsPoliciesAndIdeasCanBePinged)
{
	const auto country = prepCountry(
		 "modifier = { modifier = sunday_schools } flags = { some_flag = 1700.1.1 } active_policy = { policy = the_combination_act }\n"
		 "active_idea_groups = { trade_ideas = 7 naval_ideas = 3 } government = { government = monarchy reform_stack = { reforms = { feudalism } } }\n");

	ASSERT_TRUE(country.hasModifier("sunday_schools"));
	ASSERT_FALSE(country.hasModifier("no_schools"));
	ASSERT_TRUE(country.hasFlag("some_flag"));
	ASSERT_FALSE(country.hasFlag("other_flag"));
	ASSERT_TRUE(country.getPolicies().contains("the_combination_act"));
	ASSERT_TRUE(country.hasNationalIdea("trade_ideas"));
	ASSERT_FALSE(country.hasNationalIdea("naval_ideas")); // Incomplete.
	ASSERT_EQ("monarchy", country.getGovernment());
	ASSERT_TRUE(country.hasReform("feudalism"));
}

TEST(EU4World_Country_EU4CountryTests, missingCultureAndReligionAreTakenFromHistory)
{
	const auto country = prepCountry("history = { primary_culture = croatian religion = catholic }");

	ASSERT_EQ("croatian", country.getPrimaryCulture());
	ASSERT_EQ("catholic", country.getReligion());
}

TEST(EU4World_Country_EU4CountryTests, scoreIsSumOfAgeScoresInNewSaves)
{
	ASSERT_EQ(60, prepCountry("age_score = { 10 20 30 }").getScore());
	ASSERT_EQ(5, prepCountry("score = 5 age_score = { 10 20 30 }", "CRO", "1.25").getScore());
}

TEST(EU4World_Country_EU4CountryTests, customNationsAreRecognizedByTag)
{
	ASSERT_TRUE(prepCountry("", "D01").isCustom());
	ASSERT_FALSE(prepCountry("", "DAL").isCustom());
}

TEST(EU4World_Country_EU4CountryTests, legitimacyDependsOnGovernment)
{
	const std::string legitimacies = "legitimacy = 1 devotion = 2 republican_tradition = 3 horde_unity = 4 ";

	ASSERT_EQ(1, prepCountry(legitimacies + "government = { government = monarchy }").getLegitimacy());
	ASSERT_EQ(2, prepCountry(legitimacies + "government = { government = theocracy }").getLegitimacy());
	ASSERT_EQ(3, prepCountry(legitimacies + "government = { government = republic }").getLegitimacy());
	ASSERT_EQ(4, prepCountry(legitimacies + "government = { government = tribe }").getLegitimacy());
	ASSERT_EQ(50, prepCountry(legitimacies + "government = { government = native }").getLegitimacy());
}

TEST(EU4World_Country_EU4CountryTests, shogunAndDaimyosAreRecognizedByReforms)
{
	const auto shogun = prepCountry("government = { government = monarchy reform_stack = { reforms = { shogunate } } }");
	const auto daimyo = prepCountry("government = { government = monarchy reform_stack = { reforms = { indep_daimyo } } }");

	ASSERT_TRUE(shogun.getPossibleShogun());
	ASSERT_FALSE(shogun.getPossibleDaimyo());
	ASSERT_FALSE(daimyo.getPossibleShogun());
	ASSERT_TRUE(daimyo.getPossibleDaimyo());
}

TEST(EU4World_Country_EU4CountryTests, investmentsAreAveragesOfIdeasAndReforms)
{
	// Effects are on a scale from 0 to 10, 5 being neutral.
	const auto country = prepCountry(
		 "active_idea_groups = { quality_ideas = 7 naval_ideas = 7 } government = { government = monarchy reform_stack = { reforms = { feudalism } } }",
		 "CRO",
		 "1.37",
		 "quality_ideas = { army = 10 navy = 6 } naval_ideas = { navy = 10 } feudalism = { army = 7 liberty = 3 }");

	ASSERT_EQ(3.5, country.getArmy());
	ASSERT_EQ(3, country.getNavy());
	ASSERT_EQ(-2, country.getLiberty());
	ASSERT_EQ(0, country.getCommerce());
}

TEST(EU4World_Country_EU4CountryTests, libertyDesireOfColoniesFollowsAttitudeTowardOverlord)
{
	const auto getLibertyDesire = [](const std::string& attitude) {
		return prepCountry("colonial_parent = SPA overlord = SPA liberty_desire = 42 active_relations = { SPA = { attitude = " + attitude + " } }")
			 .getLibertyDesire();
	};

	ASSERT_EQ(95, getLibertyDesire("attitude_rebellious"));
	ASSERT_EQ(90, getLibertyDesire("attitude_disloyal"));
	ASSERT_EQ(90, getLibertyDesire("attitude_disloyal_vassal"));
	ASSERT_EQ(85, getLibertyDesire("attitude_outraged"));
	ASSERT_EQ(80, getLibertyDesire("attitude_rivalry"));
	ASSERT_EQ(75, getLibertyDesire("attitude_hostile"));
	ASSERT_EQ(65, getLibertyDesire("attitude_threatened"));
	ASSERT_EQ(50, getLibertyDesire("attitude_neutral"));
	ASSERT_EQ(35, getLibertyDesire("attitude_defensive"));
	ASSERT_EQ(20, getLibertyDesire("attitude_domineering"));
	ASSERT_EQ(15, getLibertyDesire("attitude_protective"));
	ASSERT_EQ(10, getLibertyDesire("attitude_allied"));
	ASSERT_EQ(10, getLibertyDesire("attitude_friendly"));
	ASSERT_EQ(5, getLibertyDesire("attitude_loyal"));
	ASSERT_EQ(5, getLibertyDesire("attitude_overlord"));
	ASSERT_EQ(5, getLibertyDesire("attitude_vassal"));
	ASSERT_EQ(95, getLibertyDesire("attitude_nonsense"));
}

TEST(EU4World_Country_EU4CountryTests, libertyDesireOfIndependentCountriesIsLeftAlone)
{
	const auto country = prepCountry("liberty_desire = 42 active_relations = { SPA = { attitude = attitude_rebellious } }");

	ASSERT_EQ(42, country.getLibertyDesire());
}

TEST(EU4World_Country_EU4CountryTests, countryWeightIsSumOfProvinceWeights)
{
	EU4::Country country;
	country.addProvince(prepProvince("owner = CRO base_tax = 3 base_production = 1"));
	country.addProvince(prepProvince("owner = CRO base_production = 4"));

	ASSERT_EQ(8, country.getCountryWeight());
}

TEST(EU4World_Country_EU4CountryTests, manufactoriesAreCounted)
{
	auto country = prepCountry("");
	country.addProvince(prepProvince("buildings = { weapons = yes wharf = yes }"));
	country.addProvince(prepProvince("buildings = { furnace = yes temple = yes }"));

	country.buildManufactoryCount({});

	ASSERT_EQ(5, country.getManufactoryCount()); // Furnaces count for three.
	ASSERT_EQ(2.5, country.getManufactoryDensity());
}

TEST(EU4World_Country_EU4CountryTests, subjectsGiveHalfOfManufactoriesToOverlord)
{
	const auto overlord = std::make_shared<EU4::Country>(prepCountry("", "SPA"));
	auto subject = prepCountry("overlord = SPA");
	subject.addProvince(prepProvince("buildings = { weapons = yes wharf = yes mills = yes textile = yes }"));

	subject.buildManufactoryCount({{"SPA", overlord}});

	ASSERT_EQ(2, subject.getManufactoryCount());
	ASSERT_EQ(2, overlord->getManufactoryCount());
}

TEST(EU4World_Country_EU4CountryTests, countryTakesEverythingFromEatenCountry)
{
	auto country = prepCountry("technology = { adm_tech = 20 dip_tech = 20 mil_tech = 20 }");
	country.addProvince(prepProvince("owner = CRO"));
	const auto target = std::make_shared<EU4::Country>(prepCountry("technology = { adm_tech = 10 dip_tech = 10 mil_tech = 10 } army = { }", "DAL"));
	const auto province = prepProvince("owner = DAL controller = DAL cores = { DAL }");
	target->addProvince(province);
	target->addCore(province);

	country.eatCountry(target);

	ASSERT_EQ("CRO", province->getOwnerString());
	ASSERT_EQ("CRO", province->getControllerString());
	ASSERT_EQ(std::set<std::string>{"CRO"}, province->getCores());
	ASSERT_EQ(2, country.getProvinces().size());
	ASSERT_EQ(1, country.getCores().size());
	ASSERT_EQ(1, country.getArmies().size());
	ASSERT_EQ(15, country.getAdmTech()); // Weighted by number of provinces.
	ASSERT_TRUE(target->getProvinces().empty());
	ASSERT_TRUE(target->getCores().empty());
}

TEST(EU4World_Country_EU4CountryTests, countryCannotEatItself)
{
	auto country = prepCountry("");
	const auto sameCountry = std::make_shared<EU4::Country>(prepCountry(""));
	sameCountry->addProvince(prepProvince("owner = CRO"));

	country.eatCountry(sameCountry);

	ASSERT_TRUE(country.getProvinces().empty());
	ASSERT_EQ(1, sameCountry->getProvinces().size());
}

TEST(EU4World_Country_EU4CountryTests, armiesCanBeTaken)
{
	auto country = prepCountry("");
	const auto target = std::make_shared<EU4::Country>(prepCountry("army = { } navy = { }", "DAL"));

	country.takeArmies(target);

	ASSERT_EQ(2, country.getArmies().size());
	ASSERT_TRUE(target->getArmies().empty());
}

TEST(EU4World_Country_EU4CountryTests, missingLocalizationsFallBackToBaseNames)
{
	auto country = prepCountry("name = Croatia adjective = Croatian");
	ASSERT_EQ("Croatia", country.getName("german"));
	ASSERT_EQ("Croatian", country.getAdjective("german"));

	country.setLocalizationName("german", "Kroatien");
	country.setLocalizationAdjective("english", "Croat");
	country.setLocalizationAdjective("german", "Kroatisch");

	ASSERT_EQ("Kroatien", country.getName("german"));
	ASSERT_EQ("Croatia", country.getName("french"));
	ASSERT_EQ("Kroatisch", country.getAdjective("german"));
	ASSERT_EQ("Croat", country.getAdjective("french"));
}

TEST(EU4World_Country_EU4CountryTests, singleLetterNamesAreDoubled)
{
	// Vic2 crashes on those.
	EU4::Country country;
	country.setLocalizationName("english", "U");

	ASSERT_EQ("UU", country.getName("english"));
}
