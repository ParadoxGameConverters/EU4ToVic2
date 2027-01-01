#ifndef POP_SHAPING_REGION_H
#define POP_SHAPING_REGION_H
#include "Parser.h"
#include <set>

namespace mappers
{
enum class ShapingType
{
	vanilla_type,
	dev_push_type,
	absolute_type
};

class PopShapingRegion: commonItems::parser
{
  public:
	explicit PopShapingRegion(std::istream& theStream);

	[[nodiscard]] auto getShapingType() const { return shapingType; }
	[[nodiscard]] const auto& getProvinces() const { return provinces; }

  private:
	void registerKeys();

	ShapingType shapingType = ShapingType::vanilla_type;
	std::set<int> provinces;
};
} // namespace mappers

#endif // POP_SHAPING_REGION_H
