#include "Configuration.h"
#include "Country/Countries.h"
#include "Country/Country.h"
#include "CountryMappings/CountryMappings.h"
#include "CultureGroups/CultureGroupsManager.h"
#include "CultureMapper/CultureMapper.h"
#include "GovernmentMapper/GovernmentMapper.h"
#include "LeaderTraits/LeaderTraitMapper.h"
#include "PartyNames/PartyNameMapper.h"
#include "PartyTypes/PartyTypeMapper.h"
#include "PortProvinces/PortProvinces.h"
#include "Regions/Regions.h"
#include "ReligionMapper/ReligionMapper.h"
#include "StartingInventionMapper/StartingInventionMapper.h"
#include "StartingTechMapper/StartingTechMapper.h"
#include "TechGroups/TechGroupsMapper.h"
#include "TechSchools/TechSchoolMapper.h"
#include "gmock/gmock-matchers.h"
#include "gtest/gtest.h"
using testing::HasSubstr;
using testing::Not;
using testing::UnorderedElementsAre;

namespace
{
std::shared_ptr<V2::Province> prepProvince(const int id, const std::string& rgo = {})
{
	std::stringstream emptyInput;
	std::stringstream navalBaseInput;
	navalBaseInput << "1 = { building_position = { naval_base = yes } }\n";
	navalBaseInput << "2 = { building_position = { naval_base = yes } }\n";
	auto province = std::make_shared<V2::Province>(std::to_string(id) + " - Province.txt",
		 mappers::ClimateMapper(emptyInput),
		 mappers::TerrainDataMapper(emptyInput),
		 V2::ProvinceNameParser(emptyInput),
		 mappers::NavalBaseMapper(navalBaseInput));
	province->setRgoType(rgo);
	return province;
}

mappers::PortProvinces prepPortProvinces(const std::string& script = {})
{
	std::stringstream input;
	input << script;
	return mappers::PortProvinces(input);
}

mappers::ProvinceMapper prepProvinceMapper()
{
	std::stringstream input;
	input << "0.0.0.0 = {\n";
	input << "\tlink = { eu4 = 131 v2 = 623 }\n";
	input << "\tlink = { eu4 = 151 v2 = 860 v2 = 859 v2 = 858 } # Constantinople -> Istanbul, Gallipoli, Kirklareli\n";
	input << "}\n";
	std::stringstream colonialInput;
	return mappers::ProvinceMapper(input, colonialInput, Configuration());
}

V2::Country prepCountry()
{
	std::stringstream partyNameInput;
	partyNameInput << "conservative = { english = \"Conservative Party\" }\n";
	partyNameInput << "liberal = { english = \"Liberal Party\" }\n";
	partyNameInput << "futurist = { english = \"Futurist Party\" }\n";
	std::stringstream partyTypeInput;
	partyTypeInput << "conservative = { ideology = conservative start_date = 1000.1.1 end_date = 2000.1.1 }\n";
	partyTypeInput << "liberal = { ideology = liberal start_date = 1680.1.1 end_date = 2000.1.1 }\n";
	return V2::Country("CRO", std::string("Croatia.txt"), mappers::PartyNameMapper(partyNameInput), mappers::PartyTypeMapper(partyTypeInput));
}

// Initializes CRO from EU4 CRO with the given save data. Idea effects are on a scale from 0 to 10, 5 being neutral.
V2::Country prepCountry(const std::string& eu4Input, const std::string& ideaEffects = {}, const bool revolutionary = false, const bool landed = false)
{
	std::stringstream ideaInput;
	ideaInput << ideaEffects;
	const mappers::IdeaEffectMapper ideaEffectMapper(ideaInput);
	std::stringstream eu4CountriesInput;
	eu4CountriesInput << "CRO = { " << eu4Input << " } TUR = { }\n";
	const EU4::Countries eu4Countries(GameVersion("1.37"), eu4CountriesInput, ideaEffectMapper);
	eu4Countries.getTheCountries().at("CRO")->viveLaRevolution(revolutionary);
	std::stringstream provinceInput;
	if (landed)
		eu4Countries.getTheCountries().at("CRO")->addProvince(std::make_shared<EU4::Province>("-131", provinceInput));

	std::stringstream titleInput;
	std::stringstream regionsInput;
	std::stringstream colonialTagInput;
	std::stringstream mappingInput;
	mappingInput << "link = { eu4 = CRO v2 = CRO } link = { eu4 = TUR v2 = TUR }\n";
	mappers::CountryMappings countryMappings(mappingInput, titleInput, regionsInput, colonialTagInput);
	std::stringstream cultureGroupsInput;
	countryMappings.createMappings(std::make_shared<mappers::CultureGroupsManager>(cultureGroupsInput), eu4Countries.getTheCountries(), prepProvinceMapper());

	std::stringstream areasInput;
	const EU4::Areas areas(areasInput);
	std::stringstream techSchoolInput;
	std::stringstream cultureInput;
	cultureInput << "link = { eu4 = croatian vic2 = croat }\n";
	std::stringstream religionInput;
	religionInput << "link = { eu4 = catholic v2 = catholic } link = { eu4 = protestant v2 = protestant }\n";
	std::stringstream governmentInput;
	governmentInput << "prussian_constitutionalism = { monarchy }\n";
	governmentInput << "democracy = { republic }\n";

	auto country = prepCountry();
	country.initFromEU4Country(EU4::Regions(areas),
		 eu4Countries.getTheCountries().at("CRO"),
		 mappers::TechSchoolMapper(techSchoolInput),
		 mappers::CultureMapper(cultureInput),
		 ideaEffectMapper,
		 mappers::ReligionMapper(religionInput),
		 prepProvinceMapper(),
		 mappers::GovernmentMapper(governmentInput),
		 countryMappings);
	return country;
}

std::string outputHistory(const V2::Country& country)
{
	std::stringstream output;
	output << country;
	return output.str();
}

std::shared_ptr<V2::Factory> prepFactory(const std::string& input, const std::string& tech = {}, const std::string& invention = {})
{
	std::stringstream factoryInput;
	factoryInput << input;
	mappers::FactoryType factoryType(factoryInput, "lumber_mill");
	factoryType.assignTechsAndCounts(tech, invention, 1);
	return std::make_shared<V2::Factory>(factoryType);
}
} // namespace

