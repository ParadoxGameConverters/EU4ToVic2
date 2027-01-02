#include "Configuration.h"
#include "Country/Countries.h"
#include "Country/Country.h"
#include "CountryMappings/CountryMappings.h"
#include "CultureGroups/CultureGroupsManager.h"
#include "CultureMapper/CultureMapper.h"
#include "Geography/Continents.h"
#include "Province/Province.h"
#include "Regions/Regions.h"
#include "ReligionMapper/ReligionMapper.h"
#include "gmock/gmock-matchers.h"
#include "gtest/gtest.h"
using testing::UnorderedElementsAre;

namespace
{
// Province 1 is coastal, province 3 has neither climate, terrain nor a name.
std::shared_ptr<V2::Province> prepProvince(const int id)
{
	std::stringstream climateInput;
	climateInput << "mild_climate = { farm_rgo_size = 0 }\n"; // First come the modifiers, then the provinces.
	climateInput << "mild_climate = { 1 2 }\n";
	const mappers::ClimateMapper climateMapper(climateInput);
	std::stringstream terrainInput;
	const mappers::TerrainDataMapper terrainDataMapper(terrainInput);
	std::stringstream nameInput;
	nameInput << "PROV1;Rijeka;x\n";
	nameInput << "PROV2;Zagreb;x\n";
	const V2::ProvinceNameParser provinceNameParser(nameInput);
	std::stringstream navalBaseInput;
	navalBaseInput << "1 = { building_position = { naval_base = yes } }\n";
	const mappers::NavalBaseMapper navalBaseMapper(navalBaseInput);

	return std::make_shared<V2::Province>(std::to_string(id) + " - Province.txt", climateMapper, terrainDataMapper, provinceNameParser, navalBaseMapper);
}

mappers::ProvinceMapper prepProvinceMapper(const std::string& links = {})
{
	std::stringstream input;
	input << "0.0.0.0 = { " << links << " }\n";
	std::stringstream colonialInput;
	return mappers::ProvinceMapper(input, colonialInput, Configuration());
}

mappers::CustomPopShaping prepPopShaping()
{
	std::stringstream input;
	return mappers::CustomPopShaping(input);
}

// Puts the given pops into the province as-is.
void setPops(const std::shared_ptr<V2::Province>& province, const std::vector<std::shared_ptr<V2::Pop>>& pops)
{
	for (const auto& pop: pops)
		province->addVanillaPop(pop);
	V2::Country owner;
	owner.addProvince(province);
	theConfiguration.setVN(); // VN keeps vanilla pops in provinces outside of its map.
	owner.setupPops(1, V2::CIV_ALGORITHM::newer, prepProvinceMapper(), prepPopShaping());
	theConfiguration = Configuration();
}

std::shared_ptr<EU4::Province> prepEU4Province(const int id, const std::string& details = {})
{
	std::stringstream input;
	input << "owner = CRO\n";
	input << "is_city = yes\n";
	input << "base_tax = 3\n";
	input << "history = { culture = croatian religion = catholic }\n";
	input << details;
	auto province = std::make_shared<EU4::Province>("-" + std::to_string(id), input);

	std::stringstream areasInput;
	const EU4::Areas areas(areasInput);
	province->buildPopRatio(mappers::SuperGroupMapper(), EU4::Regions(areas));
	province->determineProvinceWeight(mappers::Buildings());
	return province;
}

// EU4 provinces 1 and 2 map to V2 province 1, EU4 tags CRO and SER to themselves.
void convertProvince(V2::Province& province, const std::vector<std::shared_ptr<EU4::Province>>& eu4Provinces, const bool hreDecentralized = false)
{
	std::stringstream areasInput;
	const EU4::Areas areas(areasInput);
	std::stringstream cultureInput;
	cultureInput << "link = { eu4 = croatian vic2 = croat }\n";
	mappers::CultureMapper cultureMapper(cultureInput);
	std::stringstream slaveInput;
	slaveInput << "link = { eu4 = croatian vic2 = slave_croat }\n";
	const mappers::CultureMapper slaveCultureMapper(slaveInput);
	std::stringstream continentsInput;
	continentsInput << "europe = { 1 2 }\n";
	const mappers::Continents continents(continentsInput);
	std::stringstream religionInput;
	religionInput << "link = { eu4 = catholic v2 = catholic }\n";
	const mappers::ReligionMapper religionMapper(religionInput);

	const auto provinceMapper = prepProvinceMapper("link = { eu4 = 1 eu4 = 2 v2 = 1 }");
	std::stringstream titleInput;
	std::stringstream regionsInput;
	std::stringstream colonialTagInput;
	std::stringstream countryInput;
	countryInput << "link = { eu4 = CRO v2 = CRO }\n";
	countryInput << "link = { eu4 = SER v2 = SER }\n";
	mappers::CountryMappings countryMapper(countryInput, titleInput, regionsInput, colonialTagInput);
	std::stringstream ideaInput;
	std::stringstream eu4CountriesInput;
	eu4CountriesInput << "CRO = { } SER = { }\n";
	const EU4::Countries countries(GameVersion("1.37"), eu4CountriesInput, mappers::IdeaEffectMapper(ideaInput));
	std::stringstream cultureGroupsInput;
	countryMapper.createMappings(std::make_shared<mappers::CultureGroupsManager>(cultureGroupsInput), countries.getTheCountries(), provinceMapper);

	province.convertFromOldProvince(eu4Provinces,
		 countries.getTheCountries(),
		 EU4::Regions(areas),
		 cultureMapper,
		 slaveCultureMapper,
		 continents,
		 religionMapper,
		 countryMapper,
		 provinceMapper,
		 hreDecentralized,
		 std::nullopt);
}

std::map<std::string, int> popSizes(const V2::Province& province)
{
	std::map<std::string, int> sizes;
	for (const auto& pop: province.getPops("*"))
		sizes[pop->getType()] += pop->getSize();
	return sizes;
}
} // namespace

