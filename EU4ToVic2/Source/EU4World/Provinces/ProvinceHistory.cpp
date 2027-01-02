#include "ProvinceHistory.h"
#include "CommonRegexes.h"
#include "Configuration.h"
#include "DateItems.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <algorithm>
#include <ranges>

EU4::ProvinceHistory::ProvinceHistory(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();

	if (theConfiguration.getConvertAll())
	{
		// Drop conversion history if we're converting everyone by config.
		if (!cultureHistory.empty())
		{
			auto lastCulture = cultureHistory.back();
			lastCulture.first = theConfiguration.getStartEU4Date();
			cultureHistory.clear();
			cultureHistory.emplace_back(lastCulture);
		}
		if (!religionHistory.empty())
		{
			auto lastReligion = religionHistory.back();
			lastReligion.first = theConfiguration.getStartEU4Date();
			religionHistory.clear();
			religionHistory.emplace_back(lastReligion);
		}
	}

	if (!startingCulture.empty() && (cultureHistory.empty() || cultureHistory.begin()->first != theConfiguration.getStartEU4Date()))
	{
		cultureHistory.insert(cultureHistory.begin(), std::make_pair(theConfiguration.getStartEU4Date(), startingCulture));
	}
	if (!startingReligion.empty() && (religionHistory.empty() || religionHistory.begin()->first != theConfiguration.getStartEU4Date()))
	{
		religionHistory.insert(religionHistory.begin(), std::make_pair(theConfiguration.getStartEU4Date(), startingReligion));
	}
}

