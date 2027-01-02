#include "CountryRanks.h"
#include "../EU4World/Country/EU4Country.h"
#include "Log.h"
#include <algorithm>
#include <functional>
#include <vector>

namespace
{
constexpr size_t greatPowerCount = 8; // Same as in EU4.
} // namespace

helpers::CountryRanks::CountryRanks(const std::map<std::string, std::shared_ptr<EU4::Country>>& countries, const double majorCountryShare)
{
	findGreatPowers(countries);
	findMajors(countries, majorCountryShare);
	Log(LogLevel::Info) << "<> There are " << majors.size() << " major countries, " << greatPowers.size() << " of them great powers.";
}

void helpers::CountryRanks::findGreatPowers(const std::map<std::string, std::shared_ptr<EU4::Country>>& countries)
{
	std::vector<std::pair<double, std::string>> scores;
	for (const auto& [tag, country]: countries)
		if (!country->getProvinces().empty())
			scores.emplace_back(country->getScore(), tag);

	std::ranges::sort(scores, std::ranges::greater());
	if (scores.size() > greatPowerCount)
		scores.resize(greatPowerCount);
	for (const auto& [score, tag]: scores)
		greatPowers.insert(tag);
}

void helpers::CountryRanks::findMajors(const std::map<std::string, std::shared_ptr<EU4::Country>>& countries, const double majorCountryShare)
{
	if (greatPowers.empty())
		return;

	auto averageDevelopment = 0.0;
	for (const auto& tag: greatPowers)
		averageDevelopment += countries.at(tag)->getDevelopment() / static_cast<double>(greatPowers.size());

	for (const auto& [tag, country]: countries)
		if (!country->getProvinces().empty() && (isGreatPower(tag) || country->getDevelopment() >= averageDevelopment * majorCountryShare))
			majors.insert(tag);
}
