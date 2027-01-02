#include "../EU4ToVic2/Source/Configuration.h"
#include "gtest/gtest.h"
#include <sstream>


bool fakeDoesFolderExist(const std::filesystem::path& folder)
{
	if (folder == "C:\\EU4PathWithoutExecutable")
	{
		return true;
	}
	else if (folder == "C:\\EU4PathWithoutDataFile")
	{
		return true;
	}
	else if (folder == "C:\\EU4Path")
	{
		return true;
	}
	else if (folder == "C:\\Vic2PathWithoutExecutable")
	{
		return true;
	}
	else if (folder == "C:\\Vic2Path")
	{
		return true;
	}
	else if (folder == "C:\\Vic2DocumentsPath")
	{
		return true;
	}
	else
	{
		return false;
	}
}


bool fakeDoesFileExist(const std::filesystem::path& file)
{
	if (file == "C:\\EU4PathWithoutDataFile/eu4.exe")
	{
		return true;
	}
	else if (file == "C:\\EU4Path/eu4.exe")
	{
		return true;
	}
	else if (file == "C:\\EU4Path/map/positions.txt")
	{
		return true;
	}
	else if (file == "C:\\Vic2Path/v2game.exe")
	{
		return true;
	}
	return false;
}



TEST(EU4ToVic2_ConfigurationTests, EU4PathDefaultsBlank)
{
	Configuration testConfiguration;
	std::stringstream input("");
	commonItems::ConverterVersion converterVersion;
	testConfiguration.instantiate(input, converterVersion, fakeDoesFolderExist, fakeDoesFileExist);

	ASSERT_EQ(testConfiguration.getEU4Path(), "");
}


TEST(EU4ToVic2_ConfigurationTests, EU4PathThatDoesntExistFails)
{
	Configuration testConfiguration;
	std::stringstream input("EU4directory = \"C:\\FakeDirectory\"");

	try
	{
		commonItems::ConverterVersion converterVersion;
		testConfiguration.instantiate(input, converterVersion, fakeDoesFolderExist, fakeDoesFileExist);
		FAIL();
	}
	catch (const std::runtime_error& e)
	{
		ASSERT_STREQ("C:\\FakeDirectory does not exist!", e.what());
	}
}


TEST(EU4ToVic2_ConfigurationTests, EU4PathWithoutExecutableFails)
{
	Configuration testConfiguration;
	std::stringstream input("EU4directory = \"C:\\EU4PathWithoutExecutable\"");

	try
	{
		commonItems::ConverterVersion converterVersion;
		testConfiguration.instantiate(input, converterVersion, fakeDoesFolderExist, fakeDoesFileExist);
		FAIL();
	}
	catch (const std::runtime_error& e)
	{
		ASSERT_STREQ("C:\\EU4PathWithoutExecutable does not contain Europa Universalis 4!", e.what());
	}
}


TEST(EU4ToVic2_ConfigurationTests, EU4PathWithoutDataFileFails)
{
	Configuration testConfiguration;
	std::stringstream input("EU4directory = \"C:\\EU4PathWithoutDataFile\"");

	try
	{
		commonItems::ConverterVersion converterVersion;
		testConfiguration.instantiate(input, converterVersion, fakeDoesFolderExist, fakeDoesFileExist);
		FAIL();
	}
	catch (const std::runtime_error& e)
	{
		ASSERT_STREQ("C:\\EU4PathWithoutDataFile does not appear to be a valid EU4 install!", e.what());
	}
}


TEST(EU4ToVic2_ConfigurationTests, EU4PathCanBeSet)
{
	Configuration testConfiguration;
	std::stringstream input("EU4directory = \"C:\\EU4Path\"");
	commonItems::ConverterVersion converterVersion;
	testConfiguration.instantiate(input, converterVersion, fakeDoesFolderExist, fakeDoesFileExist);

	ASSERT_EQ(testConfiguration.getEU4Path(), "C:\\EU4Path");
}


TEST(EU4ToVic2_ConfigurationTests, EU4DocumentsDirectoryDefaultsBlank)
{
	Configuration testConfiguration;
	std::stringstream input("");
	commonItems::ConverterVersion converterVersion;
	testConfiguration.instantiate(input, converterVersion, fakeDoesFolderExist, fakeDoesFileExist);

	ASSERT_EQ(testConfiguration.getEU4DocumentsPath(), "");
}


