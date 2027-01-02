#include "Configuration.h"
#include "IndustryDefines/IndustryDefinesMapper.h"
#include "gtest/gtest.h"

TEST(Mappers_IndustryDefinesMapperTests, definesHaveSensibleDefaults)
{
	std::stringstream input;
	const mappers::IndustryDefinesMapper defines(input);

	ASSERT_NEAR(1, defines.getDevPushStrength(), 0.001);
	ASSERT_NEAR(1.5, defines.getMaxFactoriesPerMillion(), 0.001);
	ASSERT_EQ(16, defines.getMaxIndustrialCountries());
}

TEST(Mappers_IndustryDefinesMapperTests, definesCanBeSet)
{
	std::stringstream input;
	input << "dev_push_strength = 1.5\n";
	input << "max_factories_per_million = 3\n";
	input << "max_industrial_countries = 8\n";
	const mappers::IndustryDefinesMapper defines(input);

	ASSERT_NEAR(1.5, defines.getDevPushStrength(), 0.001);
	ASSERT_NEAR(3, defines.getMaxFactoriesPerMillion(), 0.001);
	ASSERT_EQ(8, defines.getMaxIndustrialCountries());
}

TEST(Mappers_IndustryDefinesMapperTests, negativeDefinesAreTreatedAsZero)
{
	std::stringstream input;
	input << "dev_push_strength = -1\n";
	input << "max_factories_per_million = -1\n";
	input << "max_industrial_countries = -1\n";
	const mappers::IndustryDefinesMapper defines(input);

	ASSERT_EQ(0, defines.getDevPushStrength());
	ASSERT_EQ(0, defines.getMaxFactoriesPerMillion());
	ASSERT_EQ(0, defines.getMaxIndustrialCountries());
}

TEST(Mappers_IndustryDefinesMapperTests, machinePartsTechnologiesDependOnMod)
{
	const std::string defines = "machine_parts_technologies = { vanilla_tech }\nhpm_machine_parts_technologies = { hpm_tech another_tech }\n";

	theConfiguration.setHybridMod(Configuration::HYBRIDMOD::None);
	std::stringstream vanillaInput(defines);
	const mappers::IndustryDefinesMapper vanilla(vanillaInput);
	theConfiguration.setHybridMod(Configuration::HYBRIDMOD::HPM);
	std::stringstream hpmInput(defines);
	const mappers::IndustryDefinesMapper hpm(hpmInput);

	ASSERT_EQ(std::set<std::string>({"vanilla_tech"}), vanilla.getMachinePartsTechnologies());
	ASSERT_EQ(std::set<std::string>({"another_tech", "hpm_tech"}), hpm.getMachinePartsTechnologies());
}
