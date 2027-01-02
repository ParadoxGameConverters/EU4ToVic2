#ifndef FACTORY_ALLOCATOR_H
#define FACTORY_ALLOCATOR_H
#include <deque>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace mappers
{
class IndustryDefinesMapper;
} // namespace mappers

namespace V2
{
class Country;
class Factory;

// Shares starting factories among countries by what was invested in their land in EU4.
class FactoryAllocator
{
  public:
	explicit FactoryAllocator(const mappers::IndustryDefinesMapper& industryDefines);

	void allocateFactories(const std::map<std::string, std::shared_ptr<Country>>& countries, std::deque<std::shared_ptr<Factory>> factories) const;

	// Keeps this share of factories, about the same of every type. Machine parts all stay, as nobody can build anything without them.
	[[nodiscard]] static std::deque<std::shared_ptr<Factory>> scaleFactories(const std::deque<std::shared_ptr<Factory>>& factories, double share);

	[[nodiscard]] double calculateIndustryWeight(const Country& country) const;
	[[nodiscard]] int calculateFactoryLimit(const Country& country) const;

  private:
	struct Candidate
	{
		std::shared_ptr<Country> country;
		double weight = 0;
		int factoryLimit = 0;
		int factoryCount = 0;
	};

	[[nodiscard]] std::vector<Candidate> gatherCandidates(const std::map<std::string, std::shared_ptr<Country>>& countries) const;
	void distributeMachineParts(std::vector<Candidate>& candidates, std::deque<std::shared_ptr<Factory>>& factories) const;
	static void distributeFactories(std::vector<Candidate>& candidates, std::deque<std::shared_ptr<Factory>>& factories);
	static bool placeFactory(Country& country, std::deque<std::shared_ptr<Factory>>& factories);

	double devPushStrength = 0;
	double maxFactoriesPerMillion = 0;
	size_t maxIndustrialCountries = 0;
	std::set<std::string> machinePartsTechnologies;
};
} // namespace V2

#endif // FACTORY_ALLOCATOR_H