TEST(EU4ToVic2_ConfigurationTests, EU4DocumentsDirectoryCanBeSet)
{
	Configuration testConfiguration;
	std::stringstream input("EU4DocumentsDirectory = \"C:\\EU4DocumentsDirectory\"");
	commonItems::ConverterVersion converterVersion;
	testConfiguration.instantiate(input, converterVersion, fakeDoesFolderExist, fakeDoesFileExist);

	ASSERT_EQ(testConfiguration.getEU4DocumentsPath(), "C:\\EU4DocumentsDirectory");
}

TEST(EU4ToVic2_ConfigurationTests, EU4DocumentsDirectoryWithCyrillicIsReadAsUTF8)
{
	Configuration testConfiguration;
	std::stringstream input("EU4DocumentsDirectory = \"C:\\Users\\\xD0\xA4\xD1\x91\xD0\xB4\xD0\xBE\xD1\x80\\EU4\""); // Фёдор
	commonItems::ConverterVersion converterVersion;
	testConfiguration.instantiate(input, converterVersion, fakeDoesFolderExist, fakeDoesFileExist);

	ASSERT_EQ(testConfiguration.getEU4DocumentsPath(), std::filesystem::path(u8"C:\\Users\\\u0424\u0451\u0434\u043E\u0440\\EU4"));
}


TEST(EU4ToVic2_ConfigurationTests, Vic2PathDefaultsBlank)
{
	Configuration testConfiguration;
	std::stringstream input("hybrid_mod = \"1\"");
	commonItems::ConverterVersion converterVersion;
	testConfiguration.instantiate(input, converterVersion, fakeDoesFolderExist, fakeDoesFileExist);

	ASSERT_EQ(testConfiguration.getVic2Path(), "");
}


TEST(EU4ToVic2_ConfigurationTests, Vic2PathThatDoesntExistFails)
{
	Configuration testConfiguration;
	std::stringstream input("Vic2directory = \"C:\\FakeDirectory\"");

	try
	{
		commonItems::ConverterVersion converterVersion;
		testConfiguration.instantiate(input, converterVersion, fakeDoesFolderExist, fakeDoesFileExist);
		FAIL();
	}
	catch (const std::runtime_error& e)
	{
		ASSERT_STREQ("C:\\FakeDirectory does not exist!", e.what());
	}
}


TEST(EU4ToVic2_ConfigurationTests, Vic2PathWithoutExecutableFails)
{
	Configuration testConfiguration;
	std::stringstream input("Vic2directory = \"C:\\Vic2PathWithoutExecutable\"");

	try
	{
		commonItems::ConverterVersion converterVersion;
		testConfiguration.instantiate(input, converterVersion, fakeDoesFolderExist, fakeDoesFileExist);
		FAIL();
	}
	catch (const std::runtime_error& e)
	{
		ASSERT_STREQ("C:\\Vic2PathWithoutExecutable does not contain Victoria 2!", e.what());
	}
}


TEST(EU4ToVic2_ConfigurationTests, Vic2PathCanBeSet)
{
	Configuration testConfiguration;
	std::stringstream input;
	input << "Vic2directory = \"C:\\Vic2Path\"";
	input << "hybrid_mod = \"1\"";
	commonItems::ConverterVersion converterVersion;
	testConfiguration.instantiate(input, converterVersion, fakeDoesFolderExist, fakeDoesFileExist);

	ASSERT_EQ(testConfiguration.getVic2Path(), "C:\\Vic2Path");
}


TEST(EU4ToVic2_ConfigurationTests, Vic2PathPointsToBundledHpm)
{
	Configuration testConfiguration;
	std::stringstream input;
	input << "Vic2directory = \"C:\\Vic2Path\"";
	input << "hybrid_mod = \"2\"";
	commonItems::ConverterVersion converterVersion;
	testConfiguration.instantiate(input, converterVersion, fakeDoesFolderExist, fakeDoesFileExist);

	ASSERT_EQ("configurables/HPM.modded", testConfiguration.getVic2Path());
	ASSERT_EQ("C:\\Vic2Path", testConfiguration.getVanillaVic2Path());
}


