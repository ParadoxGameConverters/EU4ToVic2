#ifndef UNRELEASABLES_H
#define UNRELEASABLES_H

#include "Parser.h"
#include <set>

namespace mappers
{
class Unreleasables: commonItems::parser
{
  public:
	Unreleasables();
	explicit Unreleasables(std::istream& theStream);

	[[nodiscard]] bool isTagReleasable(const std::string& tag) const;

  private:
	void registerKeys();

	std::set<std::string> unreleasables;
};
} // namespace mappers

#endif // UNRELEASABLES_H