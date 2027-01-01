#include "Army/Army.h"
#include "Configuration.h"
#include "Country/Country.h"
#include "UnitTypes/UnitTypeMapper.h"
#include "gmock/gmock-matchers.h"
#include "gtest/gtest.h"
using testing::ElementsAre;
using testing::UnorderedElementsAre;

namespace
{
// EU4 province 1 maps to V2 province 1 and 2 to 2, EU4 province 9 is at sea.
mappers::ProvinceMapper prepProvinceMapper()
{
	std::stringstream input;
	input << "0.0.0.0 = {\n";
	input << "\tlink = { eu4 = 1 v2 = 1 }\n";
	input << "\tlink = { eu4 = 2 v2 = 2 }\n";
	input << "\tlink = { eu4 = 9 v2 = 3000 }\n";
	input << "}\n";
	std::stringstream colonialInput;
	return mappers::ProvinceMapper(input, colonialInput, Configuration());
}

mappers::RegimentCostsMapper prepRegimentCosts()
{
	std::stringstream input;
	input << "infantry = 2\n";
	input << "cavalry = 2\n";
	input << "heavy_ship = 2\n";
	input << "light_ship = 2\n";
	input << "galley = 2\n";
	return mappers::RegimentCostsMapper(input);
}

// Both provinces belong to CRO and have plenty of soldiers. Province 1 is coastal.
std::map<int, std::shared_ptr<V2::Province>> prepProvinces()
{
	std::stringstream emptyInput;
	const mappers::ClimateMapper climateMapper(emptyInput);
	const mappers::TerrainDataMapper terrainDataMapper(emptyInput);
	std::stringstream nameInput;
	nameInput << "PROV1;Rijeka;x\n";
	nameInput << "PROV2;Zagreb;x\n";
	const V2::ProvinceNameParser provinceNameParser(nameInput);
	std::stringstream navalBaseInput;
	navalBaseInput << "1 = { building_position = { naval_base = yes } }\n";
	const mappers::NavalBaseMapper navalBaseMapper(navalBaseInput);

	V2::Country owner;
	for (const auto& filename: {"1 - Rijeka.txt", "2 - Zagreb.txt"})
	{
		const auto province = std::make_shared<V2::Province>(filename, climateMapper, terrainDataMapper, provinceNameParser, navalBaseMapper);
		province->setOwner("CRO");
		province->addVanillaPop(std::make_shared<V2::Pop>("soldiers", 50000, "croat", "catholic"));
		owner.addProvince(province);
	}
	std::stringstream provinceMapperInput;
	provinceMapperInput << "0.0.0.0 = { }\n";
	std::stringstream popShapingInput;
	theConfiguration.setVN(); // VN keeps vanilla pops in provinces outside of its map.
	owner.setupPops(1,
		 V2::CIV_ALGORITHM::newer,
		 mappers::ProvinceMapper(provinceMapperInput, emptyInput, Configuration()),
		 mappers::CustomPopShaping(popShapingInput));
	theConfiguration = Configuration();
	return owner.getProvinces();
}

EU4::EU4Army prepEU4Army(const std::string& type, const std::string& details)
{
	mappers::UnitTypeMapper unitTypeMapper;
	for (const auto& unitType: {"infantry", "cavalry", "heavy_ship", "light_ship", "galley"})
	{
		std::stringstream unitInput;
		unitInput << "type = " << unitType << "\nmaneuver = 1\n";
		unitTypeMapper.loadUnitType(std::string("eu4_") + unitType, unitInput);
	}
	std::stringstream input;
	input << details;
	EU4::EU4Army army(input, type);
	army.resolveRegimentTypes(unitTypeMapper);
	return army;
}

V2::Army prepArmy(const EU4::EU4Army& eu4Army,
	 const std::map<int, std::shared_ptr<V2::Province>>& provinces,
	 const std::string& tag = "CRO",
	 const bool civilized = true)
{
	std::stringstream portInput;
	std::map<V2::REGIMENTTYPE, int> unitNameCount;
	return {eu4Army,
		 tag,
		 civilized,
		 prepRegimentCosts(),
		 provinces,
		 prepProvinceMapper(),
		 mappers::PortProvinces(portInput),
		 nullptr,
		 unitNameCount,
		 "Croatian"};
}
} // namespace

