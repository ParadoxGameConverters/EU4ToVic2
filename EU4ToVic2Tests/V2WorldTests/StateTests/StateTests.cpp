#include "Province/Province.h"
#include "State/State.h"
#include "gtest/gtest.h"

namespace
{
// Provinces 1 and 2 are coastal.
std::shared_ptr<V2::Province> prepProvince(const int id, const std::string& rgo = {})
{
	std::stringstream emptyInput;
	const mappers::ClimateMapper climateMapper(emptyInput);
	const mappers::TerrainDataMapper terrainDataMapper(emptyInput);
	const V2::ProvinceNameParser provinceNameParser(emptyInput);
	std::stringstream navalBaseInput;
	navalBaseInput << "1 = { building_position = { naval_base = yes } }\n";
	navalBaseInput << "2 = { building_position = { naval_base = yes } }\n";
	const mappers::NavalBaseMapper navalBaseMapper(navalBaseInput);

	auto province =
		 std::make_shared<V2::Province>(std::to_string(id) + " - Province.txt", climateMapper, terrainDataMapper, provinceNameParser, navalBaseMapper);
	province->setRgoType(rgo);
	return province;
}

std::shared_ptr<V2::Factory> prepFactory(const std::string& name, const std::string& inputs, const std::string& output)
{
	std::stringstream input;
	input << "input_goods = { " << inputs << " }\n";
	input << "output_goods = " << output << "\n";
	return std::make_shared<V2::Factory>(mappers::FactoryType(input, name));
}
} // namespace

TEST(V2World_StateTests, stateKnowsItsProvinces)
{
	V2::State state(7, prepProvince(1));
	state.addProvince(prepProvince(3));

	ASSERT_EQ(7, state.getID());
	ASSERT_EQ(2, state.getProvinces().size());
	ASSERT_TRUE(state.provInState(1));
	ASSERT_TRUE(state.provInState(3));
	ASSERT_FALSE(state.provInState(2));
}

TEST(V2World_StateTests, singleCoastalProvinceMakesStateCoastal)
{
	V2::State state(1, prepProvince(3));
	ASSERT_FALSE(state.isCoastal());

	state.addProvince(prepProvince(1));
	ASSERT_TRUE(state.isCoastal());
}

TEST(V2World_StateTests, territoriesDoNotAffectColoniesInProgress)
{
	const auto province = prepProvince(1);
	const auto colony = prepProvince(2);
	colony->setColonial(1);
	V2::State state(1, province);
	state.addProvince(colony);

	state.setProvincesAsTerritories();

	ASSERT_EQ(2, province->getColonyLevel());
	ASSERT_EQ(1, colony->getColonyLevel());
}

TEST(V2World_StateTests, statesAffectColoniesInProgress)
{
	const auto territory = prepProvince(1);
	territory->setColonial(2);
	const auto colony = prepProvince(2);
	colony->setColonial(1);
	V2::State state(1, territory);
	state.addProvince(colony);

	state.setProvincesAsStates();

	ASSERT_EQ(0, territory->getColonyLevel());
	ASSERT_EQ(0, colony->getColonyLevel());
}

TEST(V2World_StateTests, localSupplyComesFromProvinces)
{
	const V2::State state(1, prepProvince(1, "timber"));

	ASSERT_TRUE(state.hasLocalSupply("timber"));
	ASSERT_FALSE(state.hasLocalSupply("coal"));
}

TEST(V2World_StateTests, suppliedInputsAreShareOfInputsFoundInState)
{
	V2::State state(1, prepProvince(1, "timber"));
	state.addProvince(prepProvince(2, "coal"));

	ASSERT_EQ(1, state.getSuppliedInputs(prepFactory("lumber_mill", "timber = 1", "lumber")));
	ASSERT_EQ(0.5, state.getSuppliedInputs(prepFactory("steel_factory", "coal = 1 iron = 4", "steel")));
	ASSERT_EQ(0, state.getSuppliedInputs(prepFactory("fabric_factory", "cotton = 1", "fabric")));
	ASSERT_EQ(0, state.getSuppliedInputs(prepFactory("magic_factory", "", "magic")));
}

TEST(V2World_StateTests, existingFactoriesSupplyOtherFactories)
{
	V2::State state(1, prepProvince(1, "timber"));
	state.addFactory(prepFactory("lumber_mill", "timber = 1", "lumber"));

	ASSERT_EQ(1, state.getSuppliedInputs(prepFactory("furniture_factory", "timber = 1 lumber = 1", "furniture")));
}

TEST(V2World_StateTests, repeatedFactoryIsUpgradedAndNotAdded)
{
	V2::State state(1, prepProvince(1));
	state.addFactory(prepFactory("lumber_mill", "timber = 1", "lumber"));
	state.addFactory(prepFactory("lumber_mill", "timber = 1", "lumber"));
	state.addFactory(prepFactory("steel_factory", "coal = 1", "steel"));

	ASSERT_EQ(2, state.getFactoryCount());
}

TEST(V2World_StateTests, onlyHighestNavalBaseIsKept)
{
	const auto province = prepProvince(1);
	province->setNavalBaseLevel(1);
	const auto betterProvince = prepProvince(2);
	betterProvince->setNavalBaseLevel(2);
	V2::State state(1, province);
	state.addProvince(betterProvince);

	state.rebuildNavalBase();

	ASSERT_FALSE(province->hasNavalBase());
	ASSERT_EQ(2, betterProvince->getNavalBaseLevel());
}

TEST(V2World_StateTests, railroadsAreAddedToAllProvinces)
{
	const auto province = prepProvince(1);
	const auto otherProvince = prepProvince(2);
	V2::State state(1, province);
	state.addProvince(otherProvince);

	state.addRailroads();

	std::stringstream output;
	output << *province << *otherProvince;
	ASSERT_EQ("railroad = 1\nrailroad = 1\n", output.str());
}

TEST(V2World_StateTests, investmentIsAveragedOverProvincesIgnoringLostDevelopment)
{
	const auto pushed = prepProvince(1);
	pushed->setInvestedWeight(30);
	const auto devastated = prepProvince(2);
	devastated->setInvestedWeight(-50);
	V2::State state(1, pushed);
	state.addProvince(devastated);

	ASSERT_NEAR(15.0, state.getAverageInvestment(), 0.001);
}

TEST(V2World_StateTests, vanillaPopulationIsSumOfProvinces)
{
	const auto province = prepProvince(1);
	province->addVanillaPop(std::make_shared<V2::Pop>("farmers", 1000, "croat", "catholic"));
	const auto otherProvince = prepProvince(2);
	otherProvince->addVanillaPop(std::make_shared<V2::Pop>("artisans", 200, "croat", "catholic"));
	V2::State state(1, province);
	state.addProvince(otherProvince);

	ASSERT_EQ(1200, state.getVanillaPopulation());
}
