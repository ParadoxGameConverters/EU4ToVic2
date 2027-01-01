#include "LeaderTrait.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

mappers::LeaderTrait::LeaderTrait(std::istream& theStream, std::string theName): name(std::move(theName))
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::LeaderTrait::registerKeys()
{
	registerKeyword("fire", [this](const std::string& unused, std::istream& theStream) {
		fire = commonItems::singleInt(theStream).getInt();
	});
	registerKeyword("shock", [this](const std::string& unused, std::istream& theStream) {
		shock = commonItems::singleInt(theStream).getInt();
	});
	registerKeyword("maneuver", [this](const std::string& unused, std::istream& theStream) {
		maneuver = commonItems::singleInt(theStream).getInt();
	});
	registerKeyword("siege", [this](const std::string& unused, std::istream& theStream) {
		siege = commonItems::singleInt(theStream).getInt();
	});
	registerKeyword("other", [this](const std::string& unused, std::istream& theStream) {
		other = commonItems::singleInt(theStream).getInt();
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

bool mappers::LeaderTrait::matches(const int& leaderFire, const int& leaderShock, const int& leaderManeuver, const int& leaderSiege) const
{
	if (leaderFire < fire || leaderShock < shock || leaderManeuver < maneuver || leaderSiege < siege)
		return false;
	return other <= 0 || getOtherSum(leaderFire, leaderShock, leaderManeuver, leaderSiege) >= other;
}

int mappers::LeaderTrait::getOtherSum(const int leaderFire, const int leaderShock, const int leaderManeuver, const int leaderSiege) const
{
	// other consists of the sum of all non-required attributes
	auto otherSum = 0;
	if (fire == 0)
		otherSum += leaderFire;
	if (shock == 0)
		otherSum += leaderShock;
	if (maneuver == 0)
		otherSum += leaderManeuver;
	if (siege == 0)
		otherSum += leaderSiege;
	return otherSum;
}
