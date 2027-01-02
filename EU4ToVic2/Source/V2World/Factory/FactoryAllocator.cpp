#include "FactoryAllocator.h"
#include "../../Mappers/IndustryDefines/IndustryDefinesMapper.h"
#include "../Country/Country.h"
#include "../State/State.h"
#include "Log.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <ranges>

V2::FactoryAllocator::FactoryAllocator(const mappers::IndustryDefinesMapper& industryDefines):
	 devPushStrength(industryDefines.getDevPushStrength()),
	 maxFactoriesPerMillion(industryDefines.getMaxFactoriesPerMillion()),
	 maxIndustrialCountries(static_cast<size_t>(industryDefines.getMaxIndustrialCountries())),
	 machinePartsTechnologies(industryDefines.getMachinePartsTechnologies())
{
}

void V2::FactoryAllocator::allocateFactories(const std::map<std::string, std::shared_ptr<Country>>& countries,
	 std::deque<std::shared_ptr<Factory>> factories) const
{
	auto candidates = gatherCandidates(countries);
	if (candidates.empty())
	{
		Log(LogLevel::Warning) << "No factories for anyone! Nobody civilized invested in their land - are you converting a starting date?";
		return;
	}

	distributeMachineParts(candidates, factories);
	distributeFactories(candidates, factories);
	for (const auto& candidate: candidates)
		Log(LogLevel::Debug) << candidate.country->getTag() << " starts with " << candidate.factoryCount << " factories.";
	if (!factories.empty())
		Log(LogLevel::Info) << "<> " << factories.size() << " factories were left over, nobody has the technology, the coast or the workers for them.";
}

std::deque<std::shared_ptr<V2::Factory>> V2::FactoryAllocator::scaleFactories(const std::deque<std::shared_ptr<Factory>>& factories, const double share)
{
	std::deque<std::shared_ptr<Factory>> keptFactories;
	auto owed = 0.5; // Rounds the total to the nearest factory.
	for (const auto& factory: factories)
	{
		if (factory->getTypeName() == "machine_parts_factory")
		{
			keptFactories.push_back(factory);
			continue;
		}
		owed += share;
		if (owed < 1)
			continue;
		owed -= 1;
		keptFactories.push_back(factory);
	}
	return keptFactories;
}

std::vector<V2::FactoryAllocator::Candidate> V2::FactoryAllocator::gatherCandidates(const std::map<std::string, std::shared_ptr<Country>>& countries) const
{
	std::vector<Candidate> candidates;
	for (const auto& country: countries | std::views::values)
	{
		if (!country->isCivilized())
			continue;
		const auto weight = calculateIndustryWeight(*country);
		const auto factoryLimit = calculateFactoryLimit(*country);
		if (weight > 0 && factoryLimit > 0)
			candidates.emplace_back(Candidate{country, weight, factoryLimit});
	}

	std::ranges::stable_sort(candidates, std::ranges::greater(), &Candidate::weight);
	if (candidates.size() > maxIndustrialCountries)
		candidates.resize(maxIndustrialCountries);
	return candidates;
}

double V2::FactoryAllocator::calculateIndustryWeight(const Country& country) const
{
	// Everyone is measured against everyone else. We can skip dividing by the global average, as only the ratios matter.
	auto weight = 0.0;
	for (const auto& state: country.getStates())
		if (const auto investment = state->getAverageInvestment(); !state->isColonial() && investment > 0)
			weight += static_cast<double>(state->getVanillaPopulation()) * std::pow(investment, devPushStrength);
	return weight * country.getIndustryFactor();
}

int V2::FactoryAllocator::calculateFactoryLimit(const Country& country) const
{
	long workingMen = 0;
	for (const auto& state: country.getStates())
		if (!state->isColonial())
			workingMen += state->getVanillaPopulation();
	// Pops are working men only, with three more people behind each.
	return static_cast<int>(std::lround(static_cast<double>(workingMen) * 4 / 1'000'000 * maxFactoriesPerMillion));
}

void V2::FactoryAllocator::distributeMachineParts(std::vector<Candidate>& candidates, std::deque<std::shared_ptr<Factory>>& factories) const
{
	// Nobody can build any factories until somebody makes machine parts. That has to be someone with people to work there and money to keep it running.
	for (auto& candidate: candidates)
	{
		const auto& factory = std::ranges::find(factories, "machine_parts_factory", &Factory::getTypeName);
		if (factory == factories.end())
			return;

		candidate.country->unlockFactory(**factory, machinePartsTechnologies);
		if (!candidate.country->addFactory(*factory))
			continue;
		++candidate.factoryCount;
		Log(LogLevel::Info) << "<> " << candidate.country->getTag() << " makes machine parts.";
		factories.erase(factory);
	}
}

void V2::FactoryAllocator::distributeFactories(std::vector<Candidate>& candidates, std::deque<std::shared_ptr<Factory>>& factories)
{
	// One by one, each factory goes to the country furthest behind its share. (Sainte-Lague method, same as handing out seats in a parliament.)
	while (!factories.empty())
	{
		Candidate* next = nullptr;
		auto highestClaim = 0.0;
		for (auto& candidate: candidates)
		{
			const auto claim = candidate.weight / (2.0 * candidate.factoryCount + 1);
			if (candidate.factoryCount < candidate.factoryLimit && claim > highestClaim)
			{
				next = &candidate;
				highestClaim = claim;
			}
		}
		if (!next)
			break;

		if (placeFactory(*next->country, factories))
			++next->factoryCount;
		else
			next->factoryLimit = next->factoryCount; // Can't build anything that's left.
	}
}

bool V2::FactoryAllocator::placeFactory(Country& country, std::deque<std::shared_ptr<Factory>>& factories)
{
	const auto& factory = std::ranges::find_if(factories, [&country](const auto& candidate) {
		return country.addFactory(candidate);
	});
	if (factory == factories.end())
		return false;
	factories.erase(factory);
	return true;
}
