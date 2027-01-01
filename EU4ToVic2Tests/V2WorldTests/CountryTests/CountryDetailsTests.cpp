#include "Country/CountryDetails.h"
#include "gmock/gmock-matchers.h"
#include "gtest/gtest.h"
using testing::ElementsAre;

TEST(V2World_CountryDetailsTests, detailsDefaultToUncivilizedMonarchy)
{
	std::stringstream input;
	const V2::CountryDetails details(input);

	ASSERT_EQ("dummy", details.primaryCulture);
	ASSERT_EQ("dummy_religion", details.religion);
	ASSERT_EQ("absolute_monarchy", details.government);
	ASSERT_EQ("nv_order", details.nationalValue);
	ASSERT_FALSE(details.civilized);
	ASSERT_TRUE(details.isReleasableVassal);
	ASSERT_EQ(0, details.capital);
	ASSERT_TRUE(details.parties.empty());
	ASSERT_EQ(nullptr, details.unitNames);
}

TEST(V2World_CountryDetailsTests, historyFileCanBeLoaded)
{
	std::stringstream input;
	input << "capital = 623\n";
	input << "primary_culture = croat\n";
	input << "religion = catholic\n";
	input << "government = democracy\n";
	input << "nationalvalue = nv_liberty\n";
	input << "civilized = yes\n";
	input << "is_releasable_vassal = no\n";
	input << "consciousness = 2.5\n";
	input << "nonstate_consciousness = 1.5\n";
	const V2::CountryDetails details(input);

	ASSERT_EQ(623, details.capital);
	ASSERT_EQ("croat", details.primaryCulture);
	ASSERT_EQ("catholic", details.religion);
	ASSERT_EQ("democracy", details.government);
	ASSERT_EQ("nv_liberty", details.nationalValue);
	ASSERT_TRUE(details.civilized);
	ASSERT_FALSE(details.isReleasableVassal);
	ASSERT_EQ(2.5, details.consciousness);
	ASSERT_EQ(1.5, details.nonstateConsciousness);
}

TEST(V2World_CountryDetailsTests, commonFileCanBeLoaded)
{
	std::stringstream input;
	input << "color = { 1 2 3 }\n";
	input << "graphical_culture = EuropeanGC\n";
	input << "party = { name = \"CRO_liberal\" ideology = liberal }\n";
	input << "party = { name = \"CRO_reactionary\" ideology = reactionary }\n";
	input << "unit_names = { frigate = { Galeb } }\n";
	const V2::CountryDetails details(input);

	ASSERT_EQ("= { 1 2 3 }", details.colorString);
	ASSERT_EQ("EuropeanGC", details.graphicalCulture);
	ASSERT_EQ(2, details.parties.size());
	ASSERT_EQ("CRO_liberal", details.parties[0].getName());
	ASSERT_EQ("CRO_reactionary", details.parties[1].getName());
	ASSERT_THAT(details.unitNames->getFrigates(), ElementsAre("Galeb"));
}

TEST(V2World_CountryDetailsTests, onlyNewWorldFlagIsImported)
{
	std::stringstream input;
	input << "set_country_flag = some_flag\n";
	input << "set_country_flag = new_world_nation\n";
	const V2::CountryDetails details(input);

	ASSERT_THAT(details.countryFlags, ElementsAre("new_world_nation"));
}
