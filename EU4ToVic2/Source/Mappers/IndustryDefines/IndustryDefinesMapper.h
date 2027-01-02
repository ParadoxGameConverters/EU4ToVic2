#ifndef INDUSTRY_DEFINES_MAPPER_H
#define INDUSTRY_DEFINES_MAPPER_H
#include "Parser.h"
#include <set>
#include <string>

namespace mappers
{
class IndustryDefinesMapper: commonItems::parser
{
  public:
	IndustryDefinesMapper();
	explicit IndustryDefinesMapper(std::istream& theStream);

	[[nodiscard]] auto getDevPushStrength() const { return devPushStrength; }
	[[nodiscard]] auto getMaxFactoriesPerMillion() const { return maxFactoriesPerMillion; }
	[[nodiscard]] auto getMaxIndustrialCountries() const { return maxIndustrialCountries; }
	[[nodiscard]] const auto& getMachinePartsTechnologies() const { return machinePartsTechnologies; }

  private:
	void registerKeys();

	double devPushStrength = 1;
	double maxFactoriesPerMillion = 1.5;
	int maxIndustrialCountries = 16;
	std::set<std::string> machinePartsTechnologies;
};
} // namespace mappers

#endif // INDUSTRY_DEFINES_MAPPER_H
