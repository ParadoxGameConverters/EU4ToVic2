#include "Configuration.h"
#include "ReligiousGroups/Religion.h"
#include "gtest/gtest.h"

TEST(Mappers_ReligionTests, religionIsOutput)
{
	theConfiguration.setHybridMod(Configuration::HYBRIDMOD::None);
	std::stringstream input;
	input << "icon = 1\n";
	input << "color = { 0.8 0.8 0 }\n";
	input << "hpm_color = { 0.1 0.1 0 }\n";
	const mappers::Religion religion(input);

	std::stringstream output;
	output << religion;

	std::stringstream expected;
	expected << "\t\ticon = 1\n";
	expected << "\t\tcolor = { 0.8 0.8 0 }\n";
	ASSERT_EQ(expected.str(), output.str());
}

TEST(Mappers_ReligionTests, HPMColorOverridesColorInHPM)
{
	theConfiguration.setHybridMod(Configuration::HYBRIDMOD::HPM);
	std::stringstream input;
	input << "icon = 1\n";
	input << "color = { 0.8 0.8 0 }\n";
	input << "hpm_color = { 0.1 0.1 0 }\n";
	const mappers::Religion religion(input);
	theConfiguration.setHybridMod(Configuration::HYBRIDMOD::None);

	std::stringstream output;
	output << religion;

	ASSERT_NE(std::string::npos, output.str().find("color = { 0.1 0.1 0 }"));
}
