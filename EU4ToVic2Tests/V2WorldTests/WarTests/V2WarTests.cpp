#include "Configuration.h"
#include "Country/Countries.h"
#include "CultureGroups/CultureGroupsManager.h"
#include "War/War.h"
#include "gtest/gtest.h"

namespace
{
mappers::ProvinceMapper prepProvinceMapper()
{
	std::stringstream input;
	input << "0.0.0.0 = { link = { eu4 = 13 v2 = 623 } }\n";
	std::stringstream colonialInput;
	return mappers::ProvinceMapper(input, colonialInput, Configuration());
}

mappers::WarGoalMapper prepWarGoalMapper()
{
	std::stringstream input;
	input << "conquest = { take_province }\n";
	return mappers::WarGoalMapper(input);
}

// EU4 tags CRO, SER, TUR and DED are mapped, but DED has no provinces.
bool loadWar(V2::War& war, const std::string& eu4WarInput)
{
	std::stringstream titleInput;
	std::stringstream regionsInput;
	std::stringstream colonialTagInput;
	std::stringstream mappingInput;
	mappingInput << "link = { eu4 = CRO v2 = CRO } link = { eu4 = SER v2 = SER } link = { eu4 = TUR v2 = TUR } link = { eu4 = DED v2 = DED }\n";
	mappers::CountryMappings countryMappings(mappingInput, titleInput, regionsInput, colonialTagInput);
	std::stringstream ideaInput;
	std::stringstream eu4CountriesInput;
	eu4CountriesInput << "CRO = { } SER = { } TUR = { } DED = { }\n";
	const EU4::Countries eu4Countries(GameVersion("1.37"), eu4CountriesInput, mappers::IdeaEffectMapper(ideaInput));
	std::stringstream cultureGroupsInput;
	countryMappings.createMappings(std::make_shared<mappers::CultureGroupsManager>(cultureGroupsInput), eu4Countries.getTheCountries(), prepProvinceMapper());

	std::stringstream emptyInput;
	const auto province = std::make_shared<V2::Province>("1 - Province.txt",
		 mappers::ClimateMapper(emptyInput),
		 mappers::TerrainDataMapper(emptyInput),
		 V2::ProvinceNameParser(emptyInput),
		 mappers::NavalBaseMapper(emptyInput));
	std::map<std::string, std::shared_ptr<V2::Country>> countries;
	for (const auto& tag: {"CRO", "SER", "TUR"})
	{
		countries.emplace(tag, std::make_shared<V2::Country>());
		countries.at(tag)->addProvince(province);
	}
	countries.emplace("DED", std::make_shared<V2::Country>());

	std::stringstream input;
	input << eu4WarInput;
	return war.loadWar(EU4::War(input), prepWarGoalMapper(), prepProvinceMapper(), countryMappings, countries);
}
} // namespace

TEST(V2World_WarTests, warIsConvertedAndOutput)
{
	V2::War war;

	ASSERT_TRUE(loadWar(war,
		 "name = \"Long War\" history = { 1593.1.1 = { } } attackers = { TUR } defenders = { CRO SER }\n"
		 "take_capital = { type = take_province province = 13 tag = CRO }\n"));

	std::stringstream output;
	output << war;
	std::stringstream expected;
	expected << "name = \"Long War\"\n";
	expected << "\n";
	expected << "1593.1.1 = {\n";
	expected << "\tadd_attacker = TUR\n";
	expected << "\tadd_defender = CRO\n";
	expected << "\tadd_defender = SER\n";
	expected << "\n";
	expected << "\twar_goal = {\n";
	expected << "\t\tcasus_belli = conquest\n";
	expected << "\t\tactor = TUR\n";
	expected << "\t\treceiver = CRO\n";
	expected << "\t\tcountry = CRO\n";
	expected << "\t\tstate_province_id = 623\n";
	expected << "\t}\n";
	expected << "}\n";
	ASSERT_EQ(expected.str(), output.str());
	ASSERT_EQ("TUR_vs_CRO_ImportedWar_take_capital.txt", war.generateFileName());
}

TEST(V2World_WarTests, deadAndUnknownNationsDoNotFight)
{
	V2::War war;

	ASSERT_TRUE(loadWar(war, "attackers = { DED XXX TUR } defenders = { CRO DED } take_capital = { type = take_province tag = DED }\n"));

	ASSERT_EQ("TUR_vs_CRO_ImportedWar_take_capital.txt", war.generateFileName());
	std::stringstream output;
	output << war;
	ASSERT_EQ(std::string::npos, output.str().find("DED"));
}

TEST(V2World_WarTests, warWithoutOneSideIsNotConverted)
{
	V2::War war;

	ASSERT_FALSE(loadWar(war, "attackers = { TUR } defenders = { DED } take_capital = { type = take_province }\n"));
}

TEST(V2World_WarTests, warWithUnknownGoalIsNotConverted)
{
	V2::War war;

	ASSERT_FALSE(loadWar(war, "attackers = { TUR } defenders = { CRO } take_capital = { type = nonsense }\n"));
}

TEST(V2World_WarTests, unmappedTargetProvinceIsNotOutput)
{
	V2::War war;

	ASSERT_TRUE(loadWar(war, "attackers = { TUR } defenders = { CRO } take_capital = { type = take_province province = 777 }\n"));

	std::stringstream output;
	output << war;
	ASSERT_EQ(std::string::npos, output.str().find("state_province_id"));
}
