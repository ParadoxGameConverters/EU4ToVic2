#ifndef TECH_CONVERSION_HELPERS_H
#define TECH_CONVERSION_HELPERS_H

#include "CountryRanks.h"
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace EU4
{
class Country;
}
namespace mappers
{
class TechDefinesMapper;
} // namespace mappers
namespace V2
{
class Country;
}

namespace helpers
{
class TechValues
{
  public:
	TechValues(const std::map<std::string, std::shared_ptr<V2::Country>>& countries,
		 const CountryRanks& theRanks,
		 const mappers::TechDefinesMapper& techDefines);

	[[nodiscard]] static bool isValidCountryForTechConversion(const V2::Country& country);
	[[nodiscard]] double getNormalizedArmyTech(const EU4::Country& country) const;
	[[nodiscard]] double getNormalizedNavyTech(const EU4::Country& country) const;
	[[nodiscard]] double getNormalizedCommerceTech(const EU4::Country& country) const;
	[[nodiscard]] double getNormalizedCultureTech(const EU4::Country& country) const;
	[[nodiscard]] double getNormalizedIndustryTech(const EU4::Country& country) const;

  private:
	[[nodiscard]] double getCountryArmyTech(const EU4::Country& country) const;
	[[nodiscard]] double getCountryNavyTech(const EU4::Country& country) const;
	[[nodiscard]] double getCountryCommerceTech(const EU4::Country& country) const;
	[[nodiscard]] double getCountryCultureTech(const EU4::Country& country) const;
	[[nodiscard]] double getCountryIndustryTech(const EU4::Country& country) const;

	[[nodiscard]] double getBonus(const EU4::Country& country) const;

	void gatherScores(const std::map<std::string, std::shared_ptr<V2::Country>>& countries);
	static void sortScores(std::vector<double>& scores);
	[[nodiscard]] double normalizeScore(const std::vector<double>& scores, double score, const EU4::Country& country) const;

	CountryRanks ranks;
	double minorCountryCeiling = 0;
	double greatPowerBonus = 0;
	std::vector<double> armyScores;
	std::vector<double> navyScores;
	std::vector<double> commerceScores;
	std::vector<double> cultureScores;
	std::vector<double> industryScores;
};
} // namespace helpers

#endif // TECH_CONVERSION_HELPERS_H