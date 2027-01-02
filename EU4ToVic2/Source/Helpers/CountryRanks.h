#ifndef COUNTRY_RANKS_H
#define COUNTRY_RANKS_H
#include <map>
#include <memory>
#include <set>
#include <string>

namespace EU4
{
class Country;
}

namespace helpers
{
// Tells great powers from everyone else, and countries that matter from those that don't.
class CountryRanks
{
  public:
	CountryRanks() = default;
	CountryRanks(const std::map<std::string, std::shared_ptr<EU4::Country>>& countries, double majorCountryShare);

	[[nodiscard]] auto isGreatPower(const std::string& eu4Tag) const { return greatPowers.contains(eu4Tag); }
	[[nodiscard]] auto isMajor(const std::string& eu4Tag) const { return majors.contains(eu4Tag); }

  private:
	void findGreatPowers(const std::map<std::string, std::shared_ptr<EU4::Country>>& countries);
	void findMajors(const std::map<std::string, std::shared_ptr<EU4::Country>>& countries, double majorCountryShare);

	std::set<std::string> greatPowers;
	std::set<std::string> majors;
};
} // namespace helpers

#endif // COUNTRY_RANKS_H