TEST(V2World_CountryTests, newCountryTakesPartiesFromBlobs)
{
	const auto country = prepCountry();

	ASSERT_TRUE(country.isNewCountry());
	ASSERT_EQ(2, country.getParties().size()); // There is no type for futurists.
	ASSERT_EQ("CRO_conservative", country.getParties()[0].getName());
	ASSERT_EQ("CRO_liberal", country.getParties()[1].getName());
}

TEST(V2World_CountryTests, policiesAreAddedToNamedParty)
{
	auto country = prepCountry();

	country.addPolicy("CRO_liberal", "war_policy", "pacifism");
	country.addPolicy("CRO_missing", "war_policy", "jingoism");

	ASSERT_TRUE(country.getParties()[0].getPolicies().empty());
	ASSERT_EQ("pacifism", country.getParties()[1].getPolicies().at("war_policy"));
}

TEST(V2World_CountryTests, missingRelationIsCreated)
{
	V2::Country country;

	country.getRelation("TUR").setLevel(4);

	ASSERT_EQ(1, country.getRelations().size());
	ASSERT_EQ(4, country.getRelation("TUR").getLevel());
}

TEST(V2World_CountryTests, countryIsInitializedFromEU4)
{
	const auto country = prepCountry(
		 "capital = 131 primary_culture = croatian religion = catholic government = { government = monarchy }\n"
		 "active_relations = { TUR = { value = -100 } } legitimacy = 100 stability = 3 average_autonomy = 50\n");

	const auto history = outputHistory(country);

	ASSERT_EQ("CRO", country.getSourceCountry()->getTag());
	ASSERT_THAT(history, HasSubstr("capital = 623\n"));
	ASSERT_THAT(history, HasSubstr("primary_culture = croat\n"));
	ASSERT_THAT(history, HasSubstr("religion = catholic\n"));
	ASSERT_THAT(history, HasSubstr("government = prussian_constitutionalism\n"));
	ASSERT_THAT(history, HasSubstr("literacy = 0.4\n"));
	ASSERT_THAT(history, HasSubstr("\nconsciousness = 1\n"));
	ASSERT_THAT(history, HasSubstr("nonstate_consciousness= 0.5\n"));
	ASSERT_THAT(history, HasSubstr("oob = \"CRO_OOB.txt\"\n"));
	ASSERT_THAT(history, HasSubstr("set_country_flag = eu4_country_CRO\n"));
	auto relations = country;
	ASSERT_EQ(-100, relations.getRelation("TUR").getRelations());
}

