#ifndef INDUSTRY_DEFINES_MAPPER_H
#define INDUSTRY_DEFINES_MAPPER_H
#include "Parser.h"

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

  private:
	void registerKeys();

	double devPushStrength = 1;
	double maxFactoriesPerMillion = 1.5;
	int maxIndustrialCountries = 16;
};
} // namespace mappers

#endif // INDUSTRY_DEFINES_MAPPER_H
