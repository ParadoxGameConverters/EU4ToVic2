#include "Flags.h"
#include "Configuration.h"
#include "EU4World/Country/EU4Country.h"
#include "FlagUtils.h"
#include "Log.h"
#include "OSCompatibilityLayer.h"
#include "Titles/TitleMapper.h"
#include "V2World/Country/Country.h"
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iterator>
#include <random>

void V2::Flags::setV2Tags(const std::map<std::string, std::shared_ptr<Country>>& V2Countries, const mappers::CountryMappings& countryMapper)
{
	tagMap.clear();

	determineUseableFlags();
	getRequiredTags(V2Countries);
	mapTrivialTags();

	// Get the CK2 and colonial flags.
	mapTitleFlags(V2Countries, countryMapper);
	dropNonTitleFlags();
	const auto colonialFail = mapColonialFlags(V2Countries);
	if (!colonialFail.empty())
		mapRandomColonialFlags(colonialFail);

	mapRandomFlags();
	mapCustomFlags(V2Countries);
}

void V2::Flags::mapTitleFlags(const std::map<std::string, std::shared_ptr<Country>>& V2Countries, const mappers::CountryMappings& countryMapper)
{
	for (const auto& [tag, country]: V2Countries)
	{
		// If this is an eu4 import and we need to do this at all
		if (!country->getSourceCountry() || !requiredTags.contains(tag))
			continue;

		// Check for ck2 name, if one exists, and if we have a ready ck2 map
		auto title = countryMapper.getTitle(country->getLocalName());
		if (!title || !usableFlagTags.contains(*title))
		{
			// try something patronymic
			if (!mappers::CountryMappings::tagIsAlphaDigitAlphaNum(tag))
				continue;
			title = getRandomTitle(country->getReligion(), countryMapper.getTitleMapper());
		}

		if (title && usableFlagTags.contains(*title))
		{
			tagMap[tag] = *title;
			usableFlagTags.erase(*title);
			requiredTags.erase(tag);
		}
	}
}

std::optional<std::string> V2::Flags::getRandomTitle(const std::string& religion, const mappers::TitleMapper& titleMapper)
{
	// Yay hardcoded paths. If I get round to it, I'll point these at religion.txt instead.
	static const std::set<std::string> islamicReligions = {"sunni", "shiite", "ibadi"};
	static const std::set<std::string> indianReligions = {"mahayana", "gelugpa", "theravada", "sikh", "hindu", "jain"};

	if (islamicReligions.contains(religion))
		return titleMapper.getRandomIslamicTitle();
	if (indianReligions.contains(religion))
		return titleMapper.getRandomIndianTitle();
	return std::nullopt;
}

void V2::Flags::dropNonTitleFlags()
{
	// Drop all incoming flag titles with _ in second spot (k_bavaria)
	for (auto flagItr = usableFlagTags.begin(); flagItr != usableFlagTags.end();)
	{
		const std::string& tag = *flagItr;
		if (tag[1] != '_')
		{
			usableFlagTags.erase(flagItr++);
		}
		else
		{
			++flagItr;
		}
	}
}

std::vector<std::shared_ptr<V2::Country>> V2::Flags::mapColonialFlags(const std::map<std::string, std::shared_ptr<Country>>& V2Countries)
{
	std::vector<std::shared_ptr<Country>> colonialFail;
	for (const auto& country: V2Countries)
	{
		if (!requiredTags.count(country.first))
			continue; // use existing map if one is not required.

		auto overlord = country.second->getColonyOverlord();
		if (overlord.empty())
			continue;

		std::string name = country.second->getLocalName();
		name = Localisation::convert(name);
		transform(name.begin(), name.end(), name.begin(), ::tolower);

		auto colonialtitle = colonialFlagsMapper.getFlag(name);
		if (!colonialtitle)
		{
			colonialFail.push_back(country.second);
			continue;
		}

		colonialtitle->setOverlord(overlord);
		colonialFlagMapping[country.first] = *colonialtitle;

		usableFlagTags.erase(colonialtitle->getName());
		requiredTags.erase(country.first);
		colonialFlagsMapper.removeFlag(colonialtitle->getName());
	}
	return colonialFail;
}

