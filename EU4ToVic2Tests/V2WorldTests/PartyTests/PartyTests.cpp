#include "Party/Party.h"
#include "gtest/gtest.h"

TEST(V2World_PartyTests, partyTakesPropertiesFromItsType)
{
	std::stringstream input;
	input << "name = \"CRO_liberal\"\n";
	input << "ideology = liberal\n";
	input << "economic_policy = laissez_faire\n";
	const V2::Party party{mappers::PartyType(input)};

	ASSERT_EQ("CRO_liberal", party.getName());
	ASSERT_EQ("liberal", party.getIdeology());
	ASSERT_EQ("laissez_faire", party.getPolicies().at("economic_policy"));
}

TEST(V2World_PartyTests, partyIsActiveOnlyBetweenItsDates)
{
	std::stringstream input;
	input << "start_date = 1830.1.1\n";
	input << "end_date = 1850.1.1\n";
	const V2::Party party{mappers::PartyType(input)};

	ASSERT_FALSE(party.isActiveOn(date("1829.12.31")));
	ASSERT_TRUE(party.isActiveOn(date("1836.1.1")));
	ASSERT_FALSE(party.isActiveOn(date("1850.1.2")));
}

TEST(V2World_PartyTests, startDateCanBeMoved)
{
	std::stringstream input;
	input << "start_date = 1840.1.1\n";
	input << "end_date = 1850.1.1\n";
	V2::Party party{mappers::PartyType(input)};

	party.setStartDate("1680.1.1");

	ASSERT_TRUE(party.isActiveOn(date("1836.1.1")));
}

TEST(V2World_PartyTests, existingPolicyIsNotOverridden)
{
	std::stringstream input;
	input << "economic_policy = laissez_faire\n";
	V2::Party party{mappers::PartyType(input)};

	party.addPolicy("economic_policy", "planned_economy");
	party.addPolicy("war_policy", "jingoism");

	ASSERT_EQ("laissez_faire", party.getPolicies().at("economic_policy"));
	ASSERT_EQ("jingoism", party.getPolicies().at("war_policy"));
}

TEST(V2World_PartyTests, partyIsOutput)
{
	std::stringstream input;
	input << "name = \"CRO_liberal\"\n";
	input << "start_date = 1830.1.1\n";
	input << "end_date = 1850.1.1\n";
	input << "ideology = liberal\n";
	input << "economic_policy = laissez_faire\n";
	const V2::Party party{mappers::PartyType(input)};

	std::stringstream output;
	output << party;

	std::stringstream expected;
	expected << "\n";
	expected << "party = {\n";
	expected << "\tname = \"CRO_liberal\"\n";
	expected << "\tstart_date = 1830.1.1\n";
	expected << "\tend_date = 1850.1.1\n\n";
	expected << "\tideology = liberal\n\n";
	expected << "\teconomic_policy = laissez_faire\n";
	expected << "}\n";
	ASSERT_EQ(expected.str(), output.str());
}