TEST(V2World_ArmyTests, regimentsAreBuiltAccordingToEU4Strength)
{
	const auto eu4Army = prepEU4Army("army",
		 "name = \"Zrinski\" location = 2\n"
		 "regiment = { home = 2 type = eu4_infantry }\n"
		 "regiment = { home = 2 type = eu4_infantry }\n"
		 "regiment = { home = 2 type = eu4_infantry }\n"
		 "regiment = { home = 2 type = eu4_cavalry }\n");

	const auto army = prepArmy(eu4Army, prepProvinces());

	ASSERT_TRUE(army.success());
	ASSERT_TRUE(army.hasRegimentsOfType(V2::REGIMENTTYPE::infantry));
	ASSERT_FALSE(army.hasRegimentsOfType(V2::REGIMENTTYPE::cavalry));
	ASSERT_EQ(0.5, army.getRegimentRemainder(V2::REGIMENTTYPE::infantry));
	ASSERT_EQ(0.5, army.getRegimentRemainder(V2::REGIMENTTYPE::cavalry));
	ASSERT_EQ(0, army.getRegimentRemainder(V2::REGIMENTTYPE::artillery));
}

TEST(V2World_ArmyTests, armyIsOutput)
{
	const auto eu4Army = prepEU4Army("army",
		 "name = \"Zrinski\" location = 1\n"
		 "regiment = { home = 2 type = eu4_infantry }\n"
		 "regiment = { home = 2 type = eu4_infantry }\n");
	const auto army = prepArmy(eu4Army, prepProvinces());

	std::stringstream output;
	output << army;

	std::stringstream expected;
	expected << "army = {\n";
	expected << "\tname=\"Zrinski\"\n";
	expected << "\tlocation=1\n";
	expected << "\tregiment = {\n";
	expected << "\t\tname=\"1st Zagreb Infantry\"\n";
	expected << "\t\ttype=infantry\n";
	expected << "\t\thome=2\n";
	expected << "\t}\n";
	expected << "}\n";
	expected << "\n";
	ASSERT_EQ(expected.str(), output.str());
}

TEST(V2World_ArmyTests, armyWithoutRegimentsIsNotOutput)
{
	const auto army = prepArmy(prepEU4Army("army", "name = \"Zrinski\" location = 1\n"), prepProvinces());

	std::stringstream output;
	output << army;

	ASSERT_TRUE(output.str().empty());
}

TEST(V2World_ArmyTests, uncivilizedNationsRaiseIrregulars)
{
	const auto eu4Army = prepEU4Army("army",
		 "location = 2\n"
		 "regiment = { home = 2 type = eu4_infantry }\n"
		 "regiment = { home = 2 type = eu4_infantry }\n");

	const auto army = prepArmy(eu4Army, prepProvinces(), "CRO", false);

	ASSERT_TRUE(army.hasRegimentsOfType(V2::REGIMENTTYPE::irregular));
	ASSERT_FALSE(army.hasRegimentsOfType(V2::REGIMENTTYPE::infantry));
}

TEST(V2World_ArmyTests, regimentsFromLostHomesMoveToOwnedProvinces)
{
	const auto provinces = prepProvinces();
	provinces.at(2)->setOwner("SER");
	const auto eu4Army = prepEU4Army("army",
		 "location = 2\n"
		 "regiment = { home = 2 type = eu4_infantry }\n"
		 "regiment = { home = 2 type = eu4_infantry }\n");

	const auto army = prepArmy(eu4Army, provinces);
	std::stringstream output;
	output << army;

	ASSERT_NE(std::string::npos, output.str().find("home=1\n"));
}

TEST(V2World_ArmyTests, nationWithoutProvincesCannotBuildRegiments)
{
	const auto eu4Army = prepEU4Army("army",
		 "location = 2\n"
		 "regiment = { home = 2 type = eu4_infantry }\n"
		 "regiment = { home = 2 type = eu4_infantry }\n");

	const auto army = prepArmy(eu4Army, prepProvinces(), "BOS");

	ASSERT_FALSE(army.hasRegimentsOfType(V2::REGIMENTTYPE::infantry));
	ASSERT_EQ(1, army.getRegimentRemainder(V2::REGIMENTTYPE::infantry));
}

