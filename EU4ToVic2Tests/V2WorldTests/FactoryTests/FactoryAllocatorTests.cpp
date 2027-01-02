#include "Configuration.h"
#include "Country/Country.h"
#include "Factory/FactoryAllocator.h"
#include "IndustryDefines/IndustryDefinesMapper.h"
#include "State/State.h"
#include "gtest/gtest.h"
#include <algorithm>

namespace
{
std::shared_ptr<V2::State> prepState(const int id, const double investment, const int millionsOfPeople)
{
	std::stringstream input;
	const auto province = std::make_shared<V2::Province>(std::to_string(id) + " - Province.txt",
		 mappers::ClimateMapper(input),
		 mappers::TerrainDataMapper(input),
		 V2::ProvinceNameParser(input),
		 mappers::NavalBaseMapper(input));
	province->setInvestedWeight(investment);
	province->addVanillaPop(std::make_shared<V2::Pop>("farmers", millionsOfPeople * 250'000, "croat", "catholic")); // Only working men are counted.
	return std::make_shared<V2::State>(id, province);
}

std::shared_ptr<V2::Country> prepCountry(const std::vector<std::shared_ptr<V2::State>>& states)
{
	auto country = std::make_shared<V2::Country>();
	country->setCivilized(true);
	country->setIndustryFactor(1);
	std::stringstream portInput;
	for (const auto& state: states)
		country->addState(state, mappers::PortProvinces(portInput));
	return country;
}

// Countries with a single state.
std::shared_ptr<V2::Country> prepCountry(const double investment, const int millionsOfPeople)
{
	return prepCountry({prepState(1, investment, millionsOfPeople)});
}

std::deque<std::shared_ptr<V2::Factory>> prepFactories(const int count, const std::string& details = {})
{
	std::deque<std::shared_ptr<V2::Factory>> factories;
	for (auto i = 0; i < count; ++i)
	{
		std::stringstream input;
		input << details;
		factories.push_back(std::make_shared<V2::Factory>(mappers::FactoryType(input, "factory_" + std::to_string(i))));
	}
	return factories;
}

std::deque<std::shared_ptr<V2::Factory>> prepMachineParts(const int count)
{
	std::deque<std::shared_ptr<V2::Factory>> factories;
	for (auto i = 0; i < count; ++i)
	{
		std::stringstream input;
		mappers::FactoryType factoryType(input, "machine_parts_factory");
		factoryType.assignTechsAndCounts(std::nullopt, "precision_work", 1);
		factories.push_back(std::make_shared<V2::Factory>(factoryType));
	}
	return factories;
}

V2::FactoryAllocator prepAllocator(const std::string& defines = {})
{
	std::stringstream input;
	input << defines;
	return V2::FactoryAllocator(mappers::IndustryDefinesMapper(input));
}
} // namespace

TEST(V2World_FactoryAllocatorTests, twiceTheInvestmentGetsTwiceTheIndustry)
{
	const auto pushed = prepCountry(20, 10);
	const auto neglected = prepCountry(10, 10);

	prepAllocator().allocateFactories({{"AAA", pushed}, {"BBB", neglected}}, prepFactories(6));

	ASSERT_EQ(4, pushed->getNumFactories());
	ASSERT_EQ(2, neglected->getNumFactories());
}

TEST(V2World_FactoryAllocatorTests, strongerDevPushMakesDifferencesBigger)
{
	const auto pushed = prepCountry(20, 10);
	const auto neglected = prepCountry(10, 10);

	prepAllocator("dev_push_strength = 2").allocateFactories({{"AAA", pushed}, {"BBB", neglected}}, prepFactories(5));

	ASSERT_EQ(4, pushed->getNumFactories());
	ASSERT_EQ(1, neglected->getNumFactories());
}

TEST(V2World_FactoryAllocatorTests, populousCountryGetsMoreForTheSameInvestment)
{
	const auto populous = prepCountry(10, 30);
	const auto sparse = prepCountry(10, 10);

	prepAllocator().allocateFactories({{"AAA", populous}, {"BBB", sparse}}, prepFactories(4));

	ASSERT_EQ(3, populous->getNumFactories());
	ASSERT_EQ(1, sparse->getNumFactories());
}

TEST(V2World_FactoryAllocatorTests, factoriesNeedWorkersAndOthersGetWhatIsLeft)
{
	const auto cityState = prepCountry(100, 2);
	const auto neighbor = prepCountry(10, 10);

	prepAllocator("max_factories_per_million = 1").allocateFactories({{"AAA", cityState}, {"BBB", neighbor}}, prepFactories(6));

	ASSERT_EQ(2, cityState->getNumFactories());
	ASSERT_EQ(4, neighbor->getNumFactories());
}

TEST(V2World_FactoryAllocatorTests, onlyBiggestInvestorsIndustrialize)
{
	const auto first = prepCountry(12, 10);
	const auto second = prepCountry(11, 10);
	const auto third = prepCountry(10, 10);

	prepAllocator("max_industrial_countries = 2").allocateFactories({{"AAA", third}, {"BBB", second}, {"CCC", first}}, prepFactories(6));

	ASSERT_EQ(3, first->getNumFactories());
	ASSERT_EQ(3, second->getNumFactories());
	ASSERT_EQ(0, third->getNumFactories());
}

TEST(V2World_FactoryAllocatorTests, uncivilizedAndUnindustrialCountriesGetNothing)
{
	const auto uncivilized = prepCountry(50, 10);
	uncivilized->setCivilized(false);
	const auto unindustrial = prepCountry(50, 10);
	unindustrial->setIndustryFactor(0);
	const auto industrial = prepCountry(1, 10);

	prepAllocator().allocateFactories({{"AAA", uncivilized}, {"BBB", unindustrial}, {"CCC", industrial}}, prepFactories(3));

	ASSERT_EQ(0, uncivilized->getNumFactories());
	ASSERT_EQ(0, unindustrial->getNumFactories());
	ASSERT_EQ(3, industrial->getNumFactories());
}

TEST(V2World_FactoryAllocatorTests, nobodyGetsFactoriesWithoutInvestment)
{
	const auto country = prepCountry(0, 10);

	prepAllocator().allocateFactories({{"AAA", country}}, prepFactories(3));

	ASSERT_EQ(0, country->getNumFactories());
}

TEST(V2World_FactoryAllocatorTests, factoriesNobodyCanBuildAreSkipped)
{
	const auto country = prepCountry(10, 10);
	auto factories = prepFactories(1, "is_coastal = yes");
	factories.push_back(prepFactories(1).front());

	prepAllocator().allocateFactories({{"AAA", country}}, factories);

	ASSERT_EQ(1, country->getNumFactories());
}

TEST(V2World_FactoryAllocatorTests, coloniesDoNotCount)
{
	const auto home = prepState(1, 10, 2);
	const auto colony = prepState(2, 50, 20);
	colony->setColonial(true);

	const auto allocator = prepAllocator();
	const auto country = prepCountry({home, colony});

	ASSERT_NEAR(500'000 * 10, allocator.calculateIndustryWeight(*country), 0.001);
	ASSERT_EQ(3, allocator.calculateFactoryLimit(*country)); // 1.5 per million
}

TEST(V2World_FactoryAllocatorTests, biggestIndustriesShareMachineParts)
{
	const auto first = prepCountry(30, 10);
	const auto second = prepCountry(20, 10);
	const auto third = prepCountry(10, 10);
	const auto cityState = prepCountry(50, 1);

	prepAllocator().allocateFactories({{"AAA", cityState}, {"BBB", third}, {"CCC", second}, {"DDD", first}}, prepMachineParts(2));

	ASSERT_EQ(1, first->getNumFactories());
	ASSERT_EQ(1, second->getNumFactories());
	ASSERT_EQ(0, third->getNumFactories());
	ASSERT_EQ(0, cityState->getNumFactories());
}

TEST(V2World_FactoryAllocatorTests, machinePartsComeWithTechnologiesAndInvention)
{
	theConfiguration.setHybridMod(Configuration::HYBRIDMOD::HPM);
	const auto country = prepCountry(10, 10);

	prepAllocator("hpm_machine_parts_technologies = { mechanical_production interchangeable_parts }").allocateFactories({{"AAA", country}}, prepMachineParts(1));

	std::stringstream output;
	output << *country;
	ASSERT_NE(std::string::npos, output.str().find("interchangeable_parts = 1\n"));
	ASSERT_NE(std::string::npos, output.str().find("mechanical_production = 1\n"));
	ASSERT_NE(std::string::npos, output.str().find("precision_work = yes\n"));
}

TEST(V2World_FactoryAllocatorTests, machinePartsCountTowardsShareOfIndustry)
{
	const auto first = prepCountry(11, 10);
	const auto second = prepCountry(10, 10);
	auto factories = prepFactories(1);
	factories.push_back(prepMachineParts(1).front());

	prepAllocator().allocateFactories({{"AAA", first}, {"BBB", second}}, factories);

	ASSERT_EQ(1, first->getNumFactories());
	ASSERT_EQ(1, second->getNumFactories());
}

TEST(V2World_FactoryAllocatorTests, scalingKeepsShareOfEveryFactoryType)
{
	std::deque<std::shared_ptr<V2::Factory>> factories;
	for (const auto& [name, count]: std::vector<std::pair<std::string, int>>{{"fabric_factory", 10}, {"steel_factory", 6}})
		for (auto i = 0; i < count; ++i)
		{
			std::stringstream input;
			factories.push_back(std::make_shared<V2::Factory>(mappers::FactoryType(input, name)));
		}

	const auto scaledFactories = V2::FactoryAllocator::scaleFactories(factories, 0.5);

	ASSERT_EQ(8, scaledFactories.size());
	ASSERT_EQ(5, std::ranges::count(scaledFactories, "fabric_factory", &V2::Factory::getTypeName));
	ASSERT_EQ(3, std::ranges::count(scaledFactories, "steel_factory", &V2::Factory::getTypeName));
}

TEST(V2World_FactoryAllocatorTests, fullShareKeepsAllFactories)
{
	ASSERT_EQ(95, V2::FactoryAllocator::scaleFactories(prepFactories(95), 1).size());
}

TEST(V2World_FactoryAllocatorTests, scalingKeepsAllMachineParts)
{
	ASSERT_EQ(3, V2::FactoryAllocator::scaleFactories(prepMachineParts(3), 0.1).size());
}
