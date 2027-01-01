#include "Localisation/Localisation.h"
#include "gtest/gtest.h"

TEST(V2World_LocalisationTests, textIsConvertedToCodepageOfTheLanguage)
{
	ASSERT_EQ("\x8Aibenik", V2::Localisation::convert("\xC5\xA0ibenik", 0)); // English, Windows-1252
	ASSERT_EQ(
		 "\xC8"
		 "akovec",
		 V2::Localisation::convert("\xC4\x8C"
											"akovec",
			  7));																																				  // Czech, Windows-1250
	ASSERT_EQ("\xC7\xE0\xE3\xF0\xE5\xE1", V2::Localisation::convert("\xD0\x97\xD0\xB0\xD0\xB3\xD1\x80\xD0\xB5\xD0\xB1", 11)); // Russian, Windows-1251
}

TEST(V2World_LocalisationTests, unknownLanguageConvertsToNothing)
{
	ASSERT_TRUE(V2::Localisation::convert("Zagreb", 13).empty());
	ASSERT_TRUE(V2::Localisation::convert("Zagreb", -1).empty());
}

TEST(V2World_LocalisationTests, accentsAreStrippedFromWin1252Text)
{
	ASSERT_EQ("Munchen", V2::Localisation::stripAccents("M\xFCnchen"));
	ASSERT_EQ("Espana",
		 V2::Localisation::stripAccents("Espa\xF1"
												  "a"));
	ASSERT_EQ("Zagreb", V2::Localisation::stripAccents("Zagreb"));
}

TEST(V2World_LocalisationTests, namesAreReadFromEU4Country)
{
	EU4::Country eu4Country;
	eu4Country.setLocalizationName("english", "Croatia");
	eu4Country.setLocalizationName("french", "Croatie");
	eu4Country.setLocalizationAdjective("english", "Croatian");

	V2::Localisation localisation;
	localisation.setTag("CRO");
	localisation.readFromCountry(eu4Country);

	ASSERT_EQ("Croatia", localisation.getLocalName());
	ASSERT_EQ("Croatian", localisation.getLocalAdjective());

	std::stringstream output;
	output << localisation;
	ASSERT_TRUE(output.str().starts_with("CRO;Croatia;Croatie;"));
	ASSERT_NE(std::string::npos, output.str().find("\nCRO_ADJ;Croatian;"));
}

TEST(V2World_LocalisationTests, emptyLocalisationHasNoNames)
{
	const V2::Localisation localisation;

	ASSERT_TRUE(localisation.getLocalName().empty());
	ASSERT_TRUE(localisation.getLocalAdjective().empty());
}

TEST(V2World_LocalisationTests, partiesAreOutputInTheirLanguages)
{
	V2::Localisation localisation;
	localisation.setPartyKey(0, "CRO_liberal");
	localisation.setPartyName(0, "english", "Liberals");
	localisation.setPartyName(0, "german", "Liberale");
	localisation.setPartyName(0, "klingon", "Hab SoSlI");

	std::stringstream output;
	output << localisation;

	ASSERT_NE(std::string::npos, output.str().find("\nCRO_liberal;Liberals;;Liberale;;;;;;;;;;;x\n"));
}
