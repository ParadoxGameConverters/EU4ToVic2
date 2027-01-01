#include "Configuration.h"
#include "ReligiousGroups/ReligiousGroup.h"
#include "gtest/gtest.h"

TEST(Mappers_ReligiousGroupTests, religionsAreOutputWithinTheirGroup)
{
	theConfiguration.setHybridMod(Configuration::HYBRIDMOD::None);
	std::stringstream input;
	input << "catholic = { icon = 1 color = { 0.8 0.8 0 } }\n";
	input << "orthodox = { icon = 2 color = { 0.7 0.5 0 } }\n";
	const mappers::ReligiousGroup group("christian", input);

	std::stringstream output;
	output << group;

	std::stringstream expected;
	expected << "\tcatholic = {\n";
	expected << "\t\ticon = 1\n";
	expected << "\t\tcolor = { 0.8 0.8 0 }\n";
	expected << "\t}\n";
	expected << "\torthodox = {\n";
	expected << "\t\ticon = 2\n";
	expected << "\t\tcolor = { 0.7 0.5 0 }\n";
	expected << "\t}\n";
	ASSERT_EQ(expected.str(), output.str());
}

TEST(Mappers_ReligiousGroupTests, HPMReligionsAreSkippedInVanilla)
{
	theConfiguration.setHybridMod(Configuration::HYBRIDMOD::None);
	std::stringstream input;
	input << "catholic = { icon = 1 }\n";
	input << "hpm_religion = { icon = 2 hpm = yes }\n";
	const mappers::ReligiousGroup group("christian", input);

	std::stringstream output;
	output << group;

	ASSERT_NE(std::string::npos, output.str().find("catholic"));
	ASSERT_EQ(std::string::npos, output.str().find("hpm_religion"));
}

TEST(Mappers_ReligiousGroupTests, HPMSkipsOrRenamesReligions)
{
	theConfiguration.setHybridMod(Configuration::HYBRIDMOD::HPM);
	std::stringstream input;
	input << "hpm_religion = { icon = 1 hpm = yes }\n";
	input << "vanilla_religion = { icon = 2 hpm = no }\n";
	input << "old_name = { icon = 3 hpm = new_name }\n";
	const mappers::ReligiousGroup group("christian", input);
	theConfiguration.setHybridMod(Configuration::HYBRIDMOD::None);

	std::stringstream output;
	output << group;

	ASSERT_NE(std::string::npos, output.str().find("hpm_religion"));
	ASSERT_EQ(std::string::npos, output.str().find("vanilla_religion"));
	ASSERT_EQ(std::string::npos, output.str().find("old_name"));
	ASSERT_NE(std::string::npos, output.str().find("new_name"));
}