TEST(V2World_CountryTests, capitalIsTheFirstProvinceOfItsLink)
{
	const auto country = prepCountry("capital = 151");

	ASSERT_EQ(860, country.getCapital());
}

TEST(V2World_CountryTests, capitalStaysInTheFirstProvinceOfItsLinkWhenOwned)
{
	auto country = prepCountry("capital = 151");
	country.addProvince(prepProvince(858));
	country.addProvince(prepProvince(860));

	country.moveCapitalToOwnedProvince(prepProvinceMapper());

	ASSERT_EQ(860, country.getCapital());
}

TEST(V2World_CountryTests, capitalMovesToTheNextOwnedProvinceOfItsLink)
{
	auto country = prepCountry("capital = 151");
	country.addProvince(prepProvince(858));
	country.addProvince(prepProvince(859));

	country.moveCapitalToOwnedProvince(prepProvinceMapper());

	ASSERT_EQ(859, country.getCapital());
}

TEST(V2World_CountryTests, capitalDoesNotMoveOutsideItsLink)
{
	auto country = prepCountry("capital = 151");
	country.addProvince(prepProvince(623));

	country.moveCapitalToOwnedProvince(prepProvinceMapper());

	ASSERT_EQ(860, country.getCapital());
}

TEST(V2World_CountryTests, onlyLandedCountriesWarnAboutMissingReligion)
{
	const auto logFor = [](const bool landed) {
		const std::stringstream log;
		auto* stdOutBuf = std::cout.rdbuf();
		std::cout.rdbuf(log.rdbuf());
		const auto country = prepCountry("primary_culture = croatian", {}, false, landed);
		std::cout.rdbuf(stdOutBuf);

		EXPECT_THAT(outputHistory(country), HasSubstr("religion = dummy_religion\n")); // Resolved in game.
		return log.str();
	};

	EXPECT_THAT(logFor(true), HasSubstr("No religion mapping defined for"));
	EXPECT_THAT(logFor(false), Not(HasSubstr("No religion mapping defined for")));
}

TEST(V2World_CountryTests, schoolsAndProtestantismImproveLiteracy)
{
	const auto country = prepCountry("religion = protestant modifier = { modifier = sunday_schools } modifier = { modifier = the_education_act }");

	ASSERT_THAT(outputHistory(country), HasSubstr("literacy = 0.6\n"));
}

TEST(V2World_CountryTests, literacyInvestmentScalesLiteracy)
{
	const auto country = prepCountry("active_idea_groups = { school_ideas = 7 }", "school_ideas = { literacy = 10 }");

	ASSERT_THAT(outputHistory(country), HasSubstr("literacy = 0.6\n")); // 0.4 + 50%
}

TEST(V2World_CountryTests, investmentsAverageIdeasAndGovernment)
{
	const auto country = prepCountry("government = { government = republic } active_idea_groups = { free_ideas = 7 }",
		 "free_ideas = { liberty = 9 equality = 8 } democracy = { liberty = 6 }");

	ASSERT_NEAR(3, country.getNationalValueScores().liberty, 0.001); // Two thirds ideas, one third government.
	ASSERT_NEAR(3, country.getNationalValueScores().equality, 0.001);
	ASSERT_NEAR(0, country.getNationalValueScores().order, 0.001);
}

TEST(V2World_CountryTests, democraciesHaveMinimalReforms)
{
	const auto country = prepCountry("government = { government = republic } active_idea_groups = { oppressive_ideas = 7 }",
		 "oppressive_ideas = { vote_franchise = 0 upper_house_composition = 0 }");

	const auto history = outputHistory(country);

	ASSERT_THAT(history, HasSubstr("vote_franschise=landed_voting\n"));
	ASSERT_THAT(history, HasSubstr("upper_house_composition=state_equal_weight\n"));
}