TEST(V2World_ArmyTests, armyAtUnmappedLocationIsDissolvedIntoRemainders)
{
	const auto eu4Army = prepEU4Army("army",
		 "location = 777\n"
		 "regiment = { home = 2 type = eu4_infantry }\n"
		 "regiment = { home = 2 type = eu4_infantry }\n"
		 "regiment = { home = 2 type = eu4_infantry }\n");

	const auto army = prepArmy(eu4Army, prepProvinces());

	ASSERT_FALSE(army.success());
	ASSERT_EQ(1.5, army.getRegimentRemainder(V2::REGIMENTTYPE::infantry));
}

TEST(V2World_ArmyTests, navyCanBeDockedOnlyInCoastalProvinces)
{
	const std::string ships = "ship = { home = 1 type = eu4_heavy_ship }\nship = { home = 1 type = eu4_heavy_ship }\n";

	const auto dockedNavy = prepArmy(prepEU4Army("navy", "location = 1\n" + ships), prepProvinces());
	const auto strandedNavy = prepArmy(prepEU4Army("navy", "location = 2\n" + ships), prepProvinces());
	const auto navyAtSea = prepArmy(prepEU4Army("navy", "location = 9\n" + ships), prepProvinces());

	ASSERT_TRUE(dockedNavy.success());
	ASSERT_FALSE(strandedNavy.success());
	ASSERT_EQ(1, strandedNavy.getRegimentRemainder(V2::REGIMENTTYPE::manowar));
	ASSERT_TRUE(navyAtSea.success());
}

TEST(V2World_ArmyTests, shipsWithoutCoastalHomeGetNationalName)
{
	const auto eu4Navy = prepEU4Army("navy",
		 "name = \"Fleet\" location = 9\n"
		 "ship = { home = 2 type = eu4_heavy_ship }\n"
		 "ship = { home = 2 type = eu4_heavy_ship }\n");
	const auto navy = prepArmy(eu4Navy, prepProvinces());

	std::stringstream output;
	output << navy;

	std::stringstream expected;
	expected << "navy = {\n";
	expected << "\tname=\"Fleet\"\n";
	expected << "\tlocation=3000\n";
	expected << "\tship = {\n";
	expected << "\t\tname=\"1st Croatian Man'o'war\"\n";
	expected << "\t\ttype=manowar\n";
	expected << "\t}\n";
	expected << "}\n";
	expected << "\n";
	ASSERT_EQ(expected.str(), output.str());
}

TEST(V2World_ArmyTests, portProvincesAreCoastalAndNotDenied)
{
	std::stringstream emptyInput;
	std::stringstream denyInput;
	denyInput << "denylist = { 1 }\n";

	ASSERT_THAT(V2::Army::getPortProvinces({1, 2, 777}, prepProvinces(), mappers::PortProvinces(emptyInput)), ElementsAre(1));
	ASSERT_TRUE(V2::Army::getPortProvinces({1, 2, 777}, prepProvinces(), mappers::PortProvinces(denyInput)).empty());
}

TEST(V2World_ArmyTests, galleysAndLightShipsAreBothConvertedToFrigates)
{
	const auto eu4Navy = prepEU4Army("navy",
		 "location = 1\n"
		 "ship = { home = 1 type = eu4_light_ship }\n"
		 "ship = { home = 1 type = eu4_light_ship }\n"
		 "ship = { home = 1 type = eu4_light_ship }\n"
		 "ship = { home = 1 type = eu4_galley }\n"
		 "ship = { home = 1 type = eu4_galley }\n");
	const auto navy = prepArmy(eu4Navy, prepProvinces());

	std::stringstream output;
	output << navy;

	ASSERT_NE(std::string::npos, output.str().find("2nd Rijeka Frigate"));
	ASSERT_EQ(std::string::npos, output.str().find("3rd Rijeka Frigate"));
	ASSERT_EQ(0.5, navy.getRegimentRemainder(V2::REGIMENTTYPE::frigate));
}
