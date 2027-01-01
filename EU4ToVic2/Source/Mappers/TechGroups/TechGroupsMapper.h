#ifndef TECH_GROUPS_MAPPER_H
#define TECH_GROUPS_MAPPER_H

#include "Parser.h"
#include <map>

namespace mappers
{
class TechGroupsMapper: commonItems::parser
{
  public:
	TechGroupsMapper();
	explicit TechGroupsMapper(std::istream& theStream);

	[[nodiscard]] int getWesternizationFromTechGroup(const std::string& techGroupName) const;
	[[nodiscard]] int getWesternizationFromCulture(const std::string& culture) const;
	[[nodiscard]] int getLiteracyFromTechGroup(const std::string& techGroupName) const;
	[[nodiscard]] int getIndustryFromTechGroup(const std::string& techGroupName) const;

  private:
	void registerKeys();

	std::map<std::string, int> westernizations;
	std::map<std::string, int> literacies;
	std::map<std::string, int> industries;
	std::map<std::string, int> cultureWesternization;
};
} // namespace mappers

#endif // TECH_GROUPS_MAPPER_H