TEST(V2World_CountryTests, upperHouseAndRulingPartyFollowIdeas)
{
	const auto liberalCountry = prepCountry("active_idea_groups = { liberal_ideas = 7 }", "liberal_ideas = { liberal = 10 }");
	const auto conservativeCountry = prepCountry("active_idea_groups = { mixed_ideas = 7 }", "mixed_ideas = { liberal = 9 reactionary = 9 }");

	const auto liberalHistory = outputHistory(liberalCountry);
	const auto conservativeHistory = outputHistory(conservativeCountry);

	ASSERT_THAT(liberalHistory, HasSubstr("ruling_party = CRO_liberal\n"));
	ASSERT_THAT(liberalHistory, HasSubstr("\tliberal = 22\n\tconservative = 73\n\treactionary = 5\n"));
	ASSERT_THAT(conservativeHistory, HasSubstr("ruling_party = CRO_conservative\n"));
	ASSERT_THAT(conservativeHistory, HasSubstr("\tliberal = 18\n\tconservative = 73\n\treactionary = 9\n"));
}

TEST(V2World_CountryTests, revolutionBringsBourgeoisDictatorship)
{
	const auto country = prepCountry("government = { government = monarchy }", "", true);

	const auto history = outputHistory(country);

	ASSERT_THAT(history, HasSubstr("government = bourgeois_dictatorship\n"));
	ASSERT_THAT(history, HasSubstr("ruling_party = CRO_liberal\n"));
}

TEST(V2World_CountryTests, highestNavalBaseOfStateIsKeptInPort)
{
	const auto deniedPort = prepProvince(1);
	deniedPort->setNavalBaseLevel(3);
	const auto port = prepProvince(2);
	port->setNavalBaseLevel(1);
	const auto state = std::make_shared<V2::State>(1, deniedPort);
	state->addProvince(port);
	V2::Country country;
	country.addProvince(deniedPort);
	country.addProvince(port);

	country.addState(state, prepPortProvinces("denylist = { 1 }"));

	ASSERT_EQ(1, country.getStates().size());
	ASSERT_EQ(0, deniedPort->getNavalBaseLevel());
	ASSERT_EQ(1, port->getNavalBaseLevel());
}

TEST(V2World_CountryTests, factoryNeedsTechAndInvention)
{
	V2::Country country;
	country.setCivilized(true);
	country.addState(std::make_shared<V2::State>(1, prepProvince(1)), prepPortProvinces());
	std::stringstream techInput;
	techInput << "tech = { group = industry name = mechanized_mining score = -1 }\n";
	std::stringstream inventionInput;
	inventionInput << "steam_sawmills = { limit = { mechanized_mining = 1 } }\n";

	ASSERT_FALSE(country.addFactory(prepFactory("", "mechanized_mining", "steam_sawmills")));
	country.setTechs(mappers::StartingTechMapper(techInput), mappers::StartingInventionMapper(inventionInput), 0, 0, 0, 0, 0);
	ASSERT_TRUE(country.addFactory(prepFactory("", "mechanized_mining", "steam_sawmills")));
	ASSERT_FALSE(country.addFactory(prepFactory("", "mechanized_mining", "unknown_invention")));
	ASSERT_EQ(1, country.getNumFactories());
}

TEST(V2World_CountryTests, unlockedFactoryCanBeBuiltAndItsInventionIsKnownAtStart)
{
	V2::Country country;
	country.addState(std::make_shared<V2::State>(1, prepProvince(1)), prepPortProvinces());
	const auto factory = prepFactory("", "mechanized_mining", "steam_sawmills");

	country.unlockFactory(*factory, {"water_wheel_power"});

	ASSERT_TRUE(country.addFactory(factory));
	std::stringstream output;
	output << country;
	ASSERT_NE(std::string::npos, output.str().find("mechanized_mining = 1\n"));
	ASSERT_NE(std::string::npos, output.str().find("water_wheel_power = 1\n"));
	ASSERT_NE(std::string::npos, output.str().find("steam_sawmills = yes\n"));
}