TEST(V2World_ProvinceTests, provinceIsSetUpFromMappers)
{
	const auto province = prepProvince(1);
	const auto inlandProvince = prepProvince(2);

	ASSERT_EQ(1, province->getID());
	ASSERT_EQ("Rijeka", province->getName());
	ASSERT_EQ("mild_climate", province->getClimate());
	ASSERT_TRUE(province->isCoastal());
	ASSERT_FALSE(inlandProvince->isCoastal());
}

TEST(V2World_ProvinceTests, filenameWithoutNumberThrows)
{
	std::stringstream input;
	const mappers::ClimateMapper climateMapper(input);
	const mappers::TerrainDataMapper terrainDataMapper(input);
	const V2::ProvinceNameParser provinceNameParser(input);
	const mappers::NavalBaseMapper navalBaseMapper(input);

	ASSERT_THROW(V2::Province("Zagreb.txt", climateMapper, terrainDataMapper, provinceNameParser, navalBaseMapper), std::runtime_error);
}

TEST(V2World_ProvinceTests, ownerHasNoCoreOnTerritory)
{
	const auto province = prepProvince(1);
	province->setOwner("CRO");
	province->setTerritorialCore(true);

	province->addCore("CRO");
	province->addCore("SER");

	ASSERT_THAT(province->getCores(), UnorderedElementsAre("SER"));
}

TEST(V2World_ProvinceTests, sterilizedProvinceBelongsToNoone)
{
	const auto province = prepProvince(1);
	province->setOwner("CRO");
	province->setController("CRO");
	province->addCore("CRO");

	province->sterilizeProvince();

	ASSERT_TRUE(province->getOwner().empty());
	ASSERT_TRUE(province->getController().empty());
	ASSERT_TRUE(province->getCores().empty());
}

TEST(V2World_ProvinceTests, provinceIsOutput)
{
	const auto province = prepProvince(1);
	province->setOwner("CRO");
	province->setController("SER");
	province->addCore("CRO");
	province->setRgoType("fish");
	province->setColonial(2);
	province->setNavalBaseLevel(1);
	province->setFortLevel(1);
	province->increaseRailLevel(1);

	std::stringstream output;
	output << *province;

	std::stringstream expected;
	expected << "owner=CRO\n";
	expected << "controller=SER\n";
	expected << "add_core=CRO\n";
	expected << "trade_goods = fish\n";
	expected << "colonial=2\n";
	expected << "naval_base = 1\n";
	expected << "fort = 1\n";
	expected << "railroad = 1\n";
	ASSERT_EQ(expected.str(), output.str());
}

