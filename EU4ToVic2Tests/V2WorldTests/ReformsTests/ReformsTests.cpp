#include "Country/CountryDetails.h"
#include "Country/EU4Country.h"
#include "IdeaEffects/IdeaEffectMapper.h"
#include "Reforms/Reforms.h"
#include "gtest/gtest.h"

namespace
{
std::string outputReforms(const double score, const EU4::Country& eu4Country = EU4::Country())
{
	std::stringstream input;
	V2::CountryDetails details(input);
	details.reforms.slavery = score;
	details.reforms.vote_franchise = score;
	details.reforms.upper_house_composition = score;
	details.reforms.voting_system = score;
	details.reforms.public_meetings = score;
	details.reforms.press_rights = score;
	details.reforms.trade_unions = score;
	details.reforms.political_parties = score;

	std::stringstream output;
	output << V2::Reforms(details, eu4Country);
	return output.str();
}
} // namespace

TEST(V2World_ReformsTests, highestScoresGiveMostLiberalReforms)
{
	std::stringstream expected;
	expected << "\n";
	expected << "# political reforms\n";
	expected << "slavery=no_slavery\n";
	expected << "vote_franschise=universal_voting\n";
	expected << "upper_house_composition=population_equal_weight\n";
	expected << "voting_system=proportional_representation\n";
	expected << "public_meetings=yes_meeting\n";
	expected << "press_rights=free_press\n";
	expected << "trade_unions=all_trade_unions\n";
	expected << "political_parties=secret_ballots\n";
	ASSERT_EQ(expected.str(), outputReforms(5));
}

TEST(V2World_ReformsTests, lowestScoresGiveMostReactionaryReforms)
{
	std::stringstream expected;
	expected << "\n";
	expected << "# political reforms\n";
	expected << "slavery=yes_slavery\n";
	expected << "vote_franschise=none_voting\n";
	expected << "upper_house_composition=party_appointed\n";
	expected << "voting_system=first_past_the_post\n";
	expected << "public_meetings=no_meeting\n";
	expected << "press_rights=state_press\n";
	expected << "trade_unions=no_trade_unions\n";
	expected << "political_parties=underground_parties\n";
	ASSERT_EQ(expected.str(), outputReforms(-5));
}

TEST(V2World_ReformsTests, scoresInBetweenGiveReformsInBetween)
{
	std::stringstream expected;
	expected << "\n";
	expected << "# political reforms\n";
	expected << "slavery=no_slavery\n";
	expected << "vote_franschise=wealth_voting\n";
	expected << "upper_house_composition=state_equal_weight\n";
	expected << "voting_system=jefferson_method\n";
	expected << "public_meetings=yes_meeting\n";
	expected << "press_rights=censored_press\n";
	expected << "trade_unions=non_socialist\n";
	expected << "political_parties=non_secret_ballots\n";
	ASSERT_EQ(expected.str(), outputReforms(2));
}

TEST(V2World_ReformsTests, abolishedSlaveryOverridesScore)
{
	std::stringstream ideaInput;
	std::stringstream countryInput;
	countryInput << "modifier = { modifier = the_abolish_slavery_act }\n";
	const EU4::Country eu4Country("CRO", GameVersion("1.37"), countryInput, mappers::IdeaEffectMapper(ideaInput));

	ASSERT_NE(std::string::npos, outputReforms(-5, eu4Country).find("slavery=no_slavery\n"));
}