void V2::Flags::mapRandomColonialFlags(std::vector<std::shared_ptr<Country>> colonialFail)
{
	std::vector<std::string> colonyFlagsKeys = colonialFlagsMapper.getCommonNames();

	std::random_device rd;
	std::mt19937 g(rd());
	std::shuffle(colonyFlagsKeys.begin(), colonyFlagsKeys.end(), g);

	for (const auto& key: colonyFlagsKeys)
	{
		auto flag = colonialFlagsMapper.getFlag(key);

		if (!flag)
			continue;

		for (auto failCountryItr = colonialFail.begin(); failCountryItr != colonialFail.end(); ++failCountryItr)
		{
			std::string region = (*failCountryItr)->getColonialRegion();
			if (region.empty() || flag->getRegion() == region)
			{
				auto overlord = (*failCountryItr)->getColonyOverlord();
				flag->setOverlord(overlord);
				colonialFlagMapping[(*failCountryItr)->getTag()] = *flag;
				usableFlagTags.erase(flag->getName());
				requiredTags.erase((*failCountryItr)->getTag());
				colonialFail.erase(failCountryItr);
				break;
			}
		}
	}
}

void V2::Flags::mapRandomFlags()
{
	static std::mt19937 generator(static_cast<int>(std::chrono::system_clock::now().time_since_epoch().count()));

	// All the remaining tags now need one of the usable flags.
	for (const auto& requiredTag: requiredTags)
	{
		if (usableFlagTags.empty())
		{
			Log(LogLevel::Warning) << "There are no spare flags for " << requiredTag << " and other countries without one.";
			break;
		}
		size_t randomTagIndex = std::uniform_int_distribution<size_t>(0, usableFlagTags.size() - 1)(generator);
		auto randomTagIter = usableFlagTags.begin();
		advance(randomTagIter, randomTagIndex);
		tagMap[requiredTag] = *randomTagIter;
		if (usableFlagTags.size() > 1) // Repeat flags only if we run out.
		{
			usableFlagTags.erase(randomTagIter);
		}
	}
}

void V2::Flags::mapCustomFlags(const std::map<std::string, std::shared_ptr<Country>>& V2Countries)
{
	for (const auto& country: V2Countries)
	{
		auto eu4country = country.second->getSourceCountry();
		if (!eu4country)
			continue;

		std::string tag = country.second->getTag();
		EU4::NationalSymbol nationalColors = eu4country->getNationalColors();

		if (nationalColors.getCustomColors())
		{
			customFlagMapping[tag] = *nationalColors.getCustomColors();
		}
		else if (eu4country->isRevolutionary() && nationalColors.getRevolutionaryColor())
		{
			EU4::CustomColors customColors;
			customColors.setFlagColors(*nationalColors.getRevolutionaryColor());
			customFlagMapping[tag] = customColors;
		}
	}
}

inline bool ends_with(std::string const& value, std::string const& ending)
{
	if (ending.size() > value.size())
		return false;
	return std::equal(ending.rbegin(), ending.rend(), value.rbegin());
}

void V2::Flags::determineUseableFlags()
{
	auto availableFlags = determineAvailableFlags();

	while (!availableFlags.empty())
	{
		auto flag = *availableFlags.begin();
		for (auto flagFileSuffixItr = flagFileSuffixes.rbegin(); flagFileSuffixItr != flagFileSuffixes.rend(); ++flagFileSuffixItr)
		{
			auto suffix = *flagFileSuffixItr;
			if (ends_with(flag.string(), suffix))
			{
				auto tag = flag.string().substr(0, flag.string().find(suffix));

				// Ensure we have flags for all suffixes of this tag.
				auto haveAllFlags = true;
				for (const auto& flagFileSuffix: flagFileSuffixes)
				{
					auto findIter = availableFlags.find(tag + flagFileSuffix);
					if (findIter != availableFlags.end())
					{
						availableFlags.erase(findIter); // no need to consider this flag again
					}
					else
					{
						haveAllFlags = false;
					}
				}
				if (haveAllFlags)
				{
					usableFlagTags.insert(tag);
				}
			}
		}
		availableFlags.erase(flag); // in case we didn't remove it before, we don't want to consider it again
	}
}

