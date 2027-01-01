#include "Configuration.h"
#include "StartingTechMapper/StartingTech.h"
#include "gtest/gtest.h"

TEST(Mappers_StartingTechTests, techCanBeLoaded)
{
	theConfiguration.setHybridMod(Configuration::HYBRIDMOD::None);
	std::stringstream input;
	input << "group = army\n";
	input << "name = flintlock_rifles\n";
	input << "hpm = hpm_rifles\n";
	input << "score = 0.5\n";
	const mappers::StartingTech tech(input);

	ASSERT_EQ("army", tech.getGroup());
	ASSERT_EQ("flintlock_rifles", tech.getName());
	ASSERT_EQ(0.5, tech.getScore());
}

TEST(Mappers_StartingTechTests, techWithoutScoreIsAlwaysAvailable)
{
	std::stringstream input;
	const mappers::StartingTech tech(input);

	ASSERT_EQ(-1, tech.getScore());
}

TEST(Mappers_StartingTechTests, HPMNameOverridesNameInHPM)
{
	theConfiguration.setHybridMod(Configuration::HYBRIDMOD::HPM);
	std::stringstream input;
	input << "name = flintlock_rifles\n";
	input << "hpm = hpm_rifles\n";
	const mappers::StartingTech tech(input);
	theConfiguration.setHybridMod(Configuration::HYBRIDMOD::None);

	ASSERT_EQ("hpm_rifles", tech.getName());
}
