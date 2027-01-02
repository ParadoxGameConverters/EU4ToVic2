#include "Provinces/EU4Province.h"
#include "gtest/gtest.h"

TEST(EU4World_Province_EU4ProvinceTests, numberProperlyInterpreted)
{
	std::stringstream input;
	const EU4::Province theProvince("-42", input);

	ASSERT_EQ(42, theProvince.getNum());
}

TEST(EU4World_ProvinceTests, primitivesDefaultToDefaults)
{
	std::stringstream input;
	const EU4::Province theProvince("-1", input);

	ASSERT_TRUE(theProvince.getName().empty());
	ASSERT_TRUE(theProvince.getOwnerString().empty());
	ASSERT_TRUE(theProvince.getControllerString().empty());
	ASSERT_TRUE(theProvince.getCores().empty());
	ASSERT_FALSE(theProvince.inHre());
	ASSERT_FALSE(theProvince.isColony());
	ASSERT_TRUE(theProvince.getPopRatios().empty());
	ASSERT_FALSE(theProvince.getFirstOwnedDate());
	ASSERT_FALSE(theProvince.isTerritorialCore());
	ASSERT_FALSE(theProvince.isCity());
	ASSERT_EQ(0.0, theProvince.getBaseTax());
	ASSERT_EQ(0.0, theProvince.getBaseProduction());
	ASSERT_EQ(0.0, theProvince.getBaseManpower());
}

TEST(EU4World_ProvinceTests, primitivesCanBeSet)
{
	std::stringstream input;
	input << "name = theName\n";
	input << "owner = TAG\n";
	input << "controller = TAG2\n";
	input << "colonysize = 800.000\n";
	input << "territorial_core = irrelevant\n";
	input << "is_city = yes\n";
	input << "base_tax = 3\n";
	input << "base_production = 4\n";
	input << "base_manpower = 5\n";
	input << "trade_goods = bananas\n";
	const EU4::Province theProvince("-1", input);

	ASSERT_EQ("theName", theProvince.getName());
	ASSERT_EQ("TAG", theProvince.getOwnerString());
	ASSERT_EQ("TAG2", theProvince.getControllerString());
	ASSERT_TRUE(theProvince.isColony());
	ASSERT_TRUE(theProvince.isTerritorialCore());
	ASSERT_TRUE(theProvince.isCity());
	ASSERT_EQ(3.0, theProvince.getBaseTax());
	ASSERT_EQ(4.0, theProvince.getBaseProduction());
	ASSERT_EQ(5.0, theProvince.getBaseManpower());
}

TEST(EU4World_ProvinceTests, coresCanBeSetWithNewStyle)
{
	std::stringstream input;
	input << "cores={\n";
	input << "\t\"TAG\"\n";
	input << "}\n";
	const EU4::Province theProvince("-1", input);

	ASSERT_TRUE(theProvince.getCores().count("TAG"));
}

TEST(EU4World_ProvinceTests, coresCanBeSetWithOldStyle)
{
	std::stringstream input;
	input << "core=\"TAG\"\n";
	const EU4::Province theProvince("-1", input);

	ASSERT_TRUE(theProvince.getCores().count("TAG"));
}

TEST(EU4World_ProvinceTests, coresCanBeAdded)
{
	std::stringstream input;
	EU4::Province theProvince("-1", input);
	theProvince.addCore("TAG");

	ASSERT_TRUE(theProvince.getCores().count("TAG"));
}

TEST(EU4World_ProvinceTests, coresCanBeRemoved)
{
	std::stringstream input;
	input << "core=\"TAG\"\n";
	EU4::Province theProvince("-1", input);
	theProvince.removeCore("TAG");

	ASSERT_FALSE(theProvince.getCores().count("TAG"));
}

TEST(EU4World_ProvinceTests, inHreCanRemainNegative)
{
	std::stringstream input;
	input << "hre=no\n";
	const EU4::Province theProvince("-1", input);

	ASSERT_FALSE(theProvince.inHre());
}