TEST(EU4ToVic2_ConfigurationTests, Vic2PathPointsToVanillaWithoutHybridMod)
{
	Configuration testConfiguration;
	std::stringstream input;
	input << "Vic2directory = \"C:\\Vic2Path\"";
	input << "hybrid_mod = \"1\"";
	commonItems::ConverterVersion converterVersion;
	testConfiguration.instantiate(input, converterVersion, fakeDoesFolderExist, fakeDoesFileExist);

	ASSERT_EQ("C:\\Vic2Path", testConfiguration.getVic2Path());
}


TEST(EU4ToVic2_ConfigurationTests, MaxLiteracyDefaultsToOne)
{
	Configuration testConfiguration;
	std::stringstream input("");
	commonItems::ConverterVersion converterVersion;
	testConfiguration.instantiate(input, converterVersion, fakeDoesFolderExist, fakeDoesFileExist);

	ASSERT_EQ(testConfiguration.getMaxLiteracy(), 1.0);
}


TEST(EU4ToVic2_ConfigurationTests, MaxLiteracyCanBeSet)
{
	Configuration testConfiguration;
	std::stringstream input("max_literacy = 50");
	commonItems::ConverterVersion converterVersion;
	testConfiguration.instantiate(input, converterVersion, fakeDoesFolderExist, fakeDoesFileExist);

	ASSERT_EQ(testConfiguration.getMaxLiteracy(), 0.5);
}


TEST(EU4ToVic2_ConfigurationTests, RemoveTypeDefaultsToDead)
{
	Configuration testConfiguration;
	std::stringstream input("");
	commonItems::ConverterVersion converterVersion;
	testConfiguration.instantiate(input, converterVersion, fakeDoesFolderExist, fakeDoesFileExist);

	ASSERT_EQ(testConfiguration.getRemoveType(), Configuration::DEADCORES::DeadCores);
}


TEST(EU4ToVic2_ConfigurationTests, RemoveTypeCanBeSet)
{
	Configuration testConfiguration;
	std::stringstream input("remove_type = 1");
	commonItems::ConverterVersion converterVersion;
	testConfiguration.instantiate(input, converterVersion, fakeDoesFolderExist, fakeDoesFileExist);

	ASSERT_EQ(testConfiguration.getRemoveType(), Configuration::DEADCORES::LeaveAll);
}


TEST(EU4ToVic2_ConfigurationTests, LibertyThresholdDefaultsToFifty)
{
	Configuration testConfiguration;
	std::stringstream input("");
	commonItems::ConverterVersion converterVersion;
	testConfiguration.instantiate(input, converterVersion, fakeDoesFolderExist, fakeDoesFileExist);

	ASSERT_EQ(testConfiguration.getLibertyThreshold(), Configuration::LIBERTYDESIRE::Loyal);
}


TEST(EU4ToVic2_ConfigurationTests, LibertyThresholdCanBeSet)
{
	Configuration testConfiguration;
	std::stringstream input("liberty_threshold = 2");
	commonItems::ConverterVersion converterVersion;
	testConfiguration.instantiate(input, converterVersion, fakeDoesFolderExist, fakeDoesFileExist);

	ASSERT_EQ(testConfiguration.getLibertyThreshold(), Configuration::LIBERTYDESIRE::Disloyal);
}


TEST(EU4ToVic2_ConfigurationTests, PopShapingDefaultsToVanilla)
{
	Configuration testConfiguration;
	std::stringstream input("");
	commonItems::ConverterVersion converterVersion;
	testConfiguration.instantiate(input, converterVersion, fakeDoesFolderExist, fakeDoesFileExist);

	ASSERT_EQ(testConfiguration.getPopShaping(), Configuration::POPSHAPES::Vanilla);
}


TEST(EU4ToVic2_ConfigurationTests, PopShapingCanBeSet)
{
	Configuration testConfiguration;
	std::stringstream input("pop_shaping = 2");
	commonItems::ConverterVersion converterVersion;
	testConfiguration.instantiate(input, converterVersion, fakeDoesFolderExist, fakeDoesFileExist);

	ASSERT_EQ(testConfiguration.getPopShaping(), Configuration::POPSHAPES::PopShaping);
}

