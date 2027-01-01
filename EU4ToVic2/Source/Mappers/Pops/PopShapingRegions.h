#ifndef POP_SHAPING_REGIONS_H
#define POP_SHAPING_REGIONS_H
#include "Parser.h"
#include "PopShapingRegion.h"
#include <map>

namespace mappers
{
class PopShapingRegions: commonItems::parser
{
  public:
	explicit PopShapingRegions(std::istream& theStream);

	[[nodiscard]] const auto& getPopShapeTypes() const { return popShapeTypes; }

  private:
	void registerKeys();

	std::map<int, ShapingType> popShapeTypes;
};
} // namespace mappers

#endif // POP_SHAPING_REGIONS_H