TEST(EU4World_ProvinceTests, inHreCanBeTrue)
{
	std::stringstream input;
	input << "hre=yes\n";
	const EU4::Province theProvince("-1", input);

	ASSERT_TRUE(theProvince.inHre());
}

TEST(EU4World_ProvinceTests, wasColonizedDefaultsToFalse)
{
	std::stringstream input;
	const EU4::Province theProvince("-1", input);

	ASSERT_FALSE(theProvince.wasColonized());
}

TEST(EU4World_ProvinceTests, wasColonizedTrueIfHasOriginalColoniser)
{
	std::stringstream input;
	input << "original_coloniser=\"TAG\"\n";
	const EU4::Province theProvince("-1", input);

	ASSERT_TRUE(theProvince.wasColonized());
}

TEST(EU4World_ProvinceTests, wasColonizedFalseIfOwnedAtStart)
{
	std::stringstream input;
	input << "owner=\"TAG\"\n";
	const EU4::Province theProvince("-1", input);

	ASSERT_FALSE(theProvince.wasColonized());
}

TEST(EU4World_ProvinceTests, wasColonizedFalseIfHasOriginalCulture)
{
	std::stringstream input;
	input << "culture=theCulture\n";
	input << "history={\n";
	input << "\t1600.1.1={\n";
	input << "\t\towner=\"TAG\"\n";
	input << "\t}\n";
	input << "}\n";
	const EU4::Province theProvince("-1", input);

	ASSERT_FALSE(theProvince.wasColonized());
}

TEST(EU4World_ProvinceTests, wasColonizedTrueIfCultureInHistoryChanged)
{
	std::stringstream input;
	input << "history={\n";
	input << "culture=theCulture\n";
	input << "\t1600.1.1={\n";
	input << "\t\towner=\"TAG\"\n";
	input << "\t\tculture=newCulture\n";
	input << "\t}\n";
	input << "}\n";
	const EU4::Province theProvince("-1", input);

	ASSERT_TRUE(theProvince.wasColonized());
}

TEST(EU4World_ProvinceTests, getFirstOwnedDateCanDetectOwnershipAtStartDate)
{
	std::stringstream input;
	input << "history={\n";
	input << "\towner=\"TAG\"\n";
	input << "}\n";
	const EU4::Province theProvince("-1", input);

	ASSERT_EQ(date("1000.1.1"), *theProvince.getFirstOwnedDate());
}

TEST(EU4World_ProvinceTests, getFirstOwnedDateCanDetectLaterOwnership)
{
	std::stringstream input;
	input << "history={\n";
	input << "\t1600.1.1={\n";
	input << "\t\towner=\"TAG\"\n";
	input << "\t}\n";
	input << "}\n";
	const EU4::Province theProvince("-1", input);

	ASSERT_EQ(date("1600.1.1"), theProvince.getFirstOwnedDate());
}

TEST(EU4World_ProvinceTests, hasBuildingDefaultsToFalse)
{
	std::stringstream input;
	const EU4::Province theProvince("-1", input);

	ASSERT_FALSE(theProvince.hasBuilding("theBuilding"));
}

TEST(EU4World_ProvinceTests, hasBuildingCanBeTrue)
{
	std::stringstream input;
	input << "buildings={\n";
	input << "\ttheBuilding=yes\n";
	input << "}\n";
	const EU4::Province theProvince("-1", input);

	ASSERT_TRUE(theProvince.hasBuilding("theBuilding"));
}

TEST(EU4World_ProvinceTests, hasGreatProjectDefaultsToFalse)
{
	std::stringstream input;
	const EU4::Province theProvince("-1", input);

	ASSERT_FALSE(theProvince.hasGreatProject("test_canal"));
}

TEST(EU4World_ProvinceTests, hasGreatProjectFindsProjects)
{
	std::stringstream input;
	input << "great_projects={\n";
	input << "\t\"test_canal\"\n";
	input << "}\n";
	const EU4::Province theProvince("-1", input);

	ASSERT_TRUE(theProvince.hasGreatProject("test_canal"));
}

TEST(EU4World_ProvinceTests, firstOwnedDateDefaultsToNullopt)
{
	std::stringstream input;
	const EU4::Province theProvince("-1", input);

	ASSERT_FALSE(theProvince.getFirstOwnedDate());
}

TEST(EU4World_ProvinceTests, firstOwnedDateDefaultsTo1000dot1dot1IfOwned)
{
	std::stringstream input;
	input << "history = { owner = TAG }";
	const EU4::Province theProvince("-1", input);

	ASSERT_EQ(date("1000.1.1"), *theProvince.getFirstOwnedDate());
}

TEST(EU4World_ProvinceTests, firstOwnedDateCanBeSet)
{
	std::stringstream input;
	input << "history = { 1600.1.1 = { owner = TAG } }";
	const EU4::Province theProvince("-1", input);

	ASSERT_EQ(date("1600.1.1"), *theProvince.getFirstOwnedDate());
}

TEST(EU4World_ProvinceTests, areaCanBeAssigned)
{
	std::stringstream input;
	EU4::Province theProvince("-1", input);

	ASSERT_TRUE(theProvince.getArea().empty());

	theProvince.setArea("theArea");

	ASSERT_EQ("theArea", theProvince.getArea());
}

TEST(EU4World_ProvinceTests, hasOriginalCultureForwardedFromProvinceHistory)
{
	std::stringstream input;
	input << "history = {\n";
	input << "\tculture=theCulture\n";
	input << "\t1600.1.1={\n";
	input << "\t\tculture=newCulture\n";
	input << "\t}\n";
	input << "}\n";
	const EU4::Province theProvince("-1", input);

	ASSERT_EQ("theCulture", theProvince.getOriginalCulture());
}

TEST(EU4World_ProvinceTests, popRatiosAreBuiltWithAssimilationFactorOfTheSuperRegion)
{
	std::stringstream areasInput;
	areasInput << "test_area = { 1 }\nother_area = { 2 }\n";
	const EU4::Areas areas(areasInput);
	std::stringstream superRegionsInput;
	superRegionsInput << "slow_superregion = { test_region }\nfast_superregion = { other_region }\n";
	const EU4::SuperRegions superRegions(superRegionsInput);
	std::stringstream regionsInput;
	regionsInput << "test_region = { areas = { test_area } }\nother_region = { areas = { other_area } }\n";
	const EU4::Regions regions(superRegions, areas, regionsInput);
	std::stringstream superGroupInput;
	superGroupInput << "world = { slow_superregion = { assimilation = 0 } fast_superregion = { assimilation = 5 } }\n";
	const mappers::SuperGroupMapper superGroupMapper(superGroupInput);
	std::stringstream slowInput;
	slowInput << "history = { culture=theCulture religion=theReligion 1600.1.1={ culture=newCulture } }\n";
	EU4::Province slowProvince("-1", slowInput);
	std::stringstream fastInput;
	fastInput << "history = { culture=theCulture religion=theReligion 1600.1.1={ culture=newCulture } }\n";
	EU4::Province fastProvince("-2", fastInput);

	slowProvince.buildPopRatio(superGroupMapper, regions);
	fastProvince.buildPopRatio(superGroupMapper, regions);

	ASSERT_EQ(2, slowProvince.getPopRatios().size());
	ASSERT_NEAR(1, slowProvince.getCulturePercent("theCulture"), 0.001); // No assimilation, original culture remains.
	ASSERT_NEAR(0, slowProvince.getCulturePercent("newCulture"), 0.001);
	ASSERT_EQ(2, fastProvince.getPopRatios().size());
	ASSERT_LT(fastProvince.getCulturePercent("theCulture"), 0.5);
	ASSERT_GT(fastProvince.getCulturePercent("newCulture"), 0.5);
}