std::set<std::filesystem::path> V2::Flags::determineAvailableFlags()
{
	std::set<std::filesystem::path> availableFlags;

	const std::vector<std::filesystem::path> availableFlagFolders = {"flags", theConfiguration.getVic2Path() / "gfx/flags"};

	for (const auto& availableFlagFolder: availableFlagFolders)
	{
		auto availableFlagFiles = commonItems::GetAllFilesInFolder(availableFlagFolder);
		availableFlags.insert(availableFlagFiles.begin(), availableFlagFiles.end());
	}

	return availableFlags;
}

void V2::Flags::getRequiredTags(const std::map<std::string, std::shared_ptr<Country>>& V2Countries)
{
	for (const auto& country: V2Countries)
	{
		requiredTags.insert(country.first);
	}
}

void V2::Flags::mapTrivialTags()
{
	std::set<std::string> usableFlagTagsRemaining;
	std::set<std::string> requiredTagsRemaining;

	for (const auto& requiredTag: requiredTags)
	{
		auto flagTag = usableFlagTags.find(requiredTag);
		if (flagTag != usableFlagTags.end())
		{
			tagMap.insert(make_pair(requiredTag, *flagTag));
			usableFlagTags.erase(flagTag);
		}
		else
		{
			requiredTagsRemaining.insert(requiredTag);
		}
	}

	swap(requiredTags, requiredTagsRemaining);
}

void V2::Flags::output() const
{
	createOutputFolders();
	copyFlags();
	createCustomFlags();
	createColonialFlags();
}

void V2::Flags::createOutputFolders()
{
	std::filesystem::create_directories("output" / theConfiguration.getOutputName() / "gfx/flags");
}

void V2::Flags::copyFlags() const
{
	const std::vector<std::filesystem::path> availableFlagFolders = {"flags", theConfiguration.getVic2Path() / "gfx/flags"};
	for (const auto& tagMapping: tagMap)
	{
		const auto V2Tag = tagMapping.first;
		const auto flagTag = tagMapping.second;
		for (const auto& flagFileSuffix: flagFileSuffixes)
		{
			auto flagFileFound = false;
			for (auto availableFolderItr = availableFlagFolders.begin(); availableFolderItr != availableFlagFolders.end() && !flagFileFound; ++availableFolderItr)
			{
				const auto sourceFlagPath = *availableFolderItr / (flagTag + flagFileSuffix);
				flagFileFound = commonItems::DoesFileExist(sourceFlagPath);
				if (flagFileFound)
				{
					const auto destFlagPath = "output" / theConfiguration.getOutputName() / "gfx/flags" / (V2Tag + flagFileSuffix);
					std::filesystem::copy_file(sourceFlagPath, destFlagPath, std::filesystem::copy_options::overwrite_existing);
				}
			}
		}
	}
}

void V2::Flags::createCustomFlags() const
{
	std::filesystem::path baseFlagFolder = "flags";

	for (const auto& cflag: customFlagMapping)
	{
		const auto V2Tag = cflag.first;
		const auto customColors = cflag.second;

		auto baseFlag = customColors.getCustomColors().flag;
		auto baseFlagStr = std::to_string(baseFlag);
		auto emblem = customColors.getCustomColors().symbolIndex;
		auto flagColor = customColors.getCustomColors().flagColors;
		if (!flagColor)
		{
			Log(LogLevel::Error) << V2Tag << "'s flag is missing.";
			continue;
		}
		auto [r, g, b] = flagColor->getRgbComponents();

		auto colourCount = static_cast<int>(flagColorMapper.getNumFlagColors());

		if (std::max({r, g, b}) > colourCount)
		{
			Log(LogLevel::Error) << V2Tag << "'s flag has some missing colours.";
			continue;
		}

		if (baseFlag == 0)
			baseFlagStr = "tricolor";

		// We have 5 flags for every tag
		for (auto i = 0; i < 5; i++)
		{
			// For custom/revolutionary flags we only create the fascist, absolutist and communist
			if (baseFlag == 0 && i != 0 && i != 4)
				continue;

			const auto& suffix = flagFileSuffixes[i];
			const auto sourceEmblemPath = baseFlagFolder / "CustomEmblems" / (std::to_string(emblem) + suffix);
			const auto sourceFlagPath = baseFlagFolder / "CustomBases" / (baseFlagStr + ".tga");
			const auto flagCreated = createCustomFlag(flagColorMapper.getFlagColorByIndex(r).value_or(commonItems::Color()),
				 flagColorMapper.getFlagColorByIndex(g).value_or(commonItems::Color()),
				 flagColorMapper.getFlagColorByIndex(b).value_or(commonItems::Color()),
				 sourceEmblemPath,
				 sourceFlagPath,
				 getOutputFlagPath(V2Tag, suffix));
			if (!flagCreated)
				copyDefaultFlag(V2Tag, suffix);
		}
	}
}