TEST(V2World_CountryTests, factoryIsBuiltInStateWithBestSupply)
{
	const auto cattleState = std::make_shared<V2::State>(1, prepProvince(1, "cattle"));
	const auto timberState = std::make_shared<V2::State>(2, prepProvince(2, "timber"));
	V2::Country country;
	country.addState(cattleState, prepPortProvinces());
	country.addState(timberState, prepPortProvinces());

	ASSERT_TRUE(country.addFactory(prepFactory("input_goods = { timber = 1 }")));

	ASSERT_EQ(0, cattleState->getFactoryCount());
	ASSERT_EQ(1, timberState->getFactoryCount());
}

TEST(V2World_CountryTests, factoriesAreNotBuiltInColoniesOrInlandIfCoastal)
{
	const auto colony = std::make_shared<V2::State>(1, prepProvince(1));
	colony->setColonial(true);
	const auto inlandState = std::make_shared<V2::State>(2, prepProvince(3));
	V2::Country country;
	country.addState(colony, prepPortProvinces());
	country.addState(inlandState, prepPortProvinces());

	ASSERT_FALSE(country.addFactory(prepFactory("is_coastal = yes")));
	ASSERT_TRUE(country.addFactory(prepFactory("")));
	ASSERT_EQ(0, colony->getFactoryCount());
	ASSERT_EQ(1, inlandState->getFactoryCount());
}

TEST(V2World_CountryTests, railroadIsBuiltOnlyInCapitalState)
{
	const auto capital = prepProvince(1);
	const auto otherProvince = prepProvince(2);
	V2::Country country;
	country.setCapital(1);
	country.addState(std::make_shared<V2::State>(1, capital), prepPortProvinces());
	country.addState(std::make_shared<V2::State>(2, otherProvince), prepPortProvinces());

	country.addRailroadtoCapitalState();

	std::stringstream output;
	output << *capital;
	ASSERT_EQ("railroad = 1\n", output.str());
	std::stringstream otherOutput;
	otherOutput << *otherProvince;
	ASSERT_TRUE(otherOutput.str().empty());
}

TEST(V2World_CountryTests, uncivilizedCountriesHaveNoStartingTechs)
{
	std::stringstream techInput;
	techInput << "tech = { group = army name = flintlock_rifles score = -1 }\n";
	const mappers::StartingTechMapper startingTechMapper(techInput);
	std::stringstream inventionInput;
	const mappers::StartingInventionMapper startingInventionMapper(inventionInput);
	V2::Country civilizedCountry;
	civilizedCountry.setCivilized(true);
	V2::Country uncivilizedCountry;

	civilizedCountry.setTechs(startingTechMapper, startingInventionMapper, 0, 0, 0, 0, 0);
	uncivilizedCountry.setTechs(startingTechMapper, startingInventionMapper, 0, 0, 0, 0, 0);

	ASSERT_THAT(outputHistory(civilizedCountry), HasSubstr("flintlock_rifles = 1\n"));
	ASSERT_THAT(outputHistory(uncivilizedCountry), Not(HasSubstr("flintlock_rifles")));
}

TEST(V2World_CountryTests, onlyMaleLeadersInServiceAreConverted)
{
	auto country = prepCountry(
		 "history = {\n"
		 "\t1700.1.1 = { leader = { name = \"Josip\" type = general id = { id = 1 } } }\n"
		 "\t1700.1.2 = { leader = { name = \"Retired\" type = general id = { id = 2 } } }\n"
		 "\t1700.1.3 = { leader = { name = \"Jelena\" type = general female = yes id = { id = 3 } } }\n"
		 "}\n"
		 "leader = { id = 1 } leader = { id = 3 }\n");
	country.addProvince(prepProvince(1));
	std::stringstream traitInput;

	country.convertLeaders(mappers::LeaderTraitMapper(traitInput));

	std::stringstream output;
	country.outputOOB(output);
	ASSERT_THAT(output.str(), HasSubstr("name=\"Josip\""));
	ASSERT_THAT(output.str(), Not(HasSubstr("Retired")));
	ASSERT_THAT(output.str(), Not(HasSubstr("Jelena")));
}