TEST(EU4ToVic2_ConfigurationTests, PopShapingFactorDefaultsToFifty)
{
	Configuration testConfiguration;
	std::stringstream input("");
	commonItems::ConverterVersion converterVersion;
	testConfiguration.instantiate(input, converterVersion, fakeDoesFolderExist, fakeDoesFileExist);

	ASSERT_EQ(testConfiguration.getPopShapingFactor(), 50.0);
}


TEST(EU4ToVic2_ConfigurationTests, PopShapingFactorCanBeSet)
{
	Configuration testConfiguration;
	std::stringstream input("popShapingFactor = 50.0");
	commonItems::ConverterVersion converterVersion;
	testConfiguration.instantiate(input, converterVersion, fakeDoesFolderExist, fakeDoesFileExist);

	ASSERT_EQ(testConfiguration.getPopShapingFactor(), 50.0);
}

TEST(EU4ToVic2_ConfigurationTests, CoreHandlingDefaultsToNone)
{
	Configuration testConfiguration;
	std::stringstream input("");
	commonItems::ConverterVersion converterVersion;
	testConfiguration.instantiate(input, converterVersion, fakeDoesFolderExist, fakeDoesFileExist);

	ASSERT_EQ(testConfiguration.getCoreHandling(), Configuration::COREHANDLES::DropNone);
}


TEST(EU4ToVic2_ConfigurationTests, CoreHandlingCanBeSet)
{
	Configuration testConfiguration;
	std::stringstream input("core_handling = 2");
	commonItems::ConverterVersion converterVersion;
	testConfiguration.instantiate(input, converterVersion, fakeDoesFolderExist, fakeDoesFileExist);

	ASSERT_EQ(testConfiguration.getCoreHandling(), Configuration::COREHANDLES::DropNational);
}

TEST(EU4ToVic2_ConfigurationTests, DebugDefaultsToFalse)
{
	Configuration testConfiguration;
	std::stringstream input("");
	commonItems::ConverterVersion converterVersion;
	testConfiguration.instantiate(input, converterVersion, fakeDoesFolderExist, fakeDoesFileExist);

	ASSERT_EQ(testConfiguration.getDebug(), false);
}


TEST(EU4ToVic2_ConfigurationTests, DebugCanBeSet)
{
	Configuration testConfiguration;
	std::stringstream input("debug = yes");
	commonItems::ConverterVersion converterVersion;
	testConfiguration.instantiate(input, converterVersion, fakeDoesFolderExist, fakeDoesFileExist);

	ASSERT_EQ(testConfiguration.getDebug(), true);
}


TEST(EU4ToVic2_ConfigurationTests, HybridDefaultsToHpm)
{
	Configuration testConfiguration;
	std::stringstream input;
	commonItems::ConverterVersion converterVersion;
	testConfiguration.instantiate(input, converterVersion, fakeDoesFolderExist, fakeDoesFileExist);

	ASSERT_TRUE(testConfiguration.isHpmEnabled());
}


TEST(EU4ToVic2_ConfigurationTests, HybridCanBeDisabled)
{
	Configuration testConfiguration;
	std::stringstream input;
	input << "Vic2directory = \"C:\\Vic2Path\"";
	input << "hybrid_mod = \"1\"";
	commonItems::ConverterVersion converterVersion;
	testConfiguration.instantiate(input, converterVersion, fakeDoesFolderExist, fakeDoesFileExist);

	ASSERT_FALSE(testConfiguration.isHpmEnabled());
}

TEST(EU4ToVic2_ConfigurationTests, Vic2StartsIn1836ByDefault)
{
	Configuration testConfiguration;
	testConfiguration.setLastEU4Date(date("1776.8.14"));

	ASSERT_EQ(date("1836.1.1"), testConfiguration.getVic2StartDate());
}

TEST(EU4ToVic2_ConfigurationTests, Vic2CanStartAtEU4EndDate)
{
	std::stringstream input;
	input << "start_date = \"2\"";
	Configuration testConfiguration;
	testConfiguration.instantiate(input, commonItems::ConverterVersion(), fakeDoesFolderExist, fakeDoesFileExist);
	testConfiguration.setLastEU4Date(date("1776.8.14"));

	ASSERT_EQ(date("1776.8.14"), testConfiguration.getVic2StartDate());
}