TEST(V2World_ProvinceTests, populationCanBeExamined)
{
	const auto province = prepProvince(1);
	setPops(province,
		 {std::make_shared<V2::Pop>("farmers", 700, "croat", "catholic"),
			  std::make_shared<V2::Pop>("soldiers", 100, "croat", "catholic"),
			  std::make_shared<V2::Pop>("farmers", 200, "serb", "orthodox")});

	ASSERT_EQ(1000, province->getTotalPopulation());
	ASSERT_EQ("croat", *province->getDominantCulture());
	ASSERT_EQ(2, province->getPops("farmers").size());
	ASSERT_EQ(3, province->getPops("*").size());
	ASSERT_THAT(province->getCulturesOverThreshold(0.5), UnorderedElementsAre("croat"));
	ASSERT_THAT(province->getCulturesOverThreshold(0.2), UnorderedElementsAre("croat", "serb"));
}

TEST(V2World_ProvinceTests, emptyProvinceHasNoPopulation)
{
	const auto province = prepProvince(1);

	ASSERT_EQ(0, province->getTotalPopulation());
	ASSERT_FALSE(province->getDominantCulture());
	ASSERT_TRUE(province->getCulturesOverThreshold(0).empty());
	ASSERT_FALSE(province->getPopsForOutput());
}

TEST(V2World_ProvinceTests, unconvertedProvinceOutputsVanillaPops)
{
	const auto province = prepProvince(1);
	province->addVanillaPop(std::make_shared<V2::Pop>("farmers", 700, "croat", "catholic"));

	const auto pops = province->getPopsForOutput();

	ASSERT_EQ(1, pops->first);
	ASSERT_EQ(1, pops->second.size());
	ASSERT_EQ(700, pops->second[0]->getSize());
}

TEST(V2World_ProvinceTests, soldiersSupportRegimentsAccordingToTheirSize)
{
	const auto province = prepProvince(1);
	setPops(province, {std::make_shared<V2::Pop>("soldiers", 4133, "croat", "catholic")});

	ASSERT_NE(nullptr, province->getSoldierPopForArmy()); // First one takes 1033.
	ASSERT_NE(nullptr, province->getSoldierPopForArmy()); // Each one after that 3100.
	ASSERT_EQ(nullptr, province->getSoldierPopForArmy());
	ASSERT_NE(nullptr, province->getSoldierPopForArmy(true));
}

TEST(V2World_ProvinceTests, soldiersGrowFromFarmersOfSameCultureAndReligion)
{
	const auto province = prepProvince(1);
	setPops(province,
		 {std::make_shared<V2::Pop>("soldiers", 33, "croat", "catholic"),
			  std::make_shared<V2::Pop>("farmers", 10000, "croat", "orthodox"),
			  std::make_shared<V2::Pop>("farmers", 9000, "croat", "catholic")});

	const auto soldiers = province->getSoldierPopForArmy();

	ASSERT_EQ(1033, soldiers->getSize());
	ASSERT_EQ(10000, province->getPops("farmers")[0]->getSize());
	ASSERT_EQ(8000, province->getPops("farmers")[1]->getSize());
}

TEST(V2World_ProvinceTests, farmersAreNotDraftedUnderTenPercentOfPopulation)
{
	const auto province = prepProvince(1);
	setPops(province,
		 {std::make_shared<V2::Pop>("soldiers", 33, "croat", "catholic"),
			  std::make_shared<V2::Pop>("farmers", 1900, "croat", "catholic"),
			  std::make_shared<V2::Pop>("artisans", 8000, "croat", "catholic")});

	ASSERT_EQ(nullptr, province->getSoldierPopForArmy());
	ASSERT_EQ(1900, province->getPops("farmers")[0]->getSize());
}

TEST(V2World_ProvinceTests, soldierCapacityConsistsOfSoldiersAndDraftableFarmers)
{
	const auto province = prepProvince(1);
	setPops(province, {std::make_shared<V2::Pop>("soldiers", 2000, "croat", "catholic"), std::make_shared<V2::Pop>("farmers", 8000, "croat", "catholic")});

	ASSERT_EQ(std::pair(2000, 7000), province->getAvailableSoldierCapacity());
	province->getSoldierPopForArmy();
	ASSERT_EQ(std::pair(967, 7000), province->getAvailableSoldierCapacity());
}

