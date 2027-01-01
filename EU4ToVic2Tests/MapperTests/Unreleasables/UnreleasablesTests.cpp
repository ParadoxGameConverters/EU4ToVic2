#include "Unreleasables/Unreleasables.h"
#include "gtest/gtest.h"

TEST(Mappers_UnreleasablesTests, listedTagsAreNotReleasable)
{
	std::stringstream input;
	input << "unreleasable = HLR #HRE\n";
	input << "unreleasable = SPQ #Roman Empire\n";
	const mappers::Unreleasables mapper(input);

	ASSERT_FALSE(mapper.isTagReleasable("HLR"));
	ASSERT_FALSE(mapper.isTagReleasable("SPQ"));
	ASSERT_TRUE(mapper.isTagReleasable("CRO"));
}
