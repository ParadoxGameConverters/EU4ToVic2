#include "Unreleasables.h"
#include "ParserHelpers.h"

mappers::Unreleasables::Unreleasables()
{
	registerKeys();
	parseFile("configurables/unreleasable_tags.txt");
	clearRegisteredKeywords();
}

mappers::Unreleasables::Unreleasables(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::Unreleasables::registerKeys()
{
	registerKeyword("unreleasable", [this](const std::string& unused, std::istream& theStream) {
		const commonItems::singleString unreleasableStr(theStream);
		unreleasables.insert(unreleasableStr.getString());
	});
	registerRegex("[a-zA-Z0-9\\_.:]+", commonItems::ignoreItem);
}

bool mappers::Unreleasables::isTagReleasable(const std::string& tag) const
{
	return !unreleasables.count(tag);
}