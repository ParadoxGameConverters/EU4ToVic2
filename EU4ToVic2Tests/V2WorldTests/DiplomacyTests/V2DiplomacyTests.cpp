#include "Configuration.h"
#include "Country/Countries.h"
#include "Country/Country.h"
#include "CultureGroups/CultureGroupsManager.h"
#include "Diplomacy/Diplomacy.h"
#include "PartyNames/PartyNameMapper.h"
#include "PartyTypes/PartyTypeMapper.h"
#include "gtest/gtest.h"

namespace
{
V2::Diplomacy prepDiplomacy()
{
	std::stringstream input;
	input << "colonies = { colony }\n";
	input << "onesiders = { guarantee }\n";
	input << "doublesiders = { alliance }\n";
	input << "tributaries = { tributary_state }\n";
	input << "vassals = { vassal colony }\n";
	return V2::Diplomacy(mappers::AgreementMapper(input));
}

// CRO, SER and TUR have a province each, DED has none.
std::map<std::string, std::shared_ptr<V2::Country>> prepCountries()
{
	std::stringstream emptyInput;
	const mappers::PartyNameMapper partyNameMapper(emptyInput);
	const mappers::PartyTypeMapper partyTypeMapper(emptyInput);
	const auto province = std::make_shared<V2::Province>("1 - Province.txt",
		 mappers::ClimateMapper(emptyInput),
		 mappers::TerrainDataMapper(emptyInput),
		 V2::ProvinceNameParser(emptyInput),
		 mappers::NavalBaseMapper(emptyInput));

	std::map<std::string, std::shared_ptr<V2::Country>> countries;
	for (const auto& tag: {"CRO", "SER", "TUR", "DED"})
		countries.emplace(tag, std::make_shared<V2::Country>(tag, "", partyNameMapper, partyTypeMapper));
	countries.at("CRO")->addProvince(province);
	countries.at("SER")->addProvince(province);
	countries.at("TUR")->addProvince(province);
	return countries;
}

void convertDiplomacy(std::map<std::string, std::shared_ptr<V2::Country>>& countries,
	 const std::string& type,
	 const std::string& origin,
	 const std::string& target)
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
	std::stringstream provinceInput;
	provinceInput << "0.0.0.0 = { }\n";
	std::stringstream colonialInput;
	const mappers::ProvinceMapper provinceMapper(provinceInput, colonialInput, Configuration());
	countryMappings.createMappings(std::make_shared<mappers::CultureGroupsManager>(cultureGroupsInput), eu4Countries.getTheCountries(), provinceMapper);

	std::stringstream agreementInput;
	agreementInput << "first = " << origin << " second = " << target << " start_date = 1700.1.1\n";
	EU4::EU4Agreement agreement(agreementInput);
	agreement.setAgreementType(type);
	prepDiplomacy().convertDiplomacy({agreement}, countryMappings, countries);
}
} // namespace

TEST(V2World_DiplomacyTests, allianceImprovesRelationsOfBothSides)
{
	auto countries = prepCountries();

	convertDiplomacy(countries, "alliance", "CRO", "SER");

	ASSERT_EQ(3, countries.at("CRO")->getRelation("SER").getLevel());
	ASSERT_EQ(50, countries.at("CRO")->getRelation("SER").getRelations());
	ASSERT_EQ(3, countries.at("SER")->getRelation("CRO").getLevel());
	ASSERT_EQ(50, countries.at("SER")->getRelation("CRO").getRelations());
}

TEST(V2World_DiplomacyTests, guaranteeImprovesRelationsOfGuarantorOnly)
{
	auto countries = prepCountries();

	convertDiplomacy(countries, "guarantee", "CRO", "SER");

	ASSERT_EQ(3, countries.at("CRO")->getRelation("SER").getLevel());
	ASSERT_EQ(50, countries.at("CRO")->getRelation("SER").getRelations());
	ASSERT_EQ(2, countries.at("SER")->getRelation("CRO").getLevel());
	ASSERT_EQ(0, countries.at("SER")->getRelation("CRO").getRelations());
}

TEST(V2World_DiplomacyTests, tributariesAreSphered)
{
	auto countries = prepCountries();

	convertDiplomacy(countries, "tributary_state", "TUR", "SER");

	ASSERT_EQ(5, countries.at("TUR")->getRelation("SER").getLevel());
	ASSERT_EQ(75, countries.at("TUR")->getRelation("SER").getRelations());
	ASSERT_EQ(26, countries.at("TUR")->getRelation("SER").getInfluence()); // 20, and a quarter of relations over 50.
	ASSERT_EQ(2, countries.at("SER")->getRelation("TUR").getLevel());
}

TEST(V2World_DiplomacyTests, agreementsWithDeadNationsAreSkipped)
{
	auto countries = prepCountries();

	convertDiplomacy(countries, "alliance", "CRO", "DED");

	ASSERT_TRUE(countries.at("CRO")->getRelations().empty());
	ASSERT_TRUE(countries.at("DED")->getRelations().empty());
}

TEST(V2World_DiplomacyTests, agreementsWithUnmappedNationsAreSkipped)
{
	auto countries = prepCountries();

	convertDiplomacy(countries, "alliance", "CRO", "XXX");

	ASSERT_TRUE(countries.at("CRO")->getRelations().empty());
}

TEST(V2World_DiplomacyTests, unknownAgreementsDoNotAffectRelations)
{
	auto countries = prepCountries();

	convertDiplomacy(countries, "nonsense", "CRO", "SER");

	ASSERT_EQ(2, countries.at("CRO")->getRelation("SER").getLevel());
	ASSERT_EQ(0, countries.at("CRO")->getRelation("SER").getRelations());
}
