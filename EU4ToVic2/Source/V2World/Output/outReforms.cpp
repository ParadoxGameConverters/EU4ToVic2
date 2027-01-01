#include "output.h"

namespace
{
// Reform levels go from highest to lowest, each with the score that has to be exceeded for it. Whoever exceeds none gets the lowest level.
std::string pickReformLevel(const double score, const std::vector<std::pair<double, std::string>>& levels, const std::string& lowestLevel)
{
	for (const auto& [threshold, level]: levels)
		if (score > threshold)
			return level;
	return lowestLevel;
}
} // namespace

std::ostream& V2::operator<<(std::ostream& output, const Reforms& reforms)
{
	output << "\n";
	output << "# political reforms\n";
	output << "slavery=" << (reforms.abolishSlavery || reforms.slavery > 0 ? "no_slavery" : "yes_slavery") << "\n";
	// Don't correct PDX typo!
	output
		 << "vote_franschise="
		 << pickReformLevel(reforms.vote_franchise,
				  {{4, "universal_voting"}, {2.5, "universal_weighted_voting"}, {0.5, "wealth_voting"}, {-1.5, "wealth_weighted_voting"}, {-2.5, "landed_voting"}},
				  "none_voting")
		 << "\n";
	output << "upper_house_composition="
			 << pickReformLevel(reforms.upper_house_composition,
					  {{2.5, "population_equal_weight"}, {0, "state_equal_weight"}, {-2.5, "appointed"}},
					  "party_appointed")
			 << "\n";
	output << "voting_system=" << pickReformLevel(reforms.voting_system, {{2.5, "proportional_representation"}, {-2, "jefferson_method"}}, "first_past_the_post")
			 << "\n";
	output << "public_meetings=" << pickReformLevel(reforms.public_meetings, {{0, "yes_meeting"}}, "no_meeting") << "\n";
	output << "press_rights=" << pickReformLevel(reforms.press_rights, {{2.5, "free_press"}, {-1.5, "censored_press"}}, "state_press") << "\n";
	output << "trade_unions="
			 << pickReformLevel(reforms.trade_unions, {{2.5, "all_trade_unions"}, {0, "non_socialist"}, {-2.5, "state_controlled"}}, "no_trade_unions") << "\n";
	output << "political_parties="
			 << pickReformLevel(reforms.political_parties,
					  {{3, "secret_ballots"}, {1, "non_secret_ballots"}, {-1, "gerrymandering"}, {-3, "harassment"}},
					  "underground_parties")
			 << "\n";
	return output;
}
