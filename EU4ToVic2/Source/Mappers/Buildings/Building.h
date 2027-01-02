#ifndef BUILDING_H
#define BUILDING_H
#include "Parser.h"

namespace mappers
{
class Building: commonItems::parser
{
  public:
	explicit Building(std::istream& theStream);

	[[nodiscard]] auto getCost() const { return cost; }
	[[nodiscard]] auto isManufactory() const { return manufactory; }

  private:
	void registerKeys();

	double cost = 0;
	bool manufactory = false;
};
} // namespace mappers

#endif // BUILDING_H