#include "Leader/Leader.h"
#include "gtest/gtest.h"

TEST(V2World_LeaderTests, generalIsConvertedWithMatchingTraits)
{
	std::stringstream traitInput;
	traitInput << "personality = { bold = { fire = 5 } coward = { } }\n";
	traitInput << "background = { cavalryman = { shock = 3 } nobody = { } }\n";
	const mappers::LeaderTraitMapper leaderTraitMapper(traitInput);
	std::stringstream leaderInput;
	leaderInput << "name = \"Josip Jelacic\"\n";
	leaderInput << "type = general\n";
	leaderInput << "fire = 5\n";
	leaderInput << "shock = 1\n";
	leaderInput << "activation = 1801.10.16\n";
	const EU4::Leader eu4Leader(leaderInput);

	const V2::Leader leader(eu4Leader, leaderTraitMapper);
	std::stringstream output;
	output << leader;

	std::stringstream expected;
	expected << "leader = {\n";
	expected << "\tname=\"Josip Jelacic\"\n";
	expected << "\tdate=\"1801.10.16\"\n";
	expected << "\ttype=land\n";
	expected << "\tpersonality=\"bold\"\n";
	expected << "\tbackground=\"nobody\"\n";
	expected << "}\n";
	expected << "\n";
	ASSERT_EQ(expected.str(), output.str());
}

TEST(V2World_LeaderTests, admiralLeadsAtSea)
{
	std::stringstream traitInput;
	const mappers::LeaderTraitMapper leaderTraitMapper(traitInput);
	std::stringstream leaderInput;
	leaderInput << "type = admiral\n";
	const EU4::Leader eu4Leader(leaderInput);

	const V2::Leader leader(eu4Leader, leaderTraitMapper);
	std::stringstream output;
	output << leader;

	ASSERT_NE(std::string::npos, output.str().find("\ttype=sea\n"));
}

TEST(V2World_LeaderTests, leaderWithoutMatchingTraitsHasThemEmpty)
{
	std::stringstream traitInput;
	const mappers::LeaderTraitMapper leaderTraitMapper(traitInput);
	std::stringstream leaderInput;
	const EU4::Leader eu4Leader(leaderInput);

	const V2::Leader leader(eu4Leader, leaderTraitMapper);
	std::stringstream output;
	output << leader;

	ASSERT_NE(std::string::npos, output.str().find("\tpersonality=\"\"\n"));
	ASSERT_NE(std::string::npos, output.str().find("\tbackground=\"\"\n"));
}