TEST(EU4World_ProvinceTests, buildingsForwardedFromBuildings)
{
	std::stringstream input;
	input << "buildings = {\n";
	input << "\tBuilding1 = irrelevant\n";
	input << "\tBuilding2 = irrelevant\n";
	input << "}\n";
	const EU4::Province theProvince("-1", input);

	ASSERT_EQ(2, theProvince.getBuildings().size());
	ASSERT_TRUE(theProvince.getBuildings().count("Building1"));
	ASSERT_TRUE(theProvince.getBuildings().count("Building2"));

	ASSERT_TRUE(theProvince.hasBuilding("Building1"));
	ASSERT_TRUE(theProvince.hasBuilding("Building2"));
	ASSERT_FALSE(theProvince.hasBuilding("Building3"));
}

TEST(EU4World_ProvinceTests, culturePercentCanBeRetrieved)
{
	std::stringstream areasInput;
	const EU4::Areas areas(areasInput);
	const EU4::Regions regions(areas);
	const mappers::SuperGroupMapper superGroupMapper;
	std::stringstream input;
	input << "history = {\n";
	input << "\tculture=theCulture\n";
	input << "\treligion=theReligion\n";
	input << "}\n";
	EU4::Province theProvince("-1", input);

	theProvince.buildPopRatio(superGroupMapper, regions);

	ASSERT_NEAR(1, theProvince.getCulturePercent("theCulture"), 0.001);
	ASSERT_NEAR(0, theProvince.getCulturePercent("otherCulture"), 0.001);
}

TEST(EU4World_ProvinceTests, provinceWeightWithoutOwnerIsZero)
{
	std::stringstream input;
	input << "base_tax = 3\n";
	input << "base_production = 4\n";
	input << "base_manpower = 5\n";
	EU4::Province theProvince("-1", input);

	const mappers::Buildings buildings;

	theProvince.determineProvinceWeight(buildings);

	ASSERT_EQ(0.0, theProvince.getProvinceWeight());
}

TEST(EU4World_ProvinceTests, provinceWeightWithoutBuildingsIsCombinedDevelopment)
{
	std::stringstream input;
	input << "owner = TST\n";
	input << "base_tax = 3\n";
	input << "base_production = 4\n";
	input << "base_manpower = 5\n";
	EU4::Province theProvince("-1", input);

	const mappers::Buildings buildings;

	theProvince.determineProvinceWeight(buildings);

	ASSERT_NEAR(12, theProvince.getProvinceWeight(), 0.001);
}

TEST(EU4World_ProvinceTests, provinceWeightIncreasesByOnePercentOfBuildingsCost)
{
	std::stringstream input;
	input << "owner = TST\n";
	input << "base_tax = 3\n";
	input << "base_production = 4\n";
	input << "base_manpower = 5\n";
	input << "buildings = {\n";
	input << "\tshack = lovely\n";
	input << "\twatermill = nice\n";
	input << "}\n";
	EU4::Province theProvince("-1", input);

	std::stringstream buildingStream;
	buildingStream << "shack = { cost = 100 }\n";
	buildingStream << "watermill = { cost = 700 }\n"; // sums to 8 in total
	const mappers::Buildings buildings(buildingStream);

	theProvince.determineProvinceWeight(buildings);

	ASSERT_NEAR(20.0, theProvince.getProvinceWeight(), 0.001);
}

TEST(EU4World_ProvinceTests, investmentFactorForNoOwnerIsZero)
{
	std::stringstream input;
	input << "base_tax = 3\n";
	input << "base_production = 4\n";
	input << "base_manpower = 5\n";
	input << "history = {\n";
	input << "\tbase_tax = 1\n";
	input << "\tbase_production = 2\n";
	input << "\tbase_manpower = 1\n";
	input << "}\n";

	EU4::Province theProvince("-1", input);

	std::stringstream buildingStream;
	const mappers::Buildings buildings(buildingStream);

	theProvince.determineProvinceWeight(buildings);

	ASSERT_EQ(0.0, theProvince.getInvestmentFactor());
}