TEST(V2World_ProvinceTests, regimentsAreNumberedByType)
{
	const auto province = prepProvince(2);

	ASSERT_EQ("1st Zagreb Infantry", province->getRegimentName(V2::REGIMENTTYPE::infantry));
	ASSERT_EQ("2nd Zagreb Infantry", province->getRegimentName(V2::REGIMENTTYPE::infantry));
	ASSERT_EQ("1st Zagreb Irregulars", province->getRegimentName(V2::REGIMENTTYPE::irregular));
	ASSERT_EQ("1st Zagreb Cavalry", province->getRegimentName(V2::REGIMENTTYPE::cavalry));
	ASSERT_EQ("1st Zagreb Artillery", province->getRegimentName(V2::REGIMENTTYPE::artillery));
	ASSERT_EQ("1st Zagreb Man'o'war", province->getRegimentName(V2::REGIMENTTYPE::manowar));
	ASSERT_EQ("1st Zagreb Frigate", province->getRegimentName(V2::REGIMENTTYPE::frigate));
	ASSERT_EQ("1st Zagreb Clipper Transport", province->getRegimentName(V2::REGIMENTTYPE::clipper_transport));
}

TEST(V2World_ProvinceTests, coresAreConvertedFromAllSources)
{
	const auto province = prepProvince(1);
	province->addCore("TUR");

	convertProvince(*province, {prepEU4Province(1, "cores = { CRO }"), prepEU4Province(2, "cores = { SER XXX }")});

	ASSERT_THAT(province->getEU4IDs(), UnorderedElementsAre(1, 2));
	ASSERT_THAT(province->getCores(), UnorderedElementsAre("CRO", "SER"));
	ASSERT_EQ("europe", province->getContinent());
}

TEST(V2World_ProvinceTests, investedWeightIsAverageOfAllSources)
{
	const auto province = prepProvince(1);

	// Base tax is 3 in both.
	convertProvince(*province, {prepEU4Province(1, "base_production = 20"), prepEU4Province(2, "base_production = 4")});

	ASSERT_NEAR(15.0, province->getInvestedWeight(), 0.001);
}

TEST(V2World_ProvinceTests, buildingsAreConverted)
{
	const auto province = prepProvince(1);

	convertProvince(*province, {prepEU4Province(1, "buildings = { grand_shipyard = yes drydock = yes fort_18th = yes }")});

	ASSERT_EQ(2, province->getNavalBaseLevel());
	std::stringstream output;
	output << *province;
	ASSERT_NE(std::string::npos, output.str().find("fort = 1\n"));
}

TEST(V2World_ProvinceTests, navalBasesAndFortsAreCapped)
{
	const auto province = prepProvince(1);
	const std::string buildings = "buildings = { grand_shipyard = yes drydock = yes fort_18th = yes }";

	convertProvince(*province, {prepEU4Province(1, buildings), prepEU4Province(2, buildings)});

	ASSERT_EQ(2, province->getNavalBaseLevel());
	std::stringstream output;
	output << *province;
	ASSERT_NE(std::string::npos, output.str().find("fort = 1\n"));
}

TEST(V2World_ProvinceTests, provincesThatAreNotCitiesAreColonies)
{
	const auto province = prepProvince(1);
	const auto colony = prepProvince(1);

	convertProvince(*province, {prepEU4Province(1)});
	convertProvince(*colony, {prepEU4Province(1, "is_city = no")});

	ASSERT_FALSE(province->isColony());
	ASSERT_EQ(1, colony->getColonyLevel());
	ASSERT_TRUE(colony->isTerritorialCore());
}

TEST(V2World_ProvinceTests, singleTerritoryMakesTerritory)
{
	const auto province = prepProvince(1);

	convertProvince(*province, {prepEU4Province(1, "territorial_core = { CRO }"), prepEU4Province(2)});

	ASSERT_EQ(2, province->getColonyLevel());
	ASSERT_TRUE(province->isTerritorialCore());
}

TEST(V2World_ProvinceTests, hreCoreIsAddedUnlessDecentralized)
{
	const auto province = prepProvince(1);
	const auto decentralizedProvince = prepProvince(1);

	convertProvince(*province, {prepEU4Province(1, "hre = yes")});
	convertProvince(*decentralizedProvince, {prepEU4Province(1, "hre = yes")}, true);

	ASSERT_EQ("HLR", *province->getHRECore());
	ASSERT_TRUE(province->hasCore("HLR"));
	ASSERT_FALSE(decentralizedProvince->getHRECore());
	ASSERT_FALSE(decentralizedProvince->hasCore("HLR"));
}