void EU4::ProvinceHistory::registerKeys()
{
	registerKeyword("owner", [this](const std::string& unused, std::istream& theStream) {
		ownershipHistory.emplace_back(std::make_pair(theConfiguration.getStartEU4Date(), commonItems::getString(theStream)));
	});
	registerSetter("culture", startingCulture);
	registerSetter("religion", startingReligion);
	registerSetter("base_tax", originalTax);
	registerSetter("base_production", originalProduction);
	registerSetter("base_manpower", originalManpower);
	registerRegex(R"(\d+\.\d+\.\d+)", [this](const std::string& dateString, std::istream& theStream) {
		auto theDate = date(dateString);
		const DateItems theItems(theStream);
		for (const auto& dateChange: theItems.getDateChanges())
			if (dateChange.changeType == "owner")
				ownershipHistory.emplace_back(std::make_pair(theDate, dateChange.changeValue));
			else if (dateChange.changeType == "culture")
				cultureHistory.emplace_back(std::make_pair(theDate, dateChange.changeValue));
			else if (dateChange.changeType == "religion" && dateChange.changeValue != "noreligion") // EU4 glitch, people keep the religion they had.
				religionHistory.emplace_back(std::make_pair(theDate, dateChange.changeValue));
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<date> EU4::ProvinceHistory::getFirstOwnedDate() const
{
	if (!ownershipHistory.empty())
		return ownershipHistory[0].first;
	else
		return std::nullopt;
}

bool EU4::ProvinceHistory::hasOriginalCulture() const
{
	if (cultureHistory.size() > 1 && cultureHistory[0].second != cultureHistory[cultureHistory.size() - 1].second)
		return false;
	else
		return true;
}

bool EU4::ProvinceHistory::wasColonized() const
{
	if (!ownershipHistory.empty() && ownershipHistory[0].first != theConfiguration.getStartEU4Date() &&
		 ownershipHistory[0].first != theConfiguration.getFirstEU4Date())
		return !hasOriginalCulture();
	else
		return false;
}

void EU4::ProvinceHistory::buildPopRatios(const double assimilationFactor)
{
	// Don't build pop ratios for empty strings.
	if (cultureHistory.empty() || religionHistory.empty())
		return;

	auto cultureEvent = cultureHistory.begin();
	auto religionEvent = religionHistory.begin();
	PopRatio currentRatio(cultureEvent->second, religionEvent->second);
	++cultureEvent;
	++religionEvent;

	auto lastLoopDate = theConfiguration.getStartEU4Date();
	while (cultureEvent != cultureHistory.end() || religionEvent != religionHistory.end())
	{
		const auto cultureEventDate = getEventDate(cultureHistory, cultureEvent);
		const auto religionEventDate = getEventDate(religionHistory, religionEvent);
		const auto eventDate = std::min(cultureEventDate, religionEventDate);

		storePopRatio(lastLoopDate, eventDate, currentRatio, assimilationFactor);

		if (cultureEventDate == religionEventDate) // culture and religion change on the same day;
			currentRatio.convertTo((cultureEvent++)->second, (religionEvent++)->second);
		else if (cultureEventDate == eventDate)
			currentRatio.convertToCulture((cultureEvent++)->second);
		else
			currentRatio.convertToReligion((religionEvent++)->second);
		lastLoopDate = eventDate;
	}
	decayPopRatios(lastLoopDate, getEndDate(), currentRatio, assimilationFactor);

	if (!currentRatio.getCulture().empty() || !currentRatio.getReligion().empty())
		popRatios.push_back(currentRatio);
}

date EU4::ProvinceHistory::getEventDate(const std::vector<std::pair<date, std::string>>& history,
	 const std::vector<std::pair<date, std::string>>::const_iterator& event)
{
	return event != history.end() ? event->first : FUTURE_DATE;
}

date EU4::ProvinceHistory::getEndDate()
{
	// People keep assimilating until the Vic2 game begins, even if the save ended long before that.
	const auto endDate = theConfiguration.getVic2StartDate();
	if (endDate > HARD_ENDING_DATE || endDate == date(1, 1, 1))
		return HARD_ENDING_DATE;
	return endDate;
}

void EU4::ProvinceHistory::storePopRatio(const date& oldDate, const date& newDate, PopRatio& currentPop, const double assimilationFactor)
{
	decayPopRatios(oldDate, newDate, currentPop, assimilationFactor);
	popRatios.push_back(currentPop);
	for (auto& popRatio: popRatios)
		popRatio.convertFrom();
}

void EU4::ProvinceHistory::decayPopRatios(const date& oldDate, const date& newDate, PopRatio& currentPop, const double assimilationFactor)
{
	// no decay needed for initial state
	if (oldDate == theConfiguration.getStartEU4Date())
		return;

	const auto diffInYears = newDate.diffInYears(oldDate);
	for (auto& popRatio: popRatios)
		popRatio.decay(diffInYears, assimilationFactor);

	currentPop.increase(diffInYears, assimilationFactor);
}

void EU4::ProvinceHistory::updatePopRatioCulture(const std::string& oldCultureName, const std::string& neoCultureName, const std::string& superRegion)
{
	for (auto& popRatio: popRatios)
		if (popRatio.getCulture() == oldCultureName)
			popRatio.setNeoCulture(neoCultureName, superRegion);
}

std::optional<std::string> EU4::ProvinceHistory::getLastCulture() const
{
	if (cultureHistory.empty() && !startingCulture.empty())
		return startingCulture;
	if (!cultureHistory.empty())
		return cultureHistory.back().second;
	return std::nullopt;
}

std::optional<std::string> EU4::ProvinceHistory::getLastReligion() const
{
	if (religionHistory.empty() && !startingReligion.empty())
		return startingReligion;
	if (!religionHistory.empty())
		return religionHistory.back().second;
	return std::nullopt;
}

void EU4::ProvinceHistory::overrideOriginalCultureInHistory(const std::string& culture)
{
	if (startingCulture.empty())
		return;
	for (std::string& cultureEntry: cultureHistory | std::views::values)
		if (cultureEntry == startingCulture)
			cultureEntry = culture;
}

void EU4::ProvinceHistory::overrideOriginalReligionInHistory(const std::string& religion)
{
	if (startingReligion.empty())
		return;
	for (std::string& religionEntry: religionHistory | std::views::values)
		if (religionEntry == startingReligion)
			religionEntry = religion;
}