TEST(EU4World_ProvinceTests, investmentFactorWithoutBuildingsCanBeCalculated)
{
	std::stringstream input;
	input << "owner = TST\n";
	input << "base_tax = 1\n";
	input << "base_production = 12\n"; // increased by 10
	input << "base_manpower = 1\n";
	input << "history = {\n";
	input << "\tbase_tax = 1\n";
	input << "\tbase_production = 2\n";
	input << "\tbase_manpower = 1\n";
	input << "}\n";

	EU4::Province theProvince("-1", input);

	std::stringstream buildingStream;
	const mappers::Buildings buildings(buildingStream);

	// Increasing development by 10 gives us a factor of 0 (log10(10) - 1) * 10
	theProvince.determineProvinceWeight(buildings);

	ASSERT_EQ(0.0, theProvince.getInvestmentFactor());
}

TEST(EU4World_ProvinceTests, investmentFactorWithoutBuildingsCanBeCalculatedAbove10)
{
	std::stringstream input;
	input << "owner = TST\n";
	input << "base_tax = 1\n";
	input << "base_production = 102\n"; // increased by 100
	input << "base_manpower = 1\n";
	input << "history = {\n";
	input << "\tbase_tax = 1\n";
	input << "\tbase_production = 2\n";
	input << "\tbase_manpower = 1\n";
	input << "}\n";

	EU4::Province theProvince("-1", input);

	std::stringstream buildingStream;
	const mappers::Buildings buildings(buildingStream);

	// Increasing development by 100 gives us a factor of 10 (log10(100) - 1) * 10
	theProvince.determineProvinceWeight(buildings);

	ASSERT_NEAR(10.0, theProvince.getInvestmentFactor(), 0.001);
}

TEST(EU4World_ProvinceTests, investmentFactorUsesOnePercentOfManufactoryCostAsDev)
{
	std::stringstream input;
	input << "owner = TST\n";
	input << "base_tax = 1\n";
	input << "base_production = 97\n"; // increased by 95
	input << "base_manpower = 1\n";
	input << "history = {\n";
	input << "\tbase_tax = 1\n";
	input << "\tbase_production = 2\n";
	input << "\tbase_manpower = 1\n";
	input << "}\n";
	input << "buildings = { mills = yes }\n";
	EU4::Province theProvince("-1", input);

	std::stringstream buildingStream;
	buildingStream << "manufactory = { cost = 500 }\n";
	buildingStream << "mills = { manufactory = { grain } }\n"; // costs as much as the generic one, which is 5 in total
	const mappers::Buildings buildings(buildingStream);

	// Increasing development by 95 + 5 gives us a factor of 10 (log10(100) - 1) * 10
	theProvince.determineProvinceWeight(buildings);

	ASSERT_NEAR(100.0, theProvince.getInvestedWeight(), 0.001);
	ASSERT_NEAR(10.0, theProvince.getInvestmentFactor(), 0.001);
}

TEST(EU4World_ProvinceTests, onlyAddedDevelopmentAndManufactoriesCountAsInvestment)
{
	std::stringstream input;
	input << "owner = TST\n";
	input << "base_tax = 8\n"; // increased by 7
	input << "base_production = 2\n";
	input << "history = { base_tax = 1 base_production = 2 }\n";
	input << "buildings = { mills = yes cathedral = yes fort_18th = yes }\n";
	EU4::Province theProvince("-1", input);

	std::stringstream buildingStream;
	buildingStream << "mills = { cost = 500 manufactory = { grain } }\n";
	buildingStream << "cathedral = { cost = 300 }\n";
	buildingStream << "fort_18th = { cost = 800 }\n";
	const mappers::Buildings buildings(buildingStream);

	theProvince.determineProvinceWeight(buildings);

	ASSERT_NEAR(12.0, theProvince.getInvestedWeight(), 0.001); // 7 dev + 5 for mills
	ASSERT_NEAR(26.0, theProvince.getProvinceWeight(), 0.001); // 10 dev + 16 for everything built
}

