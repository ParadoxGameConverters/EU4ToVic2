#include "Country/Country.h"
#include "Reforms/UncivReforms.h"
#include "gmock/gmock-matchers.h"
#include "gtest/gtest.h"
using testing::HasSubstr;
using testing::Not;

namespace
{
std::string outputReforms(const V2::UncivReforms& reforms)
{
	std::stringstream output;
	output << reforms;
	return output.str();
}

std::string outputCountry(const V2::Country& country)
{
	std::stringstream output;
	output << country;
	return output.str();
}
} // namespace

TEST(V2World_UncivReformsTests, noProgressMeansNoReforms)
{
	V2::Country country;
	const V2::UncivReforms reforms(0, 0.5, 0.5, &country);

	std::stringstream expected;
	expected << "land_reform=no_land_reform\n";
	expected << "admin_reform=no_admin_reform\n";
	expected << "finance_reform=no_finance_reform\n";
	expected << "education_reform=no_education_reform\n";
	expected << "transport_improv=no_transport_improv\n";
	expected << "pre_indust=no_pre_indust\n";
	expected << "industrial_construction=no_industrial_construction\n";
	expected << "foreign_training=no_foreign_training\n";
	expected << "foreign_weapons=no_foreign_weapons\n";
	expected << "military_constructions=no_military_constructions\n";
	expected << "foreign_officers=no_foreign_officers\n";
	expected << "army_schools=no_army_schools\n";
	expected << "foreign_naval_officers=no_foreign_naval_officers\n";
	expected << "naval_schools=no_naval_schools\n";
	expected << "foreign_navies=no_foreign_navies\n";
	ASSERT_EQ(expected.str(), outputReforms(reforms));
}

TEST(V2World_UncivReformsTests, progressIsSplitByFocus)
{
	V2::Country country;
	const auto reforms = outputReforms(V2::UncivReforms(44, 0.5, 0.5, &country)); // 22 points each.

	ASSERT_THAT(reforms, HasSubstr("yes_land_reform")); // 15
	ASSERT_THAT(reforms, HasSubstr("no_admin_reform"));
	ASSERT_THAT(reforms, HasSubstr("yes_foreign_training")); // 10
	ASSERT_THAT(reforms, HasSubstr("yes_foreign_weapons"));	// 10
	ASSERT_THAT(reforms, HasSubstr("no_military_constructions"));
}

TEST(V2World_UncivReformsTests, remainingProgressIsSpentInPreferredCategory)
{
	V2::Country country;
	const auto reforms = outputReforms(V2::UncivReforms(30, 0.2, 0.8, &country)); // 6 and 24 points.

	ASSERT_THAT(reforms, HasSubstr("yes_land_reform"));
	ASSERT_THAT(reforms, HasSubstr("no_foreign_training"));
	ASSERT_THAT(reforms, HasSubstr("yes_admin_reform")); // From remaining 6 + 9.
}

TEST(V2World_UncivReformsTests, secondFinanceReformReplacesFirst)
{
	V2::Country country;

	ASSERT_THAT(outputReforms(V2::UncivReforms(45, 0, 1, &country)), HasSubstr("finance_reform=yes_finance_reform\n"));
	ASSERT_THAT(outputReforms(V2::UncivReforms(65, 0, 1, &country)), HasSubstr("finance_reform=finance_reform_two\n"));
}

TEST(V2World_UncivReformsTests, HPMAllowsOnlyWeaponsAndTraining)
{
	V2::Country country;
	const auto weapons = outputReforms(V2::UncivReforms(10, 1, 0, &country, true));
	const auto everything = outputReforms(V2::UncivReforms(100, 1, 0, &country, true));

	ASSERT_THAT(weapons, HasSubstr("yes_foreign_weapons"));
	ASSERT_THAT(weapons, HasSubstr("no_foreign_training"));
	ASSERT_THAT(everything, HasSubstr("yes_foreign_weapons"));
	ASSERT_THAT(everything, HasSubstr("yes_foreign_training"));
	ASSERT_THAT(everything, HasSubstr("no_military_constructions"));
	ASSERT_THAT(everything, HasSubstr("no_land_reform"));
}

TEST(V2World_UncivReformsTests, navalSchoolsDoNotBringForeignNavies)
{
	V2::Country country;
	const auto schools = outputReforms(V2::UncivReforms(70, 1, 0, &country));
	const auto navies = outputReforms(V2::UncivReforms(80, 1, 0, &country));

	ASSERT_THAT(schools, HasSubstr("naval_schools=yes_naval_schools\n"));
	ASSERT_THAT(schools, HasSubstr("foreign_navies=no_foreign_navies\n"));
	ASSERT_THAT(navies, HasSubstr("foreign_navies=yes_foreign_navies\n"));
}

TEST(V2World_UncivReformsTests, militaryReformsBringTechs)
{
	V2::Country country;
	const V2::UncivReforms reforms(40, 1, 0, &country); // First four military reforms.

	const auto history = outputCountry(country);

	ASSERT_THAT(history, HasSubstr("flintlock_rifles = 1\n"));
	ASSERT_THAT(history, HasSubstr("post_napoleonic_thought = 1\n"));
	ASSERT_THAT(history, HasSubstr("military_staff_system = 1\n"));
	ASSERT_THAT(history, Not(HasSubstr("post_nelsonian_thought")));
}

TEST(V2World_UncivReformsTests, foreignWeaponsAndArtilleryCanBeAdoptedWithoutProgress)
{
	V2::Country country;
	V2::UncivReforms reforms(0, 0.5, 0.5, &country, true);
	EXPECT_THAT(outputReforms(reforms), Not(HasSubstr("foreign_artillery")));

	reforms.adoptForeignWeapons(country);
	reforms.adoptForeignArtillery(country);

	EXPECT_THAT(outputReforms(reforms), HasSubstr("foreign_weapons=yes_foreign_weapons\n"));
	EXPECT_THAT(outputReforms(reforms), HasSubstr("foreign_artillery=yes_foreign_artillery\n"));
	EXPECT_THAT(outputCountry(country), HasSubstr("flintlock_rifles = 1\n"));
	EXPECT_THAT(outputCountry(country), HasSubstr("bronze_muzzle_loaded_artillery = 1\n"));
}
