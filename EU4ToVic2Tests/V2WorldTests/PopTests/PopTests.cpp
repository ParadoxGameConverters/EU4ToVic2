#include "Pop/Pop.h"
#include "gtest/gtest.h"

TEST(V2World_PopTests, popCanBeBuiltFromPopDetails)
{
	mappers::PopDetails details;
	details.popType = "farmers";
	details.culture = "croatian";
	details.religion = "catholic";
	details.size = 1500;

	const V2::Pop pop(details);

	ASSERT_EQ("farmers", pop.getType());
	ASSERT_EQ("croatian", pop.getCulture());
	ASSERT_EQ("catholic", pop.getReligion());
	ASSERT_EQ(1500, pop.getSize());
}

TEST(V2World_PopTests, samePopsCombineIntoOne)
{
	V2::Pop pop("farmers", 100, "croatian", "catholic");
	const V2::Pop otherPop("farmers", 50, "croatian", "catholic");

	ASSERT_TRUE(pop.combine(otherPop));
	ASSERT_EQ(150, pop.getSize());
}

TEST(V2World_PopTests, popsDifferingInAnythingDoNotCombine)
{
	V2::Pop pop("farmers", 100, "croatian", "catholic");

	ASSERT_FALSE(pop.combine(V2::Pop("soldiers", 50, "croatian", "catholic")));
	ASSERT_FALSE(pop.combine(V2::Pop("farmers", 50, "serb", "catholic")));
	ASSERT_FALSE(pop.combine(V2::Pop("farmers", 50, "croatian", "orthodox")));
	ASSERT_EQ(100, pop.getSize());
}

TEST(V2World_PopTests, slavesAndAfroCulturesAreSlavePops)
{
	ASSERT_TRUE(V2::Pop("slaves", 1, "yoruba", "animist").isSlavePop());
	ASSERT_TRUE(V2::Pop("farmers", 1, "afro_american", "protestant").isSlavePop());
	ASSERT_FALSE(V2::Pop("farmers", 1, "yoruba", "animist").isSlavePop());
}

TEST(V2World_PopTests, popIsOutput)
{
	const V2::Pop pop("farmers", 100, "croatian", "catholic");

	std::stringstream output;
	output << pop;

	std::stringstream expected;
	expected << "\tfarmers=\n";
	expected << "\t{\n";
	expected << "\t\tculture = croatian\n";
	expected << "\t\treligion = catholic\n";
	expected << "\t\tsize= 100\n";
	expected << "\t}\n";
	expected << "\n";
	ASSERT_EQ(expected.str(), output.str());
}

TEST(V2World_PopTests, emptyPopIsNotOutput)
{
	const V2::Pop pop("farmers", 0, "croatian", "catholic");

	std::stringstream output;
	output << pop;

	ASSERT_TRUE(output.str().empty());
}