TEST(V2World_CountryTests, techLeadersAreCivilized)
{
	std::stringstream input;
	const mappers::TechGroupsMapper techGroupsMapper(input);
	auto leader = prepCountry("technology = { adm_tech = 30 dip_tech = 30 mil_tech = 30 } institutions = { 1 1 }");
	auto laggard = prepCountry("technology = { adm_tech = 20 dip_tech = 20 mil_tech = 20 } institutions = { 1 0 }");

	leader.convertUncivReforms(V2::CIV_ALGORITHM::newer, 90, 2, techGroupsMapper);
	laggard.convertUncivReforms(V2::CIV_ALGORITHM::newer, 90, 2, techGroupsMapper);

	ASSERT_TRUE(leader.isCivilized());
	ASSERT_FALSE(leader.getUncivReforms());
	ASSERT_FALSE(laggard.isCivilized());
	ASSERT_TRUE(laggard.getUncivReforms());
}

TEST(V2World_CountryTests, westernTechGroupIsCivilizedInOldSaves)
{
	std::stringstream input;
	const mappers::TechGroupsMapper techGroupsMapper(input);
	auto westernCountry = prepCountry("technology_group = western technology = { adm_tech = 3 mil_tech = 3 }");
	auto muslimCountry = prepCountry("technology_group = muslim technology = { adm_tech = 3 mil_tech = 3 }");

	westernCountry.convertUncivReforms(V2::CIV_ALGORITHM::older, 0, 0, techGroupsMapper);
	muslimCountry.convertUncivReforms(V2::CIV_ALGORITHM::older, 0, 0, techGroupsMapper);

	ASSERT_TRUE(westernCountry.isCivilized());
	ASSERT_FALSE(muslimCountry.isCivilized());
}

TEST(V2World_CountryTests, yearCapFactorHitsCurve)
{
	ASSERT_NEAR(0.15, V2::Country::yearCapFactor(date("1350.1.1")), 0.01);
	ASSERT_NEAR(0.2, V2::Country::yearCapFactor(date("1490.1.1")), 0.01);
	ASSERT_NEAR(0.3, V2::Country::yearCapFactor(date("1650.1.1")), 0.015);
	ASSERT_NEAR(0.5, V2::Country::yearCapFactor(date("1750.1.1")), 0.01);
	ASSERT_NEAR(0.85, V2::Country::yearCapFactor(date("1821.1.1")), 0.01);
	ASSERT_DOUBLE_EQ(1, V2::Country::yearCapFactor(date("1836.1.1")));
	ASSERT_DOUBLE_EQ(1, V2::Country::yearCapFactor(date("1900.1.1")));
}

TEST(V2World_CountryTests, literacyDropsOnlyIfGameStartsAtEarlyEU4Date)
{
	const auto convertHistory = [](const Configuration::STARTDATE startDate) {
		std::stringstream input;
		auto country = prepCountry("technology = { adm_tech = 30 dip_tech = 30 mil_tech = 30 }");
		theConfiguration.setLastEU4Date(date("1750.1.1"));
		theConfiguration.setStartDate(startDate);
		country.convertUncivReforms(V2::CIV_ALGORITHM::newer, 90, 0, mappers::TechGroupsMapper(input));
		theConfiguration.setStartDate(Configuration::STARTDATE::Vanilla);
		theConfiguration.setLastEU4Date(date());
		return outputHistory(country);
	};

	ASSERT_THAT(convertHistory(Configuration::STARTDATE::Vanilla), HasSubstr("literacy = 0.4\n"));
	ASSERT_THAT(convertHistory(Configuration::STARTDATE::Dynamic), HasSubstr("literacy = 0.199")); // about half of it in 1750
}

TEST(V2World_CountryTests, landlessCountriesCopyReformsFromCapitalOwner)
{
	const auto civilizedOwner = [] {
		auto country = prepCountry("active_idea_groups = { free_ideas = 7 }", "free_ideas = { vote_franchise = 10 }");
		country.setCivilized(true);
		return country;
	}();
	V2::Country country;

	country.convertLandlessReforms(civilizedOwner);

	ASSERT_THAT(outputHistory(country), HasSubstr("vote_franschise=universal_voting\n"));
}

