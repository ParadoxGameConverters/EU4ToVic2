#include "Province/ProvinceNameParser.h"
#include "gtest/gtest.h"
#include <sstream>

TEST(V2World_ProvinceNameParserTests, provinceNamesAreRead)
{
	std::stringstream input;
	input << "PROV1;Sitka;Sitka;Sitka;;x\n";
	input << "PROV623;Zagreb;Zagreb;Agram;;x\n";
	const V2::ProvinceNameParser parser(input);

	ASSERT_EQ("Sitka", *parser.getProvinceName(1));
	ASSERT_EQ("Zagreb", *parser.getProvinceName(623));
	ASSERT_FALSE(parser.getProvinceName(2));
}

TEST(V2World_ProvinceNameParserTests, otherKeysAreIgnored)
{
	std::stringstream input;
	input << "\n";
	input << "PROV\n";
	input << "PROVINCE1;Not a province name;x\n";
	input << "CRO;Croatia;x\n";
	const V2::ProvinceNameParser parser(input);

	ASSERT_FALSE(parser.getProvinceName(1));
}

TEST(V2World_ProvinceNameParserTests, firstNameWins)
{
	std::stringstream input;
	input << "PROV623;Zagreb;x\n";
	input << "PROV623;Agram;x\n";
	const V2::ProvinceNameParser parser(input);

	ASSERT_EQ("Zagreb", *parser.getProvinceName(623));
}
