#ifndef TECH_DEFINES_MAPPER_H
#define TECH_DEFINES_MAPPER_H
#include "Parser.h"

namespace mappers
{
class TechDefinesMapper: commonItems::parser
{
  public:
	TechDefinesMapper();
	explicit TechDefinesMapper(std::istream& theStream);

	[[nodiscard]] auto getMajorCountryShare() const { return majorCountryShare; }
	[[nodiscard]] auto getMinorCountryCeiling() const { return minorCountryCeiling; }
	[[nodiscard]] auto getGreatPowerBonus() const { return greatPowerBonus; }

  private:
	void registerKeys();

	double majorCountryShare = 0.25;
	double minorCountryCeiling = 0;
	double greatPowerBonus = 2;
};
} // namespace mappers

#endif // TECH_DEFINES_MAPPER_H