TEST(V2World_ProvinceTests, vanillaPopulationIsDistributedAmongPopTypes)
{
	const auto province = prepProvince(1);
	province->addVanillaPop(std::make_shared<V2::Pop>("farmers", 10000, "vanilla_culture", "vanilla_religion"));
	convertProvince(*province, {prepEU4Province(1)});
	V2::Country owner;
	owner.setCivilized(true);
	owner.addProvince(province);

	owner.setupPops(1, V2::CIV_ALGORITHM::newer, prepProvinceMapper(), prepPopShaping());

	ASSERT_EQ(10000, province->getTotalPopulation());
	ASSERT_EQ("croat", *province->getDominantCulture());
	ASSERT_EQ("catholic", province->getPops("farmers")[0]->getReligion());
	const std::map<std::string, int> expected =
		 {{"soldiers", 100}, {"artisans", 400}, {"clergymen", 65}, {"bureaucrats", 10}, {"officers", 8}, {"aristocrats", 84}, {"farmers", 9333}};
	ASSERT_EQ(expected, popSizes(*province));
}

TEST(V2World_ProvinceTests, olderSavesDistributePopsDifferently)
{
	const auto province = prepProvince(1);
	province->addVanillaPop(std::make_shared<V2::Pop>("farmers", 10000, "vanilla_culture", "vanilla_religion"));
	convertProvince(*province, {prepEU4Province(1)});
	V2::Country owner;
	owner.setCivilized(true);
	owner.addProvince(province);

	owner.setupPops(1, V2::CIV_ALGORITHM::older, prepProvinceMapper(), prepPopShaping());

	const std::map<std::string, int> expected =
		 {{"soldiers", 100}, {"artisans", 400}, {"clergymen", 95}, {"bureaucrats", 10}, {"officers", 4}, {"aristocrats", 77}, {"farmers", 9314}};
	ASSERT_EQ(expected, popSizes(*province));
}

TEST(V2World_ProvinceTests, buildingsAffectPopTypes)
{
	const auto province = prepProvince(1);
	province->addVanillaPop(std::make_shared<V2::Pop>("farmers", 10000, "vanilla_culture", "vanilla_religion"));
	convertProvince(*province,
		 {prepEU4Province(1, "buildings = { workshop = yes barracks = yes courthouse = yes marketplace = yes university = yes farm_estate = yes }")});
	V2::Country owner;
	owner.setCivilized(true);
	owner.addProvince(province);

	owner.setupPops(1, V2::CIV_ALGORITHM::newer, prepProvinceMapper(), prepPopShaping());

	const std::map<std::string, int> expected =
		 {{"soldiers", 190}, {"artisans", 900}, {"clergymen", 130}, {"bureaucrats", 14}, {"officers", 12}, {"aristocrats", 196}, {"farmers", 8558}};
	ASSERT_EQ(expected, popSizes(*province));
}

TEST(V2World_ProvinceTests, bestBuildingOfAllSourcesCounts)
{
	const auto province = prepProvince(1);
	province->addVanillaPop(std::make_shared<V2::Pop>("farmers", 10000, "vanilla_culture", "vanilla_religion"));
	convertProvince(*province, {prepEU4Province(1, "buildings = { workshop = yes }"), prepEU4Province(2, "buildings = { counting_house = yes }")});
	V2::Country owner;
	owner.setCivilized(true);
	owner.addProvince(province);

	owner.setupPops(1, V2::CIV_ALGORITHM::newer, prepProvinceMapper(), prepPopShaping());

	ASSERT_EQ(1400, popSizes(*province).at("artisans"));
}

TEST(V2World_ProvinceTests, factoriesBringCraftsmenClerksAndCapitalistsToCivilizedOwners)
{
	std::stringstream factoryInput;
	const auto factory = std::make_shared<V2::Factory>(mappers::FactoryType(factoryInput, "lumber_mill"));
	const auto province = prepProvince(1);
	province->addVanillaPop(std::make_shared<V2::Pop>("farmers", 20000, "vanilla_culture", "vanilla_religion"));
	convertProvince(*province, {prepEU4Province(1)});
	V2::Country owner;
	owner.setCivilized(true);
	owner.addProvince(province);
	std::stringstream portInput;
	owner.addState(std::make_shared<V2::State>(1, province), mappers::PortProvinces(portInput));
	owner.addFactory(factory);

	owner.setupPops(1, V2::CIV_ALGORITHM::newer, prepProvinceMapper(), prepPopShaping());

	const auto sizes = popSizes(*province);
	ASSERT_EQ(8170, sizes.at("craftsmen"));
	ASSERT_EQ(493, sizes.at("clerks"));
	ASSERT_EQ(42, sizes.at("capitalists"));
}

