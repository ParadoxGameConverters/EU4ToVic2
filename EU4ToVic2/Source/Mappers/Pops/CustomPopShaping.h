#ifndef CUSTOM_POP_SHAPING_H
#define CUSTOM_POP_SHAPING_H
#include "Configuration.h"
#include "Parser.h"
#include "PopShapingRegion.h"

namespace mappers
{
class CustomPopShaping: commonItems::parser
{
  public:
	CustomPopShaping() = default;
	explicit CustomPopShaping(std::istream& theStream);

	void loadFile(const std::filesystem::path& fileName);

	[[nodiscard]] ShapingType getPopShapeType(int provinceID) const;

  private:
	void registerKeys();

	std::map<int, ShapingType> popShapeTypes;
};

} // namespace mappers

#endif // CUSTOM_POP_SHAPING_H
