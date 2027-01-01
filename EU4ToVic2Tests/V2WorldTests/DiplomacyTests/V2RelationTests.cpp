#include "Diplomacy/Relation.h"
#include "gtest/gtest.h"

TEST(V2World_RelationTests, newRelationIsNeutral)
{
	const V2::Relation relation("CRO");

	ASSERT_EQ("CRO", relation.getTarget());
	ASSERT_EQ(0, relation.getRelations());
	ASSERT_EQ(0, relation.getInfluence());
	ASSERT_EQ(2, relation.getLevel());
}

TEST(V2World_RelationTests, relationIsImportedFromEU4)
{
	std::stringstream input;
	input << "value = 125\n";
	input << "military_access = yes\n";
	EU4::EU4RelationDetails eu4Relation(input);

	const V2::Relation relation("CRO", eu4Relation);
	std::stringstream output;
	output << relation;

	std::stringstream expected;
	expected << "CRO = {\n";
	expected << "\tvalue = 125\n";
	expected << "\tmilitary_access = yes\n";
	expected << "\tlevel = 2\n";
	expected << "}\n";
	ASSERT_EQ(expected.str(), output.str());
}

TEST(V2World_RelationTests, invalidLevelsAreIgnored)
{
	V2::Relation relation("CRO");

	relation.setLevel(-1);
	ASSERT_EQ(2, relation.getLevel());
	relation.setLevel(6);
	ASSERT_EQ(2, relation.getLevel());
	relation.setLevel(5);
	ASSERT_EQ(5, relation.getLevel());
}

TEST(V2World_RelationTests, influenceIsOutputWhenPresent)
{
	V2::Relation relation("CRO");
	relation.setInfluence(50);

	std::stringstream output;
	output << relation;

	ASSERT_NE(std::string::npos, output.str().find("\tinfluence_value = 50\n"));
}