TEST(V2World_ProvinceTests, uncivilizedOwnersHaveFewerBureaucratsAndNoFactoryPops)
{
	std::stringstream factoryInput;
	const auto province = prepProvince(1);
	province->addVanillaPop(std::make_shared<V2::Pop>("farmers", 10000, "vanilla_culture", "vanilla_religion"));
	convertProvince(*province, {prepEU4Province(1)});
	province->addFactory(std::make_shared<V2::Factory>(mappers::FactoryType(factoryInput, "lumber_mill")));
	V2::Country owner;
	owner.addProvince(province);

	owner.setupPops(1, V2::CIV_ALGORITHM::newer, prepProvinceMapper(), prepPopShaping());

	const auto sizes = popSizes(*province);
	ASSERT_EQ(5, sizes.at("bureaucrats"));
	ASSERT_FALSE(sizes.contains("craftsmen"));
	ASSERT_FALSE(sizes.contains("clerks"));
	ASSERT_FALSE(sizes.contains("capitalists"));
}

TEST(V2World_ProvinceTests, minoritiesAreCarvedOutOfConvertedPops)
{
	const auto province = prepProvince(1);
	province->addVanillaPop(std::make_shared<V2::Pop>("farmers", 10000, "vanilla_culture", "vanilla_religion"));
	province->addMinorityPop(std::make_shared<V2::Pop>("farmers", 1000, "", "jewish"));
	convertProvince(*province, {prepEU4Province(1), prepEU4Province(2, "history = { culture = croatian religion = protestant }")});
	V2::Country owner;
	owner.setCivilized(true);
	owner.addProvince(province);

	owner.setupPops(1, V2::CIV_ALGORITHM::newer, prepProvinceMapper(), prepPopShaping());

	std::map<std::string, int> farmers;
	for (const auto& pop: province->getPops("farmers"))
	{
		ASSERT_EQ("croat", pop->getCulture());
		farmers[pop->getReligion()] = pop->getSize();
	}
	ASSERT_EQ(1000, farmers.at("jewish"));
	ASSERT_EQ(farmers.at("catholic"), farmers.at("noreligion")); // Both majorities gave half.
	ASSERT_NEAR(10000, province->getTotalPopulation(), 10);
}

TEST(V2World_ProvinceTests, slavesAreTakenFromFarmers)
{
	const auto province = prepProvince(1);
	province->addVanillaPop(std::make_shared<V2::Pop>("farmers", 10000, "vanilla_culture", "vanilla_religion"));
	convertProvince(*province, {prepEU4Province(1)});
	province->setSlaveProportion(0.2);
	V2::Country owner;
	owner.setCivilized(true);
	owner.addProvince(province);

	owner.setupPops(1, V2::CIV_ALGORITHM::newer, prepProvinceMapper(), prepPopShaping());

	ASSERT_EQ(2000, province->getPops("slaves")[0]->getSize());
	ASSERT_EQ("slave_croat", province->getPops("slaves")[0]->getCulture());
	ASSERT_EQ(7333, province->getPops("farmers")[0]->getSize());
}

TEST(V2World_ProvinceTests, provinceWithoutSlaveCultureAndContinentUsesAfricanMinors)
{
	const auto province = prepProvince(1);
	province->addVanillaPop(std::make_shared<V2::Pop>("farmers", 10000, "vanilla_culture", "vanilla_religion"));
	convertProvince(*province, {prepEU4Province(777, "history = { culture = unmapped religion = catholic }")});
	province->setSlaveProportion(0.2);
	V2::Country owner;
	owner.addProvince(province);

	owner.setupPops(1, V2::CIV_ALGORITHM::newer, prepProvinceMapper(), prepPopShaping());

	ASSERT_EQ("african_minor", province->getPops("slaves")[0]->getCulture());
}