TEST(EU4World_ProvinceTests, investedWeightWithoutOwnerIsZero)
{
	std::stringstream input;
	input << "base_tax = 10\n";
	input << "history = { base_tax = 3 }\n";
	EU4::Province theProvince("-1", input);

	std::stringstream buildingStream;
	theProvince.determineProvinceWeight(mappers::Buildings(buildingStream));

	ASSERT_EQ(0.0, theProvince.getInvestedWeight());
}

TEST(EU4World_ProvinceTests, investmentFactorDoesNotPlungeForTinyInvestments)
{
	std::stringstream input;
	input << "owner = TST\n";
	input << "base_tax = 3.001\n"; // increased by next to nothing
	input << "base_production = 2\n";
	input << "history = { base_tax = 3 base_production = 2 }\n";
	EU4::Province theProvince("-1", input);

	std::stringstream buildingStream;
	theProvince.determineProvinceWeight(mappers::Buildings(buildingStream));

	ASSERT_NEAR(-10.0, theProvince.getInvestmentFactor(), 0.001);
}

TEST(EU4World_ProvinceTests, investmentFactorIsNegativeBelow10Investment)
{
	std::stringstream input;
	input << "owner = TST\n";
	input << "base_tax = 1\n";
	input << "base_production = 3\n"; // increased by 1
	input << "base_manpower = 1\n";
	input << "history = {\n";
	input << "\tbase_tax = 1\n";
	input << "\tbase_production = 2\n";
	input << "\tbase_manpower = 1\n";
	input << "}\n";
	EU4::Province theProvince("-1", input);

	std::stringstream buildingStream;
	const mappers::Buildings buildings(buildingStream);

	// Increasing development by 1 gives us a factor of -10 (log10(1) - 1) * 10
	theProvince.determineProvinceWeight(buildings);

	ASSERT_NEAR(-10.0, theProvince.getInvestmentFactor(), 0.001);
}

TEST(EU4World_ProvinceTests, investmentFactorIsNegative10ForZeroInvestment)
{
	std::stringstream input;
	input << "owner = TST\n";
	input << "base_tax = 1\n";
	input << "base_production = 2\n";
	input << "base_manpower = 1\n";
	input << "history = {\n";
	input << "\tbase_tax = 1\n";
	input << "\tbase_production = 2\n";
	input << "\tbase_manpower = 1\n";
	input << "}\n";
	EU4::Province theProvince("-1", input);

	std::stringstream buildingStream;
	const mappers::Buildings buildings(buildingStream);

	theProvince.determineProvinceWeight(buildings);

	ASSERT_NEAR(-10.0, theProvince.getInvestmentFactor(), 0.001);
}

TEST(EU4World_ProvinceTests, investmentFactorScalesLinearlyForNegativeInvestment)
{
	std::stringstream input;
	input << "owner = TST\n";
	input << "base_tax = 1\n";
	input << "base_production = 2\n"; // Decreased by 10
	input << "base_manpower = 1\n";
	input << "history = {\n";
	input << "\tbase_tax = 1\n";
	input << "\tbase_production = 12\n";
	input << "\tbase_manpower = 1\n";
	input << "}\n";
	EU4::Province theProvince("-1", input);

	std::stringstream buildingStream;
	const mappers::Buildings buildings(buildingStream);

	// -10 - 0.1/dev
	theProvince.determineProvinceWeight(buildings);

	ASSERT_NEAR(-11.0, theProvince.getInvestmentFactor(), 0.001);
}
