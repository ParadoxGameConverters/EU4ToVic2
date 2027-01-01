#include "SuperGroupMapper/Assimilation.h"
#include "gtest/gtest.h"

TEST(Mappers_AssimilationTests, assimilationDefaultsToOne)
{
	std::stringstream input;
	const mappers::Assimilation assimilation(input);

	ASSERT_EQ(1, assimilation.getAssimilation());
}

TEST(Mappers_AssimilationTests, assimilationCanBeLoaded)
{
	std::stringstream input;
	input << "assimilation = 5\n";
	const mappers::Assimilation assimilation(input);

	ASSERT_EQ(5, assimilation.getAssimilation());
}