bool V2::Flags::createFlagWithOverlord(const std::string& V2Tag,
	 const std::string& overlord,
	 const std::filesystem::path& colonialFlagPath,
	 const std::string& suffix) const
{
	const auto& overlordFlag = tagMap.find(overlord);
	if (overlordFlag == tagMap.end())
	{
		Log(LogLevel::Warning) << "No flag exists for " << V2Tag << "'s overlord " << overlord << ".";
		return false;
	}
	const auto overlordFlagPath = std::filesystem::path("flags") / (overlordFlag->second + ".tga");
	return createColonialFlag(overlordFlagPath, colonialFlagPath, getOutputFlagPath(V2Tag, suffix));
}

bool V2::Flags::copyFlag(const std::filesystem::path& sourceFlagPath, const std::string& V2Tag, const std::string& suffix)
{
	if (!commonItems::DoesFileExist(sourceFlagPath))
	{
		Log(LogLevel::Warning) << "Could not find " << sourceFlagPath.string() << " for " << V2Tag << ".";
		return false;
	}
	std::filesystem::copy_file(sourceFlagPath, getOutputFlagPath(V2Tag, suffix), std::filesystem::copy_options::overwrite_existing);
	return true;
}

void V2::Flags::copyDefaultFlag(const std::string& V2Tag, const std::string& suffix)
{
	// Countries with custom flags may already have an ordinary one, and that one is better than the default.
	if (!commonItems::DoesFileExist(getOutputFlagPath(V2Tag, suffix)))
		copyFlag(std::filesystem::path("flags") / ("AAA" + suffix), V2Tag, suffix);
}

std::filesystem::path V2::Flags::getOutputFlagPath(const std::string& V2Tag, const std::string& suffix)
{
	return "output" / theConfiguration.getOutputName() / "gfx/flags" / (V2Tag + suffix);
}

void V2::Flags::createColonialFlags() const
{
	// I really shouldn't be hardcoding this...
	std::set<std::string> UniqueColonialFlags{"alyeska", "newholland", "acadia", "kanata", "novascotia", "novahollandia", "vinland", "newspain"};

	for (const auto& colonialFlag: colonialFlagMapping)
	{
		auto V2Tag = colonialFlag.first;
		auto baseFlag = colonialFlag.second.getName();
		transform(baseFlag.begin(), baseFlag.end(), baseFlag.begin(), ::tolower);
		baseFlag.erase(remove_if(baseFlag.begin(),
								 baseFlag.end(),
								 [](const char ch) {
									 return !isalpha(ch);
								 }),
			 baseFlag.end());

		auto overlord = colonialFlag.second.getOverlord();

		for (auto i = 0; i < 5; i++)
		{
			const auto& suffix = flagFileSuffixes[i];
			const auto sourceFlagPath = std::filesystem::path("flags") / (baseFlag + suffix);
			const auto needsOverlordFlag = (i == 0 || i == 3) && !UniqueColonialFlags.contains(baseFlag); // monarchy or vanilla

			if (needsOverlordFlag && createFlagWithOverlord(V2Tag, overlord, sourceFlagPath, suffix))
				continue;
			if (!copyFlag(sourceFlagPath, V2Tag, suffix))
				copyDefaultFlag(V2Tag, suffix);
		}
	}
}
