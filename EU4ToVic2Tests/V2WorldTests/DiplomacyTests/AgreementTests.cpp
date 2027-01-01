#include "Diplomacy/Agreement.h"
#include "gtest/gtest.h"

TEST(V2World_AgreementTests, agreementIsOutput)
{
	const V2::Agreement agreement("AUS", "CRO", "vassal", date("1527.1.1"));

	std::stringstream output;
	output << agreement;

	std::stringstream expected;
	expected << "vassal=\n";
	expected << "{\n";
	expected << "\tfirst=\"AUS\"\n";
	expected << "\tsecond=\"CRO\"\n";
	expected << "\tstart_date=\"1527.1.1\"\n";
	expected << "\tend_date=\"1936.1.1\"\n";
	expected << "}\n";
	expected << "\n";
	ASSERT_EQ(expected.str(), output.str());
}
