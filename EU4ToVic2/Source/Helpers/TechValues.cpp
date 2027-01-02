#include "TechValues.h"
#include "../EU4World/Country/EU4Country.h"
#include "../Mappers/TechDefines/TechDefinesMapper.h"
#include "../V2World/Country/Country.h"
#include <algorithm>

helpers::TechValues::TechValues(const std::map<std::string, std::shared_ptr<V2::Country>>& countries,
	 const CountryRanks& theRanks,
	 const mappers::TechDefinesMapper& techDefines):
	 ranks(theRanks),
	 minorCountryCeiling(techDefines.getMinorCountryCeiling()),
	 greatPowerBonus(techDefines.getGreatPowerBonus())
{
	gatherScores(countries);
	sortScores(armyScores);
	sortScores(navyScores);
	sortScores(commerceScores);
	sortScores(cultureScores);
	sortScores(industryScores);
}

void helpers::TechValues::gatherScores(const std::map<std::string, std::shared_ptr<V2::Country>>& countries)
{
	for (const auto& countryItr: countries)
	{
		const auto& country = countryItr.second;
		if (!isValidCountryForTechConversion(*country))
			continue;

		// Microstates don't set the scale.
		const auto& sourceCountry = *country->getSourceCountry();
		if (!ranks.isMajor(sourceCountry.getTag()))
			continue;

		armyScores.emplace_back(getCountryArmyTech(sourceCountry));
		navyScores.emplace_back(getCountryNavyTech(sourceCountry));
		commerceScores.emplace_back(getCountryCommerceTech(sourceCountry));
		cultureScores.emplace_back(getCountryCultureTech(sourceCountry));
		industryScores.emplace_back(getCountryIndustryTech(sourceCountry));
	}
}

void helpers::TechValues::sortScores(std::vector<double>& scores)
{
	// Drop all repeated scores, not using sets because we need indexes
	std::ranges::sort(scores);
	scores.erase(std::unique(scores.begin(), scores.end()), scores.end());
}

double helpers::TechValues::normalizeScore(const std::vector<double>& scores, const double score, const EU4::Country& country) const
{
	// For a given set of scores, how much does each rank matter? Scale on -1 to 1.
	// For a single civilized nation (roman empire or smlr.) it will get 1 in everything. As a consequence
	// no major country will ever have -1 in anything, but this is not an issue in practice.
	auto normalized = -1.0;
	if (!scores.empty())
	{
		const auto rank = std::distance(scores.begin(), std::ranges::upper_bound(scores, score));
		normalized = static_cast<double>(rank) * (2.0 / static_cast<double>(scores.size())) - 1;
	}

	// Minor countries slot in between the major ones, but never among the leaders.
	if (!ranks.isMajor(country.getTag()))
		return std::min(normalized, minorCountryCeiling);
	return normalized;
}

bool helpers::TechValues::isValidCountryForTechConversion(const V2::Country& country)
{
	return country.isCivilized() && !country.getProvinces().empty() && country.getSourceCountry();
}

double helpers::TechValues::getNormalizedArmyTech(const EU4::Country& country) const
{
	return normalizeScore(armyScores, getCountryArmyTech(country), country);
}

double helpers::TechValues::getNormalizedNavyTech(const EU4::Country& country) const
{
	return normalizeScore(navyScores, getCountryNavyTech(country), country);
}

double helpers::TechValues::getNormalizedCommerceTech(const EU4::Country& country) const
{
	return normalizeScore(commerceScores, getCountryCommerceTech(country), country);
}

double helpers::TechValues::getNormalizedCultureTech(const EU4::Country& country) const
{
	return normalizeScore(cultureScores, getCountryCultureTech(country), country);
}

double helpers::TechValues::getNormalizedIndustryTech(const EU4::Country& country) const
{
	return normalizeScore(industryScores, getCountryIndustryTech(country), country);
}

double helpers::TechValues::getBonus(const EU4::Country& country) const
{
	return ranks.isGreatPower(country.getTag()) ? greatPowerBonus : 0;
}

double helpers::TechValues::getCountryArmyTech(const EU4::Country& country) const
{
	return (country.getMilTech() + country.getAdmTech() + 2 * getBonus(country)) * (1 + country.getArmy() / 10);
}

double helpers::TechValues::getCountryNavyTech(const EU4::Country& country) const
{
	return (country.getMilTech() + country.getDipTech() + 2 * getBonus(country)) * (1 + country.getNavy() / 10);
}

double helpers::TechValues::getCountryCommerceTech(const EU4::Country& country) const
{
	return (country.getAdmTech() + country.getDipTech() + 2 * getBonus(country)) * (1 + country.getCommerce() / 10);
}

double helpers::TechValues::getCountryCultureTech(const EU4::Country& country) const
{
	return (country.getDipTech() + getBonus(country)) * (1 + country.getCulture() / 10);
}

double helpers::TechValues::getCountryIndustryTech(const EU4::Country& country) const
{
	return (country.getAdmTech() + country.getDipTech() + country.getMilTech() + 3 * getBonus(country)) * (1.0 + country.getIndustry() / 10.0);
}