TEST(V2World_CountryTests, HPMNationalValuesDependOnPoliciesAndTraditions)
{
	const std::string noTraditions = "army_tradition = 0 navy_tradition = 0 army_professionalism = 0 absolutism = 0 ";
	auto productiveCountry = prepCountry(noTraditions + "active_policy = { policy = the_combination_act } active_policy = { policy = the_importation_act } " +
													 "active_policy = { policy = cloth_quality_edict } active_policy = { policy = public_road_act }");
	auto orderedCountry = prepCountry("army_tradition = 60 navy_tradition = 0 army_professionalism = 0 absolutism = 80");
	auto autocraticCountry = prepCountry("army_tradition = 0 navy_tradition = 0 army_professionalism = 0 absolutism = 80");
	auto traditionalCountry = prepCountry(noTraditions);
	auto equalCountry = prepCountry("army_tradition = 60 navy_tradition = 0 army_professionalism = 0 absolutism = 80");
	equalCountry.setNationalValue("nv_equality");

	productiveCountry.setHpmNationalValues();
	orderedCountry.setHpmNationalValues();
	autocraticCountry.setHpmNationalValues();
	traditionalCountry.setHpmNationalValues();
	equalCountry.setHpmNationalValues();

	ASSERT_THAT(outputHistory(productiveCountry), HasSubstr("nationalvalue = nv_productivity\n"));
	ASSERT_THAT(outputHistory(orderedCountry), HasSubstr("nationalvalue = nv_order\n"));
	ASSERT_THAT(outputHistory(autocraticCountry), HasSubstr("nationalvalue = nv_autocracy\n"));
	ASSERT_THAT(outputHistory(traditionalCountry), HasSubstr("nationalvalue = nv_tradition\n"));
	ASSERT_THAT(outputHistory(equalCountry), HasSubstr("nationalvalue = nv_equality\n"));
}

TEST(V2World_CountryTests, colonyIsAbsorbed)
{
	auto overlord = prepCountry("");
	auto colony = prepCountry("");
	const auto province = prepProvince(1);
	province->setOwner("C00");
	colony.addProvince(province);
	colony.addDecision("enable_panama_canal");

	overlord.absorbColony(colony);

	ASSERT_EQ("CRO", province->getOwner());
	ASSERT_EQ("CRO", province->getController());
	ASSERT_EQ(2, province->getColonyLevel());
	ASSERT_TRUE(province->isTerritorialCore());
	ASSERT_TRUE(colony.getProvinces().empty());
	ASSERT_THAT(outputHistory(overlord), HasSubstr("decision = enable_panama_canal\n"));
}

TEST(V2World_CountryTests, countryIsOutsideVNScopeIfNoneOfItsProvincesAreMapped)
{
	const auto provinceMapper = prepProvinceMapper();
	V2::Country country;
	ASSERT_FALSE(country.isCountryOutsideVNScope(provinceMapper));

	country.addProvince(prepProvince(1));
	ASSERT_TRUE(country.isCountryOutsideVNScope(provinceMapper));

	country.addProvince(prepProvince(623));
	ASSERT_FALSE(country.isCountryOutsideVNScope(provinceMapper));
}

TEST(V2World_CountryTests, commonsAreOutputWithDefaultGraphics)
{
	auto country = prepCountry();

	std::stringstream output;
	country.outputCommons(output);

	ASSERT_TRUE(output.str().starts_with("graphical_culture = UsGC\n"));
	ASSERT_THAT(output.str(), HasSubstr("name = \"CRO_conservative\"\n"));
	ASSERT_THAT(output.str(), HasSubstr("name = \"CRO_liberal\"\n"));
}

TEST(V2World_CountryTests, flagsAndDecisionsAreOutput)
{
	auto country = prepCountry();
	country.addCountryFlag("some_flag");
	country.addDecision("enable_suez_canal");

	const auto history = outputHistory(country);

	ASSERT_THAT(history, HasSubstr("set_country_flag = some_flag\n"));
	ASSERT_THAT(history, HasSubstr("1.1.1 = {\n\tdecision = enable_suez_canal\n}\n"));
	ASSERT_THAT(history, HasSubstr("set_country_flag = vic2_country_CRO\n"));
}
