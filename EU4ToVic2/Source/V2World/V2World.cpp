#include "V2World.h"
#include "../EU4World/World.h"
#include "../Helpers/TechValues.h"
#include "../Mappers/Pops/CustomPopShaping.h"
#include "../Mappers/Pops/PopMapper.h"
#include "../Mappers/TechGroups/TechGroupsMapper.h"
#include "CommonFunctions.h"
#include "Configuration.h"
#include "CultureGroups/CultureGroup.h"
#include "Flags/Flags.h"
#include "Log.h"
#include "OSCompatibilityLayer.h"
#include <algorithm>
#include <cfloat>
#include <filesystem>
#include <fstream>
#include <queue>
#include <ranges>

constexpr int MAX_EQUALITY_COUNTRIES = 5;
constexpr int MAX_LIBERTY_COUNTRIES = 20;

V2::World::World(const EU4::World& sourceWorld,
	 const mappers::IdeaEffectMapper& ideaEffectMapper,
	 const mappers::TechGroupsMapper& techGroupsMapper,
	 const commonItems::ConverterVersion& converterVersion):
	 historicalData(sourceWorld.getHistoricalData())
{
	Log(LogLevel::Progress) << "45 %";

	Log(LogLevel::Info) << "Parsing cultural union mappings.";
	culturalUnionMapper = std::make_unique<mappers::CulturalUnionMapper>("configurables/unions.txt");
	Log(LogLevel::Info) << "Parsing nationalities mappings.";
	culturalNationalitiesMapper = std::make_unique<mappers::CulturalUnionMapper>("configurables/nationals.txt");
	religionMapper.scrapeCustomReligions();

	Log(LogLevel::Info) << "*** Hello Vicky 2, creating world. ***";
	Log(LogLevel::Info) << "-> Importing Provinces";
	importProvinces();
	Log(LogLevel::Progress) << "46 %";

	Log(LogLevel::Info) << "-> Importing Vanilla Pops";
	importDefaultPops();
	Log(LogLevel::Progress) << "47 %";

	Log(LogLevel::Info) << "-> Importing Potential Countries";
	importPotentialCountries();
	Log(LogLevel::Progress) << "48 %";

	Log(LogLevel::Info) << "-> Loading Country Mapping Rules";
	countryMapper.createMappings(sourceWorld.getCultureGroupsMapper(), sourceWorld.getCountries(), provinceMapper);
	Log(LogLevel::Progress) << "49 %";

	Log(LogLevel::Info) << "-> Loading Culture Mapping Rules";
	initializeCultureMappers();
	mappingChecker.check(sourceWorld, religionMapper, cultureMapper);
	Log(LogLevel::Progress) << "50 %";

	Log(LogLevel::Info) << "-> Pouring From Hollow Into Empty";
	cultureGroupsMapper.importNeoCultures(sourceWorld.getRegions(), sourceWorld.getCultureGroupsMapper(), cultureMapper);
	cultureGroupsMapper.importDynamicCultures(sourceWorld.getCultureGroupsMapper());
	Log(LogLevel::Progress) << "51 %";

	Log(LogLevel::Info) << "-> Converting Countries";
	convertCountries(sourceWorld, ideaEffectMapper);
	Log(LogLevel::Progress) << "52 %";

	Log(LogLevel::Info) << "-> Converting Provinces";
	convertProvinces(sourceWorld, techGroupsMapper, sourceWorld.getRegions());
	for (const auto& country: countries | std::views::values)
		country->moveCapitalToOwnedProvince(provinceMapper);
	Log(LogLevel::Progress) << "53 %";

	Log(LogLevel::Info) << "-> Cataloguing Invasive Fauna";
	transcribeNeoCultures();
	Log(LogLevel::Progress) << "54 %";

	Log(LogLevel::Info) << "-> Converting Diplomacy";
	diplomacy.convertDiplomacy(sourceWorld.getDiplomaticAgreements(), countryMapper, countries);
	diplomacy.sphereHRE(sourceWorld.decentralizedHRE(), getHreEmperor(), countries);
	Log(LogLevel::Progress) << "55 %";

	Log(LogLevel::Info) << "-> Setting Up States";
	setupStates();
	Log(LogLevel::Progress) << "57 %";

	Log(LogLevel::Info) << "-> Generating Unciv Reforms";
	countryRanks = helpers::CountryRanks(sourceWorld.getCountries(), techDefinesMapper.getMajorCountryShare());
	convertUncivReforms(sourceWorld, techGroupsMapper);
	Log(LogLevel::Progress) << "58 %";

	Log(LogLevel::Info) << "-> Converting Technology Levels";
	convertTechs();
	Log(LogLevel::Progress) << "59 %";

	Log(LogLevel::Info) << "-> Distributing Factories";
	allocateFactories(sourceWorld);
	Log(LogLevel::Progress) << "60 %";

	Log(LogLevel::Info) << "-> Distributing Pops";
	setupPops(sourceWorld);
	Log(LogLevel::Progress) << "61 %";

	if (theConfiguration.isVN())
	{
		Log(LogLevel::Info) << "-> Assigning Colonies to VN Countries";
		distributeVNColonies();
	}

	Log(LogLevel::Info) << "-> Releasing Invasive Fauna Into Colonies";
	modifyPrimaryAndAcceptedCultures();
	Log(LogLevel::Progress) << "62 %";

	Log(LogLevel::Info) << "-> Monitoring Native Fauna Reaction";
	addAcceptedCultures(sourceWorld.getRegions());
	Log(LogLevel::Progress) << "63 %";

	Log(LogLevel::Info) << "-> Dropping Infected AI Cores";
	dropCores();
	Log(LogLevel::Progress) << "64 %";

	Log(LogLevel::Info) << "-> Dropping Poorly-Shaped States";
	dropStates(techGroupsMapper);
	Log(LogLevel::Progress) << "65 %";

	Log(LogLevel::Info) << "-> Merging Nations";
	processShatteredHre(sourceWorld.getShatteredHreTag());
	decentralizeHRE(sourceWorld.decentralizedHRE(), getHreEmperor());
	addUnions(sourceWorld.decentralizedHRE(), getHreEmperor());

	Log(LogLevel::Info) << "-> Invoking the Undead";
	updateDeadNations();

	Log(LogLevel::Progress) << "66 %";

	Log(LogLevel::Info) << "-> Converting Armies and Navies";
	convertArmies();
	Log(LogLevel::Progress) << "67 %";

	Log(LogLevel::Info) << "-> Converting Ongoing Conflicts";
	convertWars(sourceWorld);
	Log(LogLevel::Progress) << "68 %";

	Log(LogLevel::Info) << "-> Describing Religion";
	addReligionCulture();
	Log(LogLevel::Progress) << "69 %";

	Log(LogLevel::Info) << "-> Converting Botanical Definitions";
	transcribeHistoricalData();
	Log(LogLevel::Progress) << "70 %";

	Log(LogLevel::Info) << "-> Converting country flags";
	convertCountryFlags();
	Log(LogLevel::Progress) << "71 %";

	if (theConfiguration.isHpmEnabled())
	{
		Log(LogLevel::Info) << "-> Update country details";
		updateCountryDetails();
		Log(LogLevel::Progress) << "72 %";
	}

	Log(LogLevel::Info) << "-> Localizing Provinces";
	localizeProvinces();
	Log(LogLevel::Progress) << "73 %";

	Log(LogLevel::Info) << "-> Setting up the world";
	addSetupDecisions();

	Log(LogLevel::Info) << "---> Le Dump <---";
	output(converterVersion, sourceWorld.getEU4Localization());

	Log(LogLevel::Info) << "*** Goodbye, Vicky 2, and godspeed. ***";
}

void V2::World::distributeVNColonies()
{
	// We're distributing all out of scope provinces that relate to countries within scope to whatever tag owns key provinces for each colony
	// Key provinces are all within scope, ie. London for British India

	for (const auto& colony: vnColonialMapper.getVNColonies())
	{
		const auto& overlordCountry = getVNColonyOwner(colony);
		if (!overlordCountry)
			continue;
		const auto& keyProvinceOwner = overlordCountry->getTag();

		// For russia and similar we decolonize unless key province owned by specific tag.
		const auto decolonizing = !colony.getDecolonizeBlocker().empty() && keyProvinceOwner != colony.getDecolonizeBlocker();
		auto provincesChanged = false;

		// Let's reassign the provinces.
		for (const auto& provinceID: colony.getProvinces())
		{
			const auto& province = provinces.find(provinceID);
			if (province == provinces.end())
			{
				Log(LogLevel::Warning) << "VN Colony " << colony.getName() << " province " << provinceID << " doesn't exist!";
				continue;
			}

			// Do we even need to do anything?
			if (!isVNReassignable(*province->second, keyProvinceOwner, colony.isOnlyEmpty()))
				continue;

			reassignVNProvince(province->second, decolonizing ? nullptr : overlordCountry);
			provincesChanged = true;
		}
		if (provincesChanged)
			Log(LogLevel::Info) << "-- VN colony " << colony.getName() << (decolonizing ? " cleared." : " reassigned to " + keyProvinceOwner);
	}
}

std::shared_ptr<V2::Country> V2::World::getVNColonyOwner(const mappers::VNColonialMapping& colony) const
{
	if (!colony.getKeyProvince())
	{
		Log(LogLevel::Warning) << "VN Colony " << colony.getName() << " has no key province defined!";
		return nullptr; // Mapping error.
	}
	const auto& keyProvince = provinces.find(colony.getKeyProvince());
	if (keyProvince == provinces.end())
	{
		Log(LogLevel::Warning) << "VN Colony " << colony.getName() << " has invalid key province defined!";
		return nullptr; // Mapping error.
	}
	const auto& keyProvinceOwner = keyProvince->second->getOwner();
	if (keyProvinceOwner.empty())
	{
		Log(LogLevel::Warning) << "VN Colony " << colony.getName() << " has no key province owner!";
		return nullptr; // Save error.
	}
	const auto& overlordCountry = countries.find(keyProvinceOwner);
	if (overlordCountry == countries.end())
	{
		Log(LogLevel::Warning) << "VN Colony " << colony.getName() << " has uninitialized key province owner!";
		return nullptr; // God knows what went wrong there.
	}
	return overlordCountry->second;
}

bool V2::World::isVNReassignable(const Province& province, const std::string& newOwnerTag, const bool onlyEmpty)
{
	if (province.getOwner() == newOwnerTag)
		return false;											  // We're good.
	return !onlyEmpty || province.getOwner().empty(); // Someone may hold it in the save, and they keep it.
}

void V2::World::reassignVNProvince(const std::shared_ptr<Province>& province, const std::shared_ptr<Country>& newOwner) const
{
	// Try to remove it from old owner if any.
	if (const auto& oldOwner = countries.find(province->getOwner()); oldOwner != countries.end())
		oldOwner->second->removeProvinceID(province->getID());

	province->setOwner(newOwner ? newOwner->getTag() : std::string());
	province->setController(newOwner ? newOwner->getTag() : std::string());
	if (newOwner)
		newOwner->addProvince(province);
}

void V2::World::localizeProvinces()
{
	for (const auto& [provinceID, province]: provinces)
	{
		const auto& ownerTag = province->getOwner();
		if (ownerTag.empty())
			continue;
		if (!countries.contains(ownerTag))
			continue;
		const auto& owner = countries.at(ownerTag);
		const auto& culture = owner->getPrimaryCulture();
		const auto& rename = provinceRenamingsMapper.getRename(provinceID, culture);
		if (!rename)
			continue;
		localizedProvinces.emplace(provinceID, *rename);
	}
	Log(LogLevel::Info) << "<> " << localizedProvinces.size() << " provinces marked for renaming.";
}

void V2::World::updateDeadNations()
{
	// We're updating dead nations with definitions from our predefined data file.
	for (const auto& [tag, country]: countries)
		if (country->getProvinces().empty()) // Dead as a doornail.
		{
			const auto& definition = deadDefinitionMapper.getDeadDefinitionForTag(tag);
			if (!definition)
				continue;
			if (definition->culture)
				country->setPrimaryCulture(*definition->culture);
			if (definition->religion)
				country->setReligion(*definition->religion);
			if (definition->government)
				country->setGovernment(*definition->government);
			if (definition->capital)
				country->setCapital(*definition->capital);
			if (definition->civilized)
				country->setCivilized(*definition->civilized);
			for (const auto& acceptedCulture: definition->acceptedCultures)
				country->addAcceptedCulture(acceptedCulture);
		}
}


void V2::World::addReligionCulture()
{
	for (const auto& country: countries)
	{
		std::string cultureReligion = "zzz_religion_";
		if (country.second->getReligion().empty())
			cultureReligion += "noreligion";
		else
			cultureReligion += country.second->getReligion();
		country.second->addAcceptedCulture(cultureReligion);
		country.second->addCountryFlag("religi");
	}
}

void V2::World::convertCountryFlags()
{
	const auto& theFlags = countryFlags.getFlags();
	for (const auto& country: countries)
	{
		if (const auto& srcCountry = country.second->getSourceCountry(); srcCountry)
		{
			for (const auto& flag: srcCountry->getFlags())
			{
				if (auto flagRangeItr = theFlags.equal_range(flag); flagRangeItr.first != theFlags.end())
				{
					while (flagRangeItr.first != flagRangeItr.second)
					{
						country.second->addCountryFlag(flagRangeItr.first->second);
						++flagRangeItr.first;
					}
				}
			}
		}
	}
}


void V2::World::dropStates(const mappers::TechGroupsMapper& techGroupsMapper)
{
	// States generally exist in undefined/untrusted (EU4) state unless they are colonies in progress, which are level 1.
	//
	// This function DROPS states to territory status if they do not contain civilized people.
	// If the owner is uncivilized, it RISES any states to states and will fastforward any colonies in progress to full states too.

	for (const auto& [tag, country]: countries)
	{
		for (const auto& state: country->getStates())
		{
			// Uncivilized state everything. Others go state by state, where a single province with our core or with civilized people is sufficient.
			if (!country->isCivilized() || hasCoreOrCivilizedPeople(*state, tag, techGroupsMapper))
				state->setProvincesAsStates();
			else
				state->setProvincesAsTerritories();
		}
	}
}

bool V2::World::hasCoreOrCivilizedPeople(const State& state, const std::string& tag, const mappers::TechGroupsMapper& techGroupsMapper)
{
	return std::ranges::any_of(state.getProvinces(), [&tag, &techGroupsMapper](const std::shared_ptr<Province>& province) {
		if (province->hasCore(tag))
			return true;
		// Otherwise, we need to look at the population. Do we have a westernization score for the dominant culture?
		const auto& majorityCulture = province->getDominantCulture();
		return majorityCulture && techGroupsMapper.getWesternizationFromCulture(*majorityCulture) == 10;
	});
}

void V2::World::dropCores()
{
	// This function is used to drop EXTANT country cores over all (owned or not) provinces where they do not have primary/accepted culture dominance.
	// Exception 1: Province is on same continent as capital.
	// Exception 2: VN provinces out of scope are untouched.

	// Dead (EXTINCT) country cores will remain so something can be released, unless overridden via configuration.

	// This is quicker if we first build a country/culture cache and then check against it then iterate through
	// every province and do multiple unneeded checks.

	std::map<std::string, std::set<std::string>> cultureCache; // tag, accepted cultures cache
	std::set<std::string> deadCache;									  // dead countries where we need to preserve cores as they have no cultures.

	for (const auto& country: countries)
	{
		cultureCache[country.first] = country.second->getAcceptedCultures();
		if (!country.second->getPrimaryCulture().empty())
			cultureCache[country.first].insert(country.second->getPrimaryCulture());

		// Take heed - dead countries are both those that are bonafide dead as well as those that died during conversion.
		if (country.second->getProvinces().empty())
			deadCache.insert(country.first);
	}

	for (const auto& province: provinces | std::views::values)
		dropProvinceCores(*province, cultureCache, deadCache);
}

void V2::World::dropProvinceCores(Province& province,
	 const std::map<std::string, std::set<std::string>>& cultureCache,
	 const std::set<std::string>& deadCache) const
{
	if (province.getCores().empty()) // Don't waste time
		return;

	if (theConfiguration.isVN() && province.getEU4IDs().empty()) // do not touch out-of-scope provinces for VN!
		return;

	const auto dominantCulture = province.getDominantCulture();
	if (!dominantCulture) // Let's not drop anything if we don't know what should remain.
		return;

	std::set<std::string> survivingCores;
	for (const auto& core: province.getCores())
		if (isCoreSurviving(core, province, *dominantCulture, cultureCache, deadCache))
			survivingCores.insert(core);
	if (province.getHRECore())
		survivingCores.insert(*province.getHRECore());
	province.replaceCores(survivingCores);
}

bool V2::World::isCoreSurviving(const std::string& core,
	 const Province& province,
	 const std::string& dominantCulture,
	 const std::map<std::string, std::set<std::string>>& cultureCache,
	 const std::set<std::string>& deadCache) const
{
	// Dead countries take priority.
	if (deadCache.contains(core))
	{
		if (theConfiguration.getRemoveType() == Configuration::DEADCORES::AllCores)
			return false; // no dead ones, thank you.
		if (theConfiguration.getRemoveType() == Configuration::DEADCORES::LeaveAll)
			return true;
		// Otherwise, check for culture below as normal.
	}

	// We don't delete our owned cores on same continent.
	if (core == province.getOwner() && isOnCapitalContinent(core, province))
		return true;

	// If this province has core's (tag's) accepted culture, we can retain this core. Unrecognized cores are dropped.
	const auto& cacheItr = cultureCache.find(core);
	return cacheItr != cultureCache.end() && cacheItr->second.contains(dominantCulture);
}

bool V2::World::isOnCapitalContinent(const std::string& tag, const Province& province) const
{
	const auto& country = countries.find(tag);
	if (country == countries.end())
		return false;
	const auto& capital = provinces.find(country->second->getCapital());
	return capital != provinces.end() && province.getContinent() == capital->second->getContinent();
}

void V2::World::addAcceptedCultures(const EU4::Regions& eu4Regions)
{
	// Accepted cultures at this stage only contain neocultures (if > 0.15) and ex-primary culture if neoculture took over.
	// We will do a census among our full cores and add only those accepted cultures that are relevant to us, eu4 and cultural
	// unions be damned. Vic2 cultural unions are exceptions and WILL add accepted cultures.

	for (const auto& [tag, country]: countries)
	{
		if (country->getProvinces().empty())
			continue; // don't disturb the dead

		// First, the census. We don't census EU4/Vic2 territories.
		const auto& census = takeCensus(*country, true);
		if (!getTotalPopulation(census))
			continue;

		const auto& primaryCulture = country->getPrimaryCulture();
		const auto& cultureGroup = cultureGroupsMapper.getGroupForCulture(primaryCulture);
		if (!cultureGroup)
			continue;

		auto acceptedCultures = country->getAcceptedCultures();
		const auto& relevantCultures = getRelevantCultures(*country, census, *cultureGroup);
		acceptedCultures.insert(relevantCultures.begin(), relevantCultures.end());

		// Do we own any pops of primary culture? If not, swap prim for accepted and fall back.
		if (!census.contains(primaryCulture) || census.at(primaryCulture) == 0)
		{
			acceptedCultures.insert(primaryCulture);
			country->setPrimaryCulture("dummy");
		}

		// finally, for colonial nations, we need to ensure their overlord's mutated culture is accepted, to ease
		// cases where minority expulsion created monstrosities.
		if (!country->getColonyOverlord().empty())
			acceptOverlordCulture(*country, acceptedCultures, eu4Regions);

		country->setAcceptedCultures(acceptedCultures);
	}
}

std::map<std::string, long> V2::World::takeCensus(const Country& country, const bool coresOnly)
{
	std::map<std::string, long> census; // culture, population.
	for (const auto& province: country.getProvinces() | std::views::values)
	{
		if (coresOnly && !province->hasCore(country.getTag()))
			continue;

		const auto& pops = province->getPopsForOutput();
		if (!pops)
			continue;
		for (const auto& pop: pops->second)
			census[pop->getCulture()] += pop->getSize();
	}
	return census;
}

long V2::World::getTotalPopulation(const std::map<std::string, long>& census)
{
	long totalPopulation = 0;
	for (const auto& population: census | std::views::values)
		totalPopulation += population;
	return totalPopulation;
}

std::set<std::string> V2::World::getRelevantCultures(const Country& country,
	 const std::map<std::string, long>& census,
	 const mappers::CultureGroup& cultureGroup) const
{
	const auto totalPopulation = getTotalPopulation(census);
	std::set<std::string> relevantCultures;
	for (const auto& [culture, population]: census)
	{
		const auto threshold =
			 cultureGroup.containsCulture(culture) ? acceptedCultureThresholdsMapper.getSameGroup() : acceptedCultureThresholdsMapper.getForeignGroup();
		if (static_cast<double>(population) / totalPopulation >= threshold)
			relevantCultures.insert(culture);
	}

	// Now we look at vic2 cultural union exceptions.
	if (unionTagsMapper.isTagUnionfull(country.getTag()))
	{
		// We'll add all cultures from unions.txt that consider this tag its cultural union.
		const auto& unionCultures = culturalUnionMapper->getCulturesForCore(country.getTag());
		relevantCultures.insert(unionCultures.begin(), unionCultures.end());
	}

	relevantCultures.erase(country.getPrimaryCulture());
	return relevantCultures;
}

void V2::World::acceptOverlordCulture(const Country& colony, std::set<std::string>& acceptedCultures, const EU4::Regions& eu4Regions) const
{
	const auto& overlordItr = countries.find(colony.getColonyOverlord());
	if (overlordItr == countries.end())
	{
		Log(LogLevel::Warning) << colony.getTag() << " has an invalid overlord: " << colony.getColonyOverlord(); // huh
		return;
	}
	const auto& overlordSource = overlordItr->second->getSourceCountry();
	const auto& colonySource = colony.getSourceCountry();
	if (!overlordSource || !colonySource)
		return;

	const auto& overlordMutatedCulture = cultureMapper.cultureMatch(eu4Regions,
		 overlordSource->getPrimaryCulture(),
		 overlordSource->getReligion(),
		 colonySource->getCapital(),
		 colonySource->getTag());
	if (overlordMutatedCulture && colony.getPrimaryCulture() != *overlordMutatedCulture)
		acceptedCultures.insert(*overlordMutatedCulture);
}

void V2::World::modifyPrimaryAndAcceptedCultures()
{
	// Key to understanding - this entire function is relevant only for extreme edge cases
	// where africans or other minority pops colonized new world and had neocultures generated
	// in large numbers. All the other cultures that have proper mappings for new world
	// will skip the majority of this process.

	// We're strolling through country provinces and registering how much of the
	// population has been swapped with neocultures. This is a fuzzy process because
	// multiple cultures mutate into single neoculture and only in some places, in others
	// they can transform into different base vic2 cultures.
	// We're updating primary/accepted only for significant global neoculture population (>15%).
	for (const auto& country: countries | std::views::values)
	{
		if (country->getProvinces().empty())
			continue; // don't disturb the dead

		// for countries without neocultures, stop wasting time.
		// Yankee, americano or vinlander are NOT neocultures.
		std::map<std::string, std::string> generatedNeoCultures; // orig culture, neoculture mapping
		for (const auto& province: country->getProvinces() | std::views::values)
		{
			const auto& provinceNeoCultures = province->getGeneratedNeoCultures();
			generatedNeoCultures.insert(provinceNeoCultures.begin(), provinceNeoCultures.end());
		}
		if (generatedNeoCultures.empty())
			continue;

		acceptNeoCultures(*country, generatedNeoCultures);
	}
}

void V2::World::acceptNeoCultures(Country& country, const std::map<std::string, std::string>& generatedNeoCultures) const
{
	auto census = takeCensus(country, false);
	const auto neoCultureThreshold = acceptedCultureThresholdsMapper.getSameGroup() * getTotalPopulation(census);

	auto primV2Culture = country.getPrimaryCulture();
	auto accV2Cultures = country.getAcceptedCultures();

	// Was any of the original eu4 cultures that mutated into neocultures a source for our current prim/acc cultures?
	const auto& primIter = generatedNeoCultures.find(country.getEU4PrimaryCulture());
	if (primIter != generatedNeoCultures.end())
	{
		const auto& primNeoCulture = primIter->second;
		// is this our primary population now? Do we have modified pops overwhelming unmodified ones?
		if (census[primNeoCulture] > census[primV2Culture])
		{
			// accept the reality of change. This can also happen if a small motherland integrates a large colony.
			accV2Cultures.insert(primV2Culture);
			primV2Culture = primNeoCulture;
		}
		else if (census[primNeoCulture] > neoCultureThreshold)
		{
			// Well, at least it's an accepted culture now. This is very possible if the motherland
			// assimilated a small colony on conversion.
			accV2Cultures.insert(primNeoCulture);
		}
	}
	// Onto accepted cultures. This is simpler because we only add, no need to remove source cultures;
	// This is essentially like adding texans, americano or italoamericano to accepted cultures in usa.
	for (const auto& neoCulture: generatedNeoCultures | std::views::values)
	{
		const auto& censusItr = census.find(neoCulture);
		if (censusItr != census.end() && censusItr->second > neoCultureThreshold && neoCulture != primV2Culture)
			accV2Cultures.insert(neoCulture);
	}
	// store and done.
	country.setPrimaryCulture(primV2Culture);
	country.setAcceptedCultures(accV2Cultures);
}

void V2::World::transcribeNeoCultures()
{
	std::map<std::string, std::string> seenCultures;
	for (const auto& province: provinces | std::views::values)
	{
		auto seenNeoCultures = province->getGeneratedNeoCultures();
		for (const auto& seenNeoCulture: seenNeoCultures | std::views::values)
			seenCultures.emplace(seenNeoCulture, province->getSuperRegion());
	}
	Log(LogLevel::Info) << "\tLocated " << seenCultures.size() << " new species.";
	for (const auto& culture: seenCultures)
	{
		auto workString = culture.first;
		// drop _culture
		auto position = workString.find("_culture");
		workString = workString.substr(0, position);

		position = workString.find("_" + culture.second);
		const auto cultureBit = workString.substr(0, position);
		const auto regionBit = culture.second + "_adj";

		auto localizationLine = culture.first + ";";
		localizationLine += combineNames(regionLocalizations.getEnglishFor(cultureBit), regionLocalizations.getEnglishFor(regionBit)) + ";";
		localizationLine += combineNames(regionLocalizations.getFrenchFor(cultureBit), regionLocalizations.getFrenchFor(regionBit)) + ";";
		localizationLine += combineNames(regionLocalizations.getGermanFor(cultureBit), regionLocalizations.getGermanFor(regionBit)) + ";;";
		localizationLine += combineNames(regionLocalizations.getSpanishFor(cultureBit), regionLocalizations.getSpanishFor(regionBit)) + ";;;;;;;;;X";

		neoCultureLocalizations.insert(localizationLine);
	}
}

std::string V2::World::combineNames(const std::optional<std::string>& cultureName, const std::optional<std::string>& regionAdjective)
{
	return (cultureName ? *cultureName + " " : "") + regionAdjective.value_or("");
}


void V2::World::importProvinces()
{
	const auto provinceFileNames = discoverProvinceFilenames();
	for (const auto& provinceFileName: provinceFileNames)
	{
		if (provinceFileName.extension() != ".txt")
			continue;
		if (provinceFileName.filename().string().find('~') != std::string::npos)
			continue;
		auto newProvince = std::make_shared<Province>(provinceFileName, climateMapper, terrainDataMapper, provinceNameParser, navalBaseMapper);
		provinces.insert(std::make_pair(newProvince->getID(), newProvince));
	}

	if (theConfiguration.getRandomiseRgos())
	{
		shuffleRgos();
	}
}

std::set<std::filesystem::path> V2::World::discoverProvinceFilenames()
{
	std::set<std::filesystem::path> provinceFilenames;
	if (commonItems::DoesFolderExist("blankMod/output/history/provinces"))
	{
		provinceFilenames = commonItems::GetAllFilesInFolderRecursive("blankMod/output/history/provinces");
	}
	if (provinceFilenames.empty())
	{
		provinceFilenames = commonItems::GetAllFilesInFolderRecursive(theConfiguration.getVic2Path() / "history/provinces");
	}

	return provinceFilenames;
}

void V2::World::shuffleRgos()
{
	if (bucketShuffler.empty())
	{
		Log(LogLevel::Warning) << "No valid buckets defined, skipping RGO randomisation.";
		return;
	}

	Log(LogLevel::Info) << "Shuffling RGOs in provinces.";
	for (auto& prov: provinces)
	{
		bucketShuffler.putInBucket(prov.second);
	}
	bucketShuffler.shuffle();
}


void V2::World::importDefaultPops()
{
	totalWorldPopulation = 0;
	std::filesystem::path popsFolder;

	if (theConfiguration.isHpmEnabled())
	{
		popsFolder = theConfiguration.getVic2Path() / "history/pops/1836.1.1";
	}
	else
	{
		popsFolder = "blankMod/output/history/pops/1836.1.1";
	}
	auto filenames = commonItems::GetAllFilesInFolder(popsFolder);

	Log(LogLevel::Info) << "Parsing minority pops mappings";

	for (const auto& filename: filenames)
	{
		importPopsFromFile(filename);
	}
}

void V2::World::importPopsFromFile(const std::filesystem::path& filename)
{
	std::list<int> popProvinces;
	std::filesystem::path popsFolder;

	if (theConfiguration.isHpmEnabled())
	{
		popsFolder = theConfiguration.getVic2Path() / "history/pops/1836.1.1";
	}
	else
	{
		// We are using our own defaults instead of vanilla source because it was modded with cultural minorities.
		popsFolder = "blankMod/output/history/pops/1836.1.1";
	}
	const mappers::PopMapper popMapper(popsFolder / filename);

	for (const auto& [provinceID, popDetails]: popMapper.getProvincePops())
	{
		popProvinces.push_back(provinceID);

		importPopsFromProvince(provinceID, popDetails);
	}
	popRegions.insert(std::make_pair(filename.string(), popProvinces));
}

void V2::World::importPopsFromProvince(const int provinceID, const std::vector<mappers::PopDetails>& popsDetails)
{
	auto provincePopulation = 0;
	auto provinceSlavePopulation = 0;

	auto province = provinces.find(provinceID);
	if (province == provinces.end())
	{
		Log(LogLevel::Warning) << "Could not find province " << provinceID << " for original pops.";
		return;
	}

	for (const auto& popDetails: popsDetails)
	{
		const auto newPop = std::make_shared<Pop>(popDetails);
		// Blank a copy, as the original may end up in the output as it is.
		if (const auto minorityPop = std::make_shared<Pop>(popDetails); minorityPopMapper.blankMajorityFromMinority(*minorityPop))
		{
			// If the pop we loaded had minority elements, their majority elements are now blank.
			// Ie. We've removed yankee from mormons, and we'll fill them later dynamically to become <majority_culture> mormons.
			province->second->addMinorityPop(minorityPop);
		}
		province->second->addVanillaPop(newPop);

		totalWorldPopulation += newPop->getSize();
		provincePopulation += newPop->getSize();
		if (newPop->isSlavePop())
			provinceSlavePopulation += newPop->getSize();
	}

	if (provincePopulation == 0)
		return;
	province->second->setSlaveProportion(1.0 * provinceSlavePopulation / provincePopulation);
}

void V2::World::importPotentialCountries()
{
	potentialCountries.clear();
	dynamicCountries.clear();

	std::ifstream v2CountriesInput;
	std::vector<std::filesystem::path> countriesFiles;
	if (theConfiguration.isHpmEnabled())
		countriesFiles.emplace_back(theConfiguration.getVic2Path() / "common/countries.txt");
	countriesFiles.emplace_back("blankMod/output/common/countries.txt");

	for (const auto& countriesFile: countriesFiles)
	{
		v2CountriesInput.open(countriesFile);
		if (!v2CountriesInput.is_open())
			throw std::runtime_error("Could not open " + countriesFile.string() + ". The converter may be corrupted, try downloading it again.");

		auto dynamicSection = false;
		while (!v2CountriesInput.eof())
		{
			std::string line;
			getline(v2CountriesInput, line);

			if (line[0] == '#' || line.size() < 3)
				continue;
			if (line.substr(0, 12) == "dynamic_tags")
			{
				dynamicSection = true;
				continue;
			}
			importPotentialCountry(line, dynamicSection);
		}
		v2CountriesInput.close();
	}
}

void V2::World::importPotentialCountry(const std::string& line, bool dynamicCountry)
{
	auto tag = line.substr(0, 3);


	if (!potentialCountries.contains(tag))
	{
		if (theConfiguration.isHpmEnabled() && (tag == "PAN" || tag == "PHI"))
			return;

		auto newCountry = std::make_shared<Country>(line, dynamicCountry, partyNameMapper, partyTypeMapper);
		potentialCountries.insert(std::make_pair(tag, newCountry));
		if (dynamicCountry && !dynamicCountries.contains(tag))
		{
			dynamicCountries.insert(std::make_pair(tag, newCountry));
		}
	}
}

void V2::World::initializeCultureMappers()
{
	Log(LogLevel::Info) << "Parsing culture mappings.";
	cultureMapper.loadFile("configurables/culture_map.txt");

	Log(LogLevel::Info) << "Parsing slave culture mappings.";
	slaveCultureMapper.loadFile("configurables/culture_map_slaves.txt");

	cultureGroupsMapper.initForV2();
}

void V2::World::convertCountries(const EU4::World& sourceWorld, const mappers::IdeaEffectMapper& ideaEffectMapper)
{
	initializeCountries(sourceWorld, ideaEffectMapper);
	Log(LogLevel::Info) << "-> Converting National Values";
	convertNationalValues();
	Log(LogLevel::Info) << "-> Converting Prestige";
	convertPrestige();
	Log(LogLevel::Info) << "-> Adding Potential Countries";
	addAllPotentialCountries();
}

void V2::World::initializeCountries(const EU4::World& sourceWorld, const mappers::IdeaEffectMapper& ideaEffectMapper)
{
	for (const auto& sourceCountry: sourceWorld.getCountries())
	{
		const auto& V2Tag = countryMapper.getV2Tag(sourceCountry.first);
		if (!V2Tag)
			throw std::runtime_error("EU4 tag " + sourceCountry.first + " is unmapped and cannot be converted.");

		auto destCountry = createOrLocateCountry(*V2Tag, *sourceCountry.second);

		destCountry->initFromEU4Country(sourceWorld.getRegions(),
			 sourceCountry.second,
			 techSchoolMapper,
			 cultureMapper,
			 ideaEffectMapper,
			 religionMapper,
			 provinceMapper,
			 governmentMapper,
			 countryMapper);

		countries.insert(std::make_pair(*V2Tag, destCountry));
	}
}

std::shared_ptr<V2::Country> V2::World::createOrLocateCountry(const std::string& V2Tag, const EU4::Country& sourceCountry)
{
	std::shared_ptr<Country> destCountry;

	const auto& potentialCountry = potentialCountries.find(V2Tag);
	if (potentialCountry == potentialCountries.end())
	{
		auto countryFileName = sourceCountry.getName() + ".txt";
		destCountry = std::make_shared<Country>(V2Tag, countryFileName, partyNameMapper, partyTypeMapper);
	}
	else
	{
		destCountry = potentialCountry->second;
	}
	return destCountry;
}

bool scoresSorter(const std::pair<std::shared_ptr<V2::Country>, double>& first, const std::pair<std::shared_ptr<V2::Country>, double>& second)
{
	return first.second > second.second;
}

void V2::World::convertNationalValues()
{
	// set national values
	std::list<std::pair<std::shared_ptr<Country>, double>> libertyCountries;
	std::list<std::pair<std::shared_ptr<Country>, double>> equalityCountries;
	std::set<std::shared_ptr<Country>> countriesToSet;
	for (const auto& country: countries)
	{
		auto nvScores = country.second->getNationalValueScores();

		if (nvScores.liberty > nvScores.order)
		{
			libertyCountries.emplace_back(std::make_pair(country.second, nvScores.liberty));
		}
		if (nvScores.equality > nvScores.order && nvScores.equality > nvScores.liberty)
		{
			equalityCountries.emplace_back(std::make_pair(country.second, nvScores.equality));
		}
		countriesToSet.insert(country.second);
	}
	equalityCountries.sort(scoresSorter);

	libertyCountries.sort(scoresSorter);

	// hardcoded so 5 countries will get to be equality oriented. Not really worth the trouble to put in a config file.
	assignNationalValue("nv_equality", equalityCountries, MAX_EQUALITY_COUNTRIES, countriesToSet);
	// also hardcoded to 20 countries.
	assignNationalValue("nv_liberty", libertyCountries, MAX_LIBERTY_COUNTRIES, countriesToSet);

	// The rest will default anyway.

	// Mod NVs override base game
	if (theConfiguration.isHpmEnabled())
	{
		for (const auto& [unused, country]: countries)
		{
			country->setHpmNationalValues();
		}
	}
}

void V2::World::assignNationalValue(const std::string& nationalValue,
	 const std::list<std::pair<std::shared_ptr<Country>, double>>& candidates,
	 int countriesLeft,
	 std::set<std::shared_ptr<Country>>& countriesToSet)
{
	for (const auto& country: candidates | std::views::keys)
	{
		if (countriesLeft < 1)
			break;
		if (countriesToSet.erase(country) > 0)
		{
			country->setNationalValue(nationalValue);
			countriesLeft--;
		}
	}
}

void V2::World::convertPrestige()
{
	Log(LogLevel::Info) << "-> Setting prestige";

	double highestScore = 0;
	for (const auto& country: countries)
	{
		double score = 0;
		auto srcCountry = country.second->getSourceCountry();
		if (srcCountry)
			score = srcCountry->getScore();
		if (score > highestScore)
			highestScore = score;
	}

	for (const auto& country: countries)
	{
		double score = 0;
		double prestige = 0;
		auto srcCountry = country.second->getSourceCountry();
		if (srcCountry)
			score = srcCountry->getScore();
		if (highestScore > 0)
			prestige = score / highestScore * 50.0;
		country.second->addPrestige(prestige);
	}
}

void V2::World::addAllPotentialCountries()
{
	// ALL potential countries should be output to the file, otherwise some things don't get initialized right when loading Vic2
	for (const auto& potentialCountry: potentialCountries)
	{
		const auto& countryItr = countries.find(potentialCountry.first);
		if (countryItr == countries.end())
		{
			// Note: This is a dead country.
			potentialCountry.second->initFromHistory(unreleasablesMapper, partyNameMapper, partyTypeMapper);
			countries.insert(make_pair(potentialCountry.first, potentialCountry.second));
		}
	}
}

unsigned int V2::World::countCivilizedNations() const
{
	unsigned int numPotentialGPs = 0;
	for (const auto& country: countries)
	{
		auto states = country.second->getStates();
		if (country.second->isCivilized() && states.size() > 1)
		{
			numPotentialGPs++;
		}
	}

	return numPotentialGPs;
}

void V2::World::convertProvinces(const EU4::World& sourceWorld, const mappers::TechGroupsMapper& techGroupsMapper, const EU4::Regions& eu4Regions)
{
	std::optional<std::string> v2HreTag;
	if (const auto& eu4HreTag = sourceWorld.getShatteredHreTag(); eu4HreTag)
	{
		v2HreTag = countryMapper.getV2Tag(*eu4HreTag);
	}

	for (const auto& [provinceID, province]: provinces)
	{
		const auto& eu4ProvinceNumbers = provinceMapper.getEU4ProvinceNumbers(provinceID);

		// This is an override for VN. Province logic there for provinces out of scope (and without mappings) is different.
		// We'll be using default, historical HPM data for those. There will be no determining province ownership or similar.
		// This does assume all provinces *inside* scope are 100% mapped and no errors.
		if (eu4ProvinceNumbers.empty() && theConfiguration.isVN())
		{
			// If there is no such country, it's historically uncolonized and we need not bother.
			if (const auto& ownerCountry = countries.find(province->getOwner()); ownerCountry != countries.end())
				ownerCountry->second->addProvince(province);
			continue; // Forget processing, move on to next province.
		}

		if (!isMappingValid(*province, eu4ProvinceNumbers) || !assignOwnership(*province, eu4ProvinceNumbers, sourceWorld))
		{
			// Buggy mapping or probably un-colonized province; blank it and leave it to defaults.
			province->sterilizeProvince();
			continue;
		}

		const auto& ownerCountry = countries.find(province->getOwner());
		if (ownerCountry == countries.end())
		{
			Log(LogLevel::Warning) << "Province " << provinceID << " owner " << province->getOwner() << " has no country.";
			continue;
		}
		if (isAfricaResettable(*ownerCountry->second, eu4ProvinceNumbers, techGroupsMapper, sourceWorld))
		{
			province->sterilizeProvince();
			continue;
		}

		ownerCountry->second->addProvince(province);

		province->convertFromOldProvince(getProvinceSources(eu4ProvinceNumbers, sourceWorld),
			 sourceWorld.getCountries(),
			 sourceWorld.getRegions(),
			 cultureMapper,
			 slaveCultureMapper,
			 continentsMapper,
			 religionMapper,
			 countryMapper,
			 provinceMapper,
			 sourceWorld.decentralizedHRE(),
			 v2HreTag);
	}
}

std::vector<std::shared_ptr<EU4::Province>> V2::World::getProvinceSources(const std::set<int>& eu4ProvinceNumbers, const EU4::World& sourceWorld)
{
	// We're ALLOWING foreign sources so that we get mixed populations on borders.
	std::vector<std::shared_ptr<EU4::Province>> provinceSources;
	for (const auto& eu4ProvinceID: eu4ProvinceNumbers)
		provinceSources.emplace_back(sourceWorld.getProvince(eu4ProvinceID));
	return provinceSources;
}

bool V2::World::isMappingValid(const Province& province, const std::set<int>& eu4ProvinceNumbers)
{
	if (eu4ProvinceNumbers.empty())
	{
		Log(LogLevel::Warning) << "No mappings found for V2 province " << province.getID() << " (" << province.getName() << ")";
		return false;
	}
	if (eu4ProvinceNumbers.contains(0))
	{
		Log(LogLevel::Warning) << "Invalid mapping found for V2 province " << province.getID() << " (" << province.getName() << ")";
		return false;
	}
	return true;
}

bool V2::World::assignOwnership(Province& province, const std::set<int>& eu4ProvinceNumbers, const EU4::World& sourceWorld) const
{
	const auto& eu4Owner = determineProvinceOwnership(eu4ProvinceNumbers, sourceWorld);
	if (!eu4Owner)
		return false;
	// For controller we're FAR less picky. Scroll through the provinces and see if anyone has majority.
	const auto& eu4Controller = determineProvinceControllership(eu4ProvinceNumbers, sourceWorld);

	// Remap owner to something V2 can understand
	const auto& owner = countryMapper.getV2Tag(*eu4Owner);
	if (!owner)
		throw std::runtime_error("Error mapping EU4 province owner " + *eu4Owner + " to a Vic2 tag! (V2 Province " + std::to_string(province.getID()) + ")");
	const auto& controller = eu4Controller ? countryMapper.getV2Tag(*eu4Controller) : std::nullopt;

	province.setOwner(*owner);
	province.setController(controller.value_or(*owner)); // there may be no controller, or it was annexed but not purged from foreign provinces.
	return true;
}

bool V2::World::isAfricaResettable(const Country& owner,
	 const std::set<int>& eu4ProvinceNumbers,
	 const mappers::TechGroupsMapper& techGroupsMapper,
	 const EU4::World& sourceWorld) const
{
	if (theConfiguration.getAfricaReset() != Configuration::AFRICARESET::ResetAfrica)
		return false;
	if (!africaResetMapper.isTechResettable(techGroupsMapper.getWesternizationFromTechGroup(owner.getSourceCountry()->getTechGroup())))
		return false;

	// A single match will trip the province into sterilization.
	return std::ranges::any_of(eu4ProvinceNumbers, [this, &sourceWorld](const int eu4ProvinceID) {
		// Wastelands have no owner, and often no area or region either.
		if (sourceWorld.getProvince(eu4ProvinceID)->getOwnerString().empty())
			return false;

		const auto& eu4Regions = sourceWorld.getRegions();
		const auto& areaName = eu4Regions.getParentAreaName(eu4ProvinceID);
		const auto& regionName = eu4Regions.getParentRegionName(eu4ProvinceID);
		const auto& superRegionName = eu4Regions.getParentSuperRegionName(eu4ProvinceID);
		if (!areaName || !regionName || !superRegionName)
			return false;
		return africaResetMapper.isRegionResettable(*areaName) || africaResetMapper.isRegionResettable(*regionName) ||
				 africaResetMapper.isRegionResettable(*superRegionName);
	});
}

std::optional<std::string> V2::World::determineProvinceOwnership(const std::set<int>& eu4ProvinceNumbers, const EU4::World& sourceWorld) const
{
	// determine ownership by province development.
	std::map<std::string, std::vector<std::shared_ptr<EU4::Province>>> theClaims; // tag, claimed provinces
	std::map<std::string, int> development;													// tag, development
	std::map<std::string, int> tax;																// tag, tax

	for (auto eu4ProvinceID: eu4ProvinceNumbers)
	{
		const auto& eu4province = sourceWorld.getProvince(eu4ProvinceID);
		auto ownerTag = eu4province->getOwnerString();
		if (ownerTag.empty())
			continue; // Don't touch un-colonized provinces.
		theClaims[ownerTag].push_back(eu4province);
		development[ownerTag] += lround(eu4province->getTotalDevelopment());
		tax[ownerTag] += lround(eu4province->getBaseTax());
	}
	// Let's see who the lucky winner is.
	std::string winner;
	auto maxDev = 0;
	auto maxTax = 0;
	for (const auto& [tag, share]: development)
	{
		if (share > maxDev)
		{
			winner = tag;
			maxDev = share;
			maxTax = tax[tag];
		}
		else if (share == maxDev)
		{
			// We have a tie
			if (tax[tag] > maxTax)
			{
				winner = tag;
				maxTax = tax[tag];
			}
			else if (tax[tag] == maxTax && hasFullCore(theClaims[tag]))
			{
				// It's a full core of someone. Might as well take it. Will not resolve further ties, thank you.
				winner = tag;
			}
		}
	}
	if (winner.empty())
		return std::nullopt;
	return std::move(winner);
}

bool V2::World::hasFullCore(const std::vector<std::shared_ptr<EU4::Province>>& claims)
{
	return std::ranges::any_of(claims, [](const std::shared_ptr<EU4::Province>& claim) {
		return !claim->isTerritorialCore();
	});
}

std::optional<std::string> V2::World::determineProvinceControllership(const std::set<int>& eu4ProvinceNumbers, const EU4::World& sourceWorld)
{
	// determine ownership by pure numbers. Errors due to equal numbers can be assigned to war uncertainty and fog of war. *shrug*
	std::map<std::string, std::vector<int>> theClaims; // tag, claimed provinces

	for (auto eu4ProvinceID: eu4ProvinceNumbers)
	{
		const auto& eu4province = sourceWorld.getProvince(eu4ProvinceID);
		auto controllerTag = eu4province->getControllerString();
		if (controllerTag.empty())
			continue; // Don't touch un-colonized provinces.
		theClaims[controllerTag].push_back(eu4ProvinceID);
	}
	// Let's see who the lucky winner is.
	std::string winner;
	unsigned int maxCount = 0;
	for (const auto& tag: theClaims)
	{
		if (tag.second.size() > maxCount)
		{
			maxCount = static_cast<int>(tag.second.size());
			winner = tag.first;
		}
	}
	if (winner.empty())
		return std::nullopt;
	return std::move(winner);
}

void V2::World::setupStates()
{
	std::set<int> provinceInState;

	for (const auto& [provId, province]: provinces)
	{
		auto owner = province->getOwner();
		if (owner.empty() || provinceInState.contains(provId))
			continue;

		// We are breaking states apart according to colonial status. This is so primitives can retain
		// their full states next to colonizers who have colonial provinces in the same state.
		// This ALSO means multiple naval bases within apparently single state.
		auto isColony = province->isColony();
		auto newState = std::make_shared<State>(stateId, province);
		newState->setColonial(isColony);
		stateId++;

		provinceInState.insert(provId);

		for (const auto& neighbor: getStateNeighbors(*province))
		{
			if (!provinceInState.contains(neighbor->getID()))
			{
				newState->addProvince(neighbor);
				provinceInState.insert(neighbor->getID());
			}
		}
		newState->rebuildNavalBase();
		const auto& iter2 = countries.find(owner);
		if (iter2 != countries.end())
		{
			iter2->second->addState(newState, portProvincesMapper);
		}
	}
}

std::vector<std::shared_ptr<V2::Province>> V2::World::getStateNeighbors(const Province& province) const
{
	std::vector<std::shared_ptr<Province>> neighbors;
	for (const auto& neighborID: stateMapper.getAllProvincesInState(province.getID()))
	{
		const auto& neighborItr = provinces.find(neighborID);
		if (neighborItr == provinces.end() || neighborID == province.getID())
			continue;
		if (province.getOwner() == neighborItr->second->getOwner() && province.isColony() == neighborItr->second->isColony())
			neighbors.push_back(neighborItr->second);
	}
	return neighbors;
}

void V2::World::convertUncivReforms(const EU4::World& sourceWorld, const mappers::TechGroupsMapper& techGroupsMapper)
{
	// tech group
	auto techGroupAlgorithm = CIV_ALGORITHM::newer;
	double topTech = 0;
	auto topInstitutions = 0;
	const auto version18 = GameVersion("1.18.0");

	if (sourceWorld.getVersion() >= version18)
	{
		// Find global max tech and institutions embraced. An advanced microstate doesn't make everyone else backward.

		for (const auto& country: sourceWorld.getCountries())
		{
			if (!countryRanks.isMajor(country.first))
				continue;
			const auto totalTechs = country.second->getMilTech() + country.second->getAdmTech() + country.second->getDipTech();
			if (totalTechs > topTech)
				topTech = totalTechs;
			const auto currInstitutions = country.second->numEmbracedInstitutions();
			if (currInstitutions > topInstitutions)
				topInstitutions = currInstitutions;
		}
	}
	else
	{
		// Hardcoded for best monolithic experience.
		topTech = 96;
		topInstitutions = 7;
		techGroupAlgorithm = CIV_ALGORITHM::older;
	}

	for (const auto& country: countries)
	{
		country.second->convertUncivReforms(techGroupAlgorithm, topTech, topInstitutions, techGroupsMapper);
	}

	convertLandlessReforms();
}

void V2::World::convertLandlessReforms()
{
	// inherit civilization level for landless countries from their capital's owner
	for (const auto& country: countries)
	{
		if (!country.second->getProvinces().empty())
			continue;
		const auto capitalID = country.second->getCapital();
		if (capitalID == 0)
			continue;
		const auto& capital = getProvince(capitalID);
		if (!capital)
			continue;
		std::string capOwnerTag = capital->getOwner();
		std::shared_ptr<Country> capOwner = getCountry(capOwnerTag);
		if (!capOwner)
			continue;
		country.second->convertLandlessReforms(*capOwner);
	}
}

void V2::World::convertTechs()
{
	const helpers::TechValues techValues(countries, countryRanks, techDefinesMapper);

	for (const auto& country: countries)
	{
		if (helpers::TechValues::isValidCountryForTechConversion(*country.second))
		{
			const auto armyScore = techValues.getNormalizedArmyTech(*country.second->getSourceCountry());
			const auto navyScore = techValues.getNormalizedNavyTech(*country.second->getSourceCountry());
			const auto cultureScore = techValues.getNormalizedCultureTech(*country.second->getSourceCountry());
			const auto industryScore = techValues.getNormalizedIndustryTech(*country.second->getSourceCountry());
			const auto commerceScore = techValues.getNormalizedCommerceTech(*country.second->getSourceCountry());
			country.second->setTechs(startingTechMapper, startingInventionMapper, armyScore, navyScore, cultureScore, industryScore, commerceScore);
		}
	}
}


void V2::World::allocateFactories(const EU4::World& sourceWorld)
{
	auto weightedCountries = weighIndustries(sourceWorld);
	if (weightedCountries.empty())
	{
		Log(LogLevel::Warning) << "No countries are able to accept factories? What's the state of tech in this world?";
		return;
	}

	const auto totalIndWeight = restrictIndustries(weightedCountries);
	if (totalIndWeight == 0.0)
	{
		Log(LogLevel::Warning) << "No factories for anyone! Industry levels are too unified - are you converting a starting date?";
		return;
	}

	// remove nations that won't have enough industrial score for even one factory
	auto factoryList = factoryTypeMapper.buildFactories();
	while (lround(weightedCountries.begin()->first / totalIndWeight * static_cast<double>(factoryList.size())) < 1.0)
	{
		weightedCountries.pop_front();
		if (weightedCountries.empty())
		{
			Log(LogLevel::Warning) << "These are all primitives! No factories for anyone!";
			return;
		}
	}

	// determine how many factories each eligible nation gets
	std::vector<std::pair<int, std::shared_ptr<Country>>> factoryCounts;
	for (const auto& country: weightedCountries)
	{
		int factories = lround(country.first / totalIndWeight * static_cast<double>(factoryList.size()));
		factoryCounts.emplace_back(std::pair<int, std::shared_ptr<Country>>(factories, country.second));
	}

	distributeFactories(factoryCounts, factoryList);
}

std::deque<std::pair<double, std::shared_ptr<V2::Country>>> V2::World::weighIndustries(const EU4::World& sourceWorld) const
{
	// determine average production tech
	double admMean = 0;
	auto num = 1;
	double topInstitutions = 0;
	double provinceMean = 0;
	std::map<std::string, double> institutions; // eu4 tag/institutions.

	for (const auto& country: sourceWorld.getCountries())
	{
		if (country.second->getProvinces().empty())
			continue;

		const auto admTech = country.second->getAdmTech();
		const auto provinceTotal = country.second->getProvinces().size();
		admMean += (admTech - admMean) / num;
		provinceMean += (static_cast<double>(provinceTotal) - provinceMean) / num;
		++num;

		const auto currInstitutions = country.second->numEmbracedInstitutions();
		institutions.emplace(country.first, static_cast<double>(currInstitutions));
		if (currInstitutions > topInstitutions)
			topInstitutions = currInstitutions;
	}

	// give all extant civilized nations an industrial score
	std::deque<std::pair<double, std::shared_ptr<Country>>> weightedCountries;
	for (const auto& country: countries | std::views::values)
	{
		if (!canIndustrialize(*country))
			continue;

		// modified manufactory weight follows diminishing returns curve y = x^(3/4)+log((x^2)/5+1)
		const auto& sourceCountry = country->getSourceCountry();
		const auto manuCount = sourceCountry->getManufactoryCount();
		const auto manuWeight = pow(manuCount, 0.75) + log1p(static_cast<double>(pow(manuCount, 2)) / 5.0);
		const auto manuDensity = sourceCountry->getManufactoryDensity();

		auto industryWeight = (sourceCountry->getAdmTech() - admMean) * 5; // above-average admin
		industryWeight += manuWeight * manuDensity;								 // many and dense manufactories
		if (const auto& institutionItr = institutions.find(sourceCountry->getTag()); institutionItr != institutions.end())
			industryWeight += (institutionItr->second - topInstitutions) * 10.0;								// not lagging in institutions
		industryWeight += (static_cast<double>(country->getProvinces().size()) - provinceMean) / 10; // above-average country size.
		industryWeight *= country->getIndustryFactor();

		// having one manufactory and average tech is not enough; you must have more than one, or above-average tech
		if (industryWeight > 1.0)
			weightedCountries.emplace_back(industryWeight, country);
	}

	sort(weightedCountries.begin(),
		 weightedCountries.end(),
		 [](const std::pair<double, std::shared_ptr<Country>>& country1, const std::pair<double, std::shared_ptr<Country>>& country2) {
			 return country1.first > country2.first;
		 });
	return weightedCountries;
}

bool V2::World::canIndustrialize(const Country& country)
{
	// ignore countries set to have no industry.
	return country.isCivilized() && country.getSourceCountry() && !country.getProvinces().empty() && country.getIndustryFactor() > 0;
}

double V2::World::restrictIndustries(std::deque<std::pair<double, std::shared_ptr<Country>>>& weightedCountries)
{
	// allow a maximum of 16 (plus any tied at sixteenth place) countries to receive factories
	std::deque<std::pair<double, std::shared_ptr<Country>>> restrictCountries;
	auto threshold = 1.0;
	auto totalIndWeight = 0.0;
	for (const auto& country: weightedCountries)
	{
		if (restrictCountries.size() > 15 && country.first < threshold - FLT_EPSILON)
			break;

		restrictCountries.push_back(country); // preserve sort
		totalIndWeight += country.first;
		threshold = country.first;
	}
	weightedCountries.swap(restrictCountries);
	return totalIndWeight;
}

void V2::World::distributeFactories(std::vector<std::pair<int, std::shared_ptr<Country>>>& factoryCounts, std::deque<std::shared_ptr<Factory>>& factoryList)
{
	auto lastReceptiveCountry = std::prev(factoryCounts.end());
	auto citr = factoryCounts.begin();
	while (!factoryList.empty())
	{
		const auto accepted = citr->first > 0 && placeFactory(*citr->second, factoryList);
		if (accepted)
		{
			--(citr->first);
			lastReceptiveCountry = citr;
		}
		else if (citr == lastReceptiveCountry)
		{
			break;
		}
		if (++citr == factoryCounts.end())
		{
			citr = factoryCounts.begin(); // loop around to beginning
		}
	}
}

bool V2::World::placeFactory(Country& country, std::deque<std::shared_ptr<Factory>>& factoryList)
{
	for (auto factoryItr = factoryList.begin(); factoryItr != factoryList.end(); ++factoryItr)
	{
		if (country.addFactory(*factoryItr))
		{
			factoryList.erase(factoryItr);
			return true;
		}
	}
	return false;
}

void V2::World::setupPops(const EU4::World& sourceWorld)
{
	const auto my_totalWorldPopulation = totalWorldPopulation; // Extreme will redistribute vanilla pops.
	auto totalProvinceWeight = 0.0;
	for (const auto& [countryID, country]: countries)
		for (const auto& [provinceID, province]: country->getProvinces())
			totalProvinceWeight += province->getProvinceWeight();
	const auto popWeightRatio = my_totalWorldPopulation / totalProvinceWeight; // This is relevant only for extreme reshaping.
	mappers::CustomPopShaping popMapper;													// For Custom Pop Shaping

	CIV_ALGORITHM popAlgorithm;
	const auto version12 = GameVersion("1.12.0");
	if (sourceWorld.getVersion() >= version12)
	{
		popAlgorithm = CIV_ALGORITHM::newer;
	}
	else
	{
		popAlgorithm = CIV_ALGORITHM::older;
	}

	if (theConfiguration.getPopShaping() == Configuration::POPSHAPES::Custom)
	{
		popMapper.loadFile("configurables/pop_shaping.txt");
	}
	for (const auto& country: countries)
		country.second->setupPops(popWeightRatio, popAlgorithm, provinceMapper, popMapper);

	Log(LogLevel::Info) << "Vanilla world population: " << totalWorldPopulation;
	if (theConfiguration.getPopShaping() == Configuration::POPSHAPES::Extreme || theConfiguration.getPopShaping() == Configuration::POPSHAPES::Custom)
	{
		Log(LogLevel::Info) << "\tTotal world weight sum: " << totalProvinceWeight << " (dev + buildings)";
		Log(LogLevel::Info) << "\tPopulation per weight point is: " << my_totalWorldPopulation << " / " << totalProvinceWeight << " = " << popWeightRatio;
	}
	long newTotalPopulation = 0;
	for (const auto& province: provinces)
		newTotalPopulation += province.second->getTotalPopulation();
	Log(LogLevel::Info) << "New total world population: " << newTotalPopulation;
}

void V2::World::addUnions(bool hreDecentralized, const std::shared_ptr<Country>& emperor)
{
	if (theConfiguration.getCoreHandling() == Configuration::COREHANDLES::DropAll)
		return;

	Log(LogLevel::Info) << "Distributing national and cultural union cores.";
	std::shared_ptr<mappers::CultureGroup> emperorCultureGroup;
	if (emperor)
		emperorCultureGroup = cultureGroupsMapper.getGroupForCulture(emperor->getPrimaryCulture());

	for (const auto& province: provinces | std::views::values)
	{
		if (theConfiguration.isVN() && province->getEU4IDs().empty())
			continue; // Don't touch OOS VN provinces.
		if (province->wasColony())
			continue;

		for (const auto& culture: province->getCulturesOverThreshold(0.5))
		{
			const auto imperialCulture = hreDecentralized && emperorCultureGroup && emperorCultureGroup->containsCulture(culture);
			addUnionCores(*province, culture, imperialCulture);
		}
	}
}

void V2::World::addUnionCores(Province& province, const std::string& culture, const bool imperialCulture) const
{
	if (theConfiguration.getCoreHandling() != Configuration::COREHANDLES::DropUnions && !imperialCulture)
		for (const auto& core: culturalUnionMapper->getCoresForCulture(culture))
			province.addCore(core);

	if (theConfiguration.getCoreHandling() != Configuration::COREHANDLES::DropNational)
		for (const auto& core: culturalNationalitiesMapper->getCoresForCulture(culture))
			province.addCore(core);
}

void V2::World::decentralizeHRE(bool hreDecentralized, const std::shared_ptr<Country>& emperor)
{
	if (!hreDecentralized || !emperor)
		return;
	if (const auto& cultureGroup = cultureGroupsMapper.getGroupForCulture(emperor->getPrimaryCulture()); cultureGroup)
		cultureGroup->clearUnionTag();
}

std::shared_ptr<V2::Country> V2::World::getHreEmperor() const
{
	for (const auto& [unused, country]: countries)
	{
		if (country->isEmperorHRE())
			return country;
	}
	return nullptr;
}


void V2::World::convertArmies()
{
	// convert leaders and armies
	for (const auto& country: countries)
	{
		country.second->convertLeaders(leaderTraitMapper);
		country.second->convertArmies(regimentCostsMapper, provinces, portProvincesMapper, provinceMapper);
	}
}

void V2::World::convertWars(const EU4::World& sourceWorld)
{
	for (const auto& eu4War: sourceWorld.getWars())
	{
		War newWar;
		if (newWar.loadWar(eu4War, warGoalMapper, provinceMapper, countryMapper, countries))
		{
			wars.push_back(newWar);
		}
		else
		{
			Log(LogLevel::Warning) << "Failed to transcribe war: " << eu4War.getName();
		}
	}
}

void V2::World::output(const commonItems::ConverterVersion& converterVersion, const EU4::EU4Localization& localization) const
{
	std::filesystem::create_directories("output");
	Log(LogLevel::Progress) << "80 %";

	Log(LogLevel::Info) << "<- Copying Mod Template";
	std::filesystem::copy("blankMod/output", "output/output", std::filesystem::copy_options::recursive);
	Log(LogLevel::Progress) << "81 %";

	Log(LogLevel::Info) << "<- Moving Mod Template >> " << theConfiguration.getOutputName().string();
	std::filesystem::rename("output/output", "output" / theConfiguration.getOutputName());
	Log(LogLevel::Progress) << "82 %";

	Log(LogLevel::Info) << "<- Crafting .mod File";
	createModFile();
	Log(LogLevel::Progress) << "83 %";

	// Record converter version
	Log(LogLevel::Info) << "<- Writing version";
	outputVersion(converterVersion);
	Log(LogLevel::Progress) << "84 %";

	// Update bookmark starting dates
	Log(LogLevel::Info) << "<- Updating bookmarks";
	modifyDefines();
	Log(LogLevel::Progress) << "85 %";

	// Create common\countries path.
	// Output common\countries.txt
	Log(LogLevel::Info) << "<- Creating countries.txt";
	outputCommonCountries();
	Log(LogLevel::Progress) << "87 %";

	// Create flags for all new countries.
	Log(LogLevel::Info) << "-> Creating Flags";
	Flags flags;
	Log(LogLevel::Progress) << "88 %";

	Log(LogLevel::Info) << "-> Setting Flags";
	flags.setV2Tags(countries, countryMapper);
	Log(LogLevel::Progress) << "89 %";

	Log(LogLevel::Info) << "<- Writing Flags";
	flags.output();
	Log(LogLevel::Progress) << "90 %";

	// Create localizations for all new countries. We don't actually know the names yet so we just use the tags as the names.
	Log(LogLevel::Info) << "<- Writing Localisation Text";
	outputLocalisation(localization);
	Log(LogLevel::Progress) << "91 %";

	Log(LogLevel::Info) << "<- Writing Provinces";
	outputProvinces();
	Log(LogLevel::Progress) << "92 %";

	Log(LogLevel::Info) << "<- Writing Countries";
	outputCountries();
	Log(LogLevel::Progress) << "93 %";

	Log(LogLevel::Info) << "<- Writing Diplomacy";
	diplomacy.output();
	Log(LogLevel::Progress) << "94 %";

	Log(LogLevel::Info) << "<- Writing Armed and Unarmed Conflicts";
	outputWars();
	Log(LogLevel::Progress) << "95 %";

	Log(LogLevel::Info) << "<- Writing Culture Definitions";
	outputCultures();
	Log(LogLevel::Progress) << "96 %";

	Log(LogLevel::Info) << "<- Writing Religion Definitions";
	outputReligions();

	Log(LogLevel::Info) << "<- Writing Pops";
	outputPops();
	Log(LogLevel::Progress) << "97 %";

	Log(LogLevel::Info) << "<- Sending Botanical Expedition";
	outputHistory();
	Log(LogLevel::Progress) << "98 %";

	Log(LogLevel::Info) << "<- Writing Treatise on the Origins of Invasive Fauna";
	outputNeoCultures();
	Log(LogLevel::Progress) << "99 %";

	Log(LogLevel::Info) << "<- Writing dynamically created content";
	outputDynamicContent();

	if (theConfiguration.isHpmEnabled())
	{
		copyHpmFiles();
		outputGTFO(countries);
		outputReturnCores(countries);
		Log(LogLevel::Notice) << "HPM Hybrid created. Do NOT enable HPM in Vic2 launcher, just this mod.";
	}

	// verify countries got written
	Log(LogLevel::Info) << "-> Verifying All Countries Written";
	verifyCountriesWritten();
}

void V2::World::outputNeoCultures() const
{
	std::ofstream output("output" / theConfiguration.getOutputName() / "localisation/0_Neocultures.csv");
	if (!output.is_open())
		throw std::runtime_error("Could not create neocultures file!");

	output << "KEY;ENGLISH;FRENCH;GERMAN;POLISH;SPANISH;ITALIAN;HUNGARIAN;CZECH;HUNGARIAN;DUTCH;PORTUGUESE;RUSSIAN;FINNISH;X\n";
	for (const auto& line: neoCultureLocalizations)
	{
		output << line << "\n";
	}
	output.close();
}


void V2::World::transcribeHistoricalData()
{
	std::vector<std::pair<std::string, EU4::HistoricalEntry>> transcribedData;
	for (const auto& entry: historicalData)
	{
		const auto& possibleTag = countryMapper.getV2Tag(entry.first);
		if (possibleTag)
			transcribedData.emplace_back(std::make_pair(*possibleTag, entry.second));
	}
	historicalData.swap(transcribedData);
}

void V2::World::outputHistory() const
{
	std::ofstream output("output" / theConfiguration.getOutputName() / "common/botanical_expedition.txt");
	if (!output.is_open())
	{
		throw std::runtime_error("Could not send botanical expedition output/" + theConfiguration.getOutputName().string() +
										 "/common/botanical_expedition.txt - " + commonItems::GetLastErrorString());
	}
	output << historicalData;
	output.close();
}

void V2::World::outputCultures() const
{
	std::ofstream output("output" / theConfiguration.getOutputName() / "common/cultures.txt");
	if (!output.is_open())
	{
		throw std::runtime_error("Could not create cultures file at output/" + theConfiguration.getOutputName().string() + "/common/cultures.txt - " +
										 commonItems::GetLastErrorString());
	}
	output << cultureGroupsMapper;
	output.close();
}


void V2::World::outputReligions() const
{
	std::ofstream output("output" / theConfiguration.getOutputName() / "common/religion.txt");
	if (!output.is_open())
	{
		throw std::runtime_error("Could not create religions file at output/" + theConfiguration.getOutputName().string() + "/common/religion.txt - " +
										 commonItems::GetLastErrorString());
	}
	output << religiousGroupsMapper;
	output.close();
}


void V2::World::outputWars() const
{
	std::filesystem::create_directories("output" / theConfiguration.getOutputName() / "history/wars");
	for (const auto& war: wars)
	{
		const auto& filename = war.generateFileName();
		std::ofstream output("output" / theConfiguration.getOutputName() / "history/wars" / filename);
		if (!output.is_open())
		{
			throw std::runtime_error("Could not create wars file output/" + theConfiguration.getOutputName().string() + "/history/wars/" + filename + " - " +
											 commonItems::GetLastErrorString());
		}
		output << war;
		output.close();
	}
}

void V2::World::outputVersion(const commonItems::ConverterVersion& converterVersion)
{
	std::ofstream output("output" / theConfiguration.getOutputName() / "eu4tov2_version.txt");
	if (!output.is_open())
		throw std::runtime_error("Error writing version file! Is the output folder writable?");
	output << converterVersion;
	output.close();
}

void V2::World::outputCommonCountries() const
{
	std::ofstream output("output" / theConfiguration.getOutputName() / "common/countries.txt");
	if (!output.is_open())
		throw std::runtime_error("Could not create countries file!");

	for (const auto& country: countries)
	{
		const auto& dynamic = dynamicCountries.find(country.first);
		// First output all regular countries, order matters!
		if (dynamic == dynamicCountries.end())
		{
			output << country.first << " = \"countries/" << clipCountryFileName(country.second->getCommonCountryFile()).string() << "\"\n";
		}
	}
	output << "\n";
	output << "##HoD Dominions\n";
	output << "dynamic_tags = yes # any tags after this is considered dynamic dominions\n";
	for (const auto& country: dynamicCountries)
	{
		output << country.first << " = \"countries/" << clipCountryFileName(country.second->getCommonCountryFile()).string() << "\"\n";
	}
	output.close();
}

void V2::World::outputLocalisation(const EU4::EU4Localization& localization) const
{
	std::filesystem::create_directories("output" / theConfiguration.getOutputName() / "history/countries");
	std::filesystem::create_directories("output" / theConfiguration.getOutputName() / "history/units");

	Log(LogLevel::Info) << "<- Writing Localization Names";
	auto localisationPath = "output" / theConfiguration.getOutputName() / "localisation";
	std::filesystem::create_directories(localisationPath);

	outputCountryNames(localisationPath);
	outputProvinceNames(localisationPath);
	outputDynCultureNames(localisationPath, localization);
}

void V2::World::outputCountryNames(const std::filesystem::path& localisationPath) const
{
	std::ofstream output(localisationPath / "0_Names.csv", std::ofstream::app);
	if (!output.is_open())
		throw std::runtime_error("Could not update localization text file.");

	for (const auto& country: countries)
	{
		if (country.second->isNewCountry())
		{
			output << country.second->getLocalisation();
		}
	}
	output.close();
}

void V2::World::outputProvinceNames(const std::filesystem::path& localisationPath) const
{
	Log(LogLevel::Info) << "<- Writing Province Localizations";
	std::ofstream output(localisationPath / "0_ProvinceNames.csv");
	if (!output.is_open())
		throw std::runtime_error("Could not write province localizations.");
	for (const auto& [provinceID, name]: localizedProvinces)
	{
		output << "PROV" << provinceID << ";";
		for (auto i = 0; i < 13; i++)
			output << commonItems::convertUTF8ToWin1252(name) << ";";
		output << "x\n";
	}
	output.close();
}

void V2::World::outputDynCultureNames(const std::filesystem::path& localisationPath, const EU4::EU4Localization& localization) const
{
	Log(LogLevel::Info) << "<- Writing Mutated Fauna";
	std::ofstream output(localisationPath / "0_Dyncultures.csv");
	if (!output.is_open())
		throw std::runtime_error("Could not write dynculture localizations.");
	output << "KEY;ENGLISH;FRENCH;GERMAN;POLISH;SPANISH;ITALIAN;HUNGARIAN;CZECH;HUNGARIAN;DUTCH;PORTUGUESE;RUSSIAN;FINNISH;X\n";
	for (const auto& dynCulture: cultureGroupsMapper.getDynamicCultureNames())
	{
		auto locName = localization.getText(dynCulture, "english"); // all fields are always the same in all languages for dyncultures.
		if (!locName)
			locName = "Name Missing"; // if it's not there, where the hell is it...
		output << dynCulture << ";";
		for (auto i = 0; i < 13; i++)
			output << commonItems::convertUTF8ToWin1252(*locName) << ";";
		output << "x\n";
	}
	output.close();
}

void V2::World::outputProvinces() const
{
	std::filesystem::create_directories("output" / theConfiguration.getOutputName() / "history/provinces");
	for (const auto& province: provinces)
	{
		auto filename = province.second->getFilename();
		auto path = filename.parent_path();
		std::filesystem::create_directories("output" / theConfiguration.getOutputName() / "history/provinces" / path);

		// VN override. Can we copy over original province files? This is relevant out of scope where those provinces carry factories we know nothing about.
		bool fileDone = false;
		if (theConfiguration.isVN())
		{
			if (provinceMapper.getEU4ProvinceNumbers(province.first).empty() && !vnColonialMapper.isProvinceVNColonial(province.first))
			{
				auto filePath = theConfiguration.getVic2Path() / "history/provinces" / filename;
				if (commonItems::DoesFileExist(filePath))
				{
					std::filesystem::copy_file(filePath, "output" / theConfiguration.getOutputName() / "history/provinces" / filename);
					fileDone = true;
				}
			}
		}

		if (!fileDone)
		{
			std::ofstream output("output" / theConfiguration.getOutputName() / "history/provinces" / filename);
			if (!output.is_open())
			{
				throw std::runtime_error("Could not create province history file output/" + theConfiguration.getOutputName().string() + "/history/provinces/" +
												 filename.string() + " - " + commonItems::GetLastErrorString());
			}
			output << *province.second;
			output.close();
		}
	}
}

void V2::World::outputCountries() const
{
	for (const auto& [tag, country]: countries)
	{
		const auto historyFile = "history/countries" / clipCountryFileName(country->getFilename());
		const auto commonsFile = "common/countries" / clipCountryFileName(country->getCommonCountryFile());
		const auto oobFile = std::filesystem::path("history/units") / (tag + "_OOB.txt");

		// VN override: for extant countries outside VN scope we'll not be outputting anything, but copying over HPM defaults.
		// since success isn't guaranteed, we'll retain option for manual dump.
		const auto copying = theConfiguration.isVN() && country->isCountryOutsideVNScope(provinceMapper);
		const auto historyDone = copying && copyVic2File(historyFile);
		const auto commonsDone = copying && copyVic2File(commonsFile);
		const auto oobDone = copying && copyVic2File(oobFile);

		if (!country->isDynamicCountry() && !historyDone)
			outputCountryHistory(*country);
		if (!commonsDone)
			outputCountryCommons(*country);
		if (!oobDone)
			outputCountryOOB(*country);
	}
}

bool V2::World::copyVic2File(const std::filesystem::path& file)
{
	const auto sourcePath = theConfiguration.getVic2Path() / file;
	if (!commonItems::DoesFileExist(sourcePath))
		return false;
	std::filesystem::copy_file(sourcePath, "output" / theConfiguration.getOutputName() / file, std::filesystem::copy_options::overwrite_existing);
	return true;
}

void V2::World::outputCountryHistory(const Country& country) const
{
	std::ofstream output("output" / theConfiguration.getOutputName() / "history/countries" / clipCountryFileName(country.getFilename()));
	if (!output.is_open())
		throw std::runtime_error("Could not create country history file " + clipCountryFileName(country.getFilename()).string());
	output << country;
	output.close();
}

void V2::World::outputCountryCommons(const Country& country) const
{
	std::ofstream commons("output" / theConfiguration.getOutputName() / "common/countries" / clipCountryFileName(country.getCommonCountryFile()));
	if (!commons.is_open())
		throw std::runtime_error("Could not open output/" + theConfiguration.getOutputName().string() + "/common/countries/" +
										 clipCountryFileName(country.getCommonCountryFile()).string());
	country.outputCommons(commons);
	commons.close();
}

void V2::World::outputCountryOOB(const Country& country)
{
	std::ofstream output("output" / theConfiguration.getOutputName() / "history/units" / (country.getTag() + "_OOB.txt"));
	if (!output.is_open())
		throw std::runtime_error("Could not create OOB file " + country.getTag() + "_OOB.txt");
	country.outputOOB(output);
	output.close();
}

void V2::World::modifyDefines() const
{
	auto potentialGPs = countCivilizedNations();
	std::string startDate = "<STARTDATE>";
	std::string numGPs = "GREAT_NATIONS_COUNT = 8";
	std::ostringstream incomingDefines, incomingBookmarks;

	// Edit starting date in defines + adjust GP count if needed
	if (theConfiguration.isHpmEnabled())
	{
		bool definesRemoved = std::filesystem::remove("output" / theConfiguration.getOutputName() / "common/defines.lua");
		if (definesRemoved)
			std::filesystem::copy_file(theConfiguration.getVic2Path() / "common/defines.lua", "output" / theConfiguration.getOutputName() / "common/defines.lua");
		else
			throw std::runtime_error("Could not replace defines.lua");
	}
	std::ifstream defines_lua("output" / theConfiguration.getOutputName() / "common/defines.lua");
	incomingDefines << defines_lua.rdbuf();
	defines_lua.close();
	auto strDefines = incomingDefines.str();
	auto pos1 = strDefines.find(startDate);
	if (pos1 != std::string::npos)
		strDefines.replace(pos1, startDate.length(), theConfiguration.getLastEU4Date().toString());
	else
		Log(LogLevel::Warning) << "There is no " << startDate << " in common/defines.lua, starting date will be off.";

	if (potentialGPs < 8)
	{
		auto posGPs = strDefines.find(numGPs);
		auto replacementGPs = "GREAT_NATIONS_COUNT = " + std::to_string(potentialGPs);
		if (posGPs != std::string::npos)
			strDefines.replace(posGPs, numGPs.length(), replacementGPs);
	}

	std::ofstream out_defines_lua("output" / theConfiguration.getOutputName() / "common/defines.lua");
	out_defines_lua << strDefines;
	out_defines_lua.close();

	// Edit bookmark start
	std::ifstream bookmarks_txt("output" / theConfiguration.getOutputName() / "common/bookmarks.txt");
	incomingBookmarks << bookmarks_txt.rdbuf();
	bookmarks_txt.close();
	auto strBookmarks = incomingBookmarks.str();
	auto pos2 = strBookmarks.find(startDate);
	if (pos2 != std::string::npos)
		strBookmarks.replace(pos2, startDate.length(), theConfiguration.getLastEU4Date().toString());
	else
		Log(LogLevel::Warning) << "There is no " << startDate << " in common/bookmarks.txt, bookmark date will be off.";
	std::ofstream out_bookmarks_txt("output" / theConfiguration.getOutputName() / "common/bookmarks.txt");
	out_bookmarks_txt << strBookmarks;
	out_bookmarks_txt.close();
}

void V2::World::verifyCountriesWritten() const
{
	std::ifstream v2CountriesInput;
	v2CountriesInput.open("output" / theConfiguration.getOutputName() / "common/countries.txt");
	if (!v2CountriesInput.is_open())
		throw std::runtime_error("Could not open countries.txt");

	while (!v2CountriesInput.eof())
	{
		std::string line;
		getline(v2CountriesInput, line);

		if (line[0] == '#' || line.size() < 3)
			continue;
		if (line.substr(0, 12) == "dynamic_tags")
			continue;

		std::string countryFileName;
		const auto start = line.find_first_of('/');
		const auto size = line.find_last_of('\"') - start - 1;
		countryFileName = line.substr(start + 1, size);

		if (commonItems::DoesFileExist("output" / theConfiguration.getOutputName() / "common/countries" / countryFileName))
		{
			continue;
		}
		if (commonItems::DoesFileExist(theConfiguration.getVic2Path() / "common/countries" / countryFileName))
		{
			continue;
		}
		Log(LogLevel::Warning) << "common/countries/" << countryFileName << " does not exists. This will likely crash Victoria 2.";
	}
	v2CountriesInput.close();
}

void V2::World::createModFile() const
{
	std::ofstream output("output" / std::filesystem::path(theConfiguration.getOutputName().string() + ".mod"));
	if (!output.is_open())
		throw std::runtime_error("Could not create " + theConfiguration.getOutputName().string() + ".mod");
	Log(LogLevel::Info) << "\t-> Writing to: "
							  << "output/" + theConfiguration.getOutputName().string() + ".mod";
	output << modFile;
	output.close();
}

void V2::World::outputPops() const
{
	for (const auto& popRegion: popRegions)
	{
		std::ofstream popsFile;
		popsFile.open("output" / theConfiguration.getOutputName() / "history/pops/1836.1.1" / popRegion.first);
		if (!popsFile.is_open())
		{
			throw std::runtime_error(
				 "Could not create pops file output/" + theConfiguration.getOutputName().string() + "/history/pops/1836.1.1/" + popRegion.first);
		}

		for (auto provinceNumber: popRegion.second)
		{
			const auto& provItr = provinces.find(provinceNumber);
			if (provItr != provinces.end())
			{
				popsFile << provItr->second->getPopsForOutput();
			}
			else
			{
				Log(LogLevel::Error) << "Could not find province " << provinceNumber << " while outputing pops!";
			}
		}
	}
}

std::shared_ptr<V2::Province> V2::World::getProvince(const int provID) const
{
	const auto& provinceItr = provinces.find(provID);
	return provinceItr != provinces.end() ? provinceItr->second : nullptr;
}

std::shared_ptr<V2::Country> V2::World::getCountry(const std::string& tag) const
{
	const auto& countryItr = countries.find(tag);
	return (countryItr != countries.end()) ? countryItr->second : nullptr;
}

std::filesystem::path V2::World::clipCountryFileName(const std::filesystem::path& incoming) const
{
	if (incoming.string().size() <= 80)
		return incoming;
	else
		return std::filesystem::path(incoming.stem().string().substr(0, 76) + ".txt");
}

void V2::World::copyHpmFiles() const
{
	Log(LogLevel::Info) << "<- Copying HPM files";
	const auto& hpm = theConfiguration.getVic2Path();
	const auto& out = "output" / theConfiguration.getOutputName();
	const auto overwrite = std::filesystem::copy_options::overwrite_existing;

	std::filesystem::copy(hpm / "map", out / "map", overwrite | std::filesystem::copy_options::recursive);
	std::ofstream defaultMap(out / "map/default.map", std::ios_base::app);
	defaultMap << "\ndefinitions = \"../mod/" << theConfiguration.getOutputName().string() << "/map/definition.csv\"\n";
	defaultMap.close();

	// gfx & interface
	std::filesystem::copy(hpm / "gfx/interface/leaders", out / "gfx/interface/leaders", overwrite);
	overwriteFiles(hpm / "gfx/interface", out / "gfx/interface", {"icon_religion.dds"});
	std::filesystem::copy(hpm / "gfx/anims", out / "gfx/anims", overwrite);
	overwriteFiles(hpm / "interface", out / "interface", {"general_gfx.gfx"});

	std::filesystem::copy(hpm / "localisation", out / "localisation", overwrite);

	// technologies & inventions
	std::filesystem::remove_all(out / "technologies");
	std::filesystem::copy(hpm / "technologies", out / "technologies");
	std::filesystem::copy(hpm / "inventions", out / "inventions", overwrite);
	std::filesystem::copy(hpm / "gfx/pictures/tech", out / "gfx/pictures/tech", overwrite);

	// events & decisions
	overwriteFiles(hpm / "events", out / "events");
	overwriteFiles(hpm / "decisions", out / "decisions");
	std::filesystem::copy(hpm / "gfx/pictures/events", out / "gfx/pictures/events", overwrite);
	std::filesystem::copy(hpm / "gfx/pictures/decisions", out / "gfx/pictures/decisions", overwrite);

	// common
	std::filesystem::copy_file(hpm / "common/cb_types.txt", out / "common/cb_types.txt", overwrite);
	std::filesystem::copy_file(hpm / "common/rebel_types.txt", out / "common/rebel_types.txt", overwrite);
	addMissingFiles(hpm / "common", out / "common");

	std::filesystem::copy(hpm / "battleplans", out / "battleplans", overwrite);
	std::filesystem::copy(hpm / "poptypes", out / "poptypes", overwrite);
	std::filesystem::copy(hpm / "units", out / "units", overwrite);

	addMissingFiles(hpm / "news", out / "news");

	// flag for vic2tohoi4
	std::ofstream flagFile(out / "hybridization.txt");
	if (!flagFile.is_open())
	{
		throw std::runtime_error("Could not write hybridization file to output/" + theConfiguration.getOutputName().string() + "/hybridization.txt - " +
										 commonItems::GetLastErrorString());
	}
	flagFile << "HPM";
	flagFile.close();
}

void V2::World::overwriteFiles(const std::filesystem::path& source, const std::filesystem::path& destination, const std::set<std::string>& skippedFiles)
{
	for (const auto& file: commonItems::GetAllFilesInFolder(source))
	{
		if (skippedFiles.contains(file.filename().string()))
			continue;
		std::filesystem::remove(destination / file); // overwriting would keep the letter case of the old filename.
		std::filesystem::copy_file(source / file, destination / file);
	}
}

void V2::World::addMissingFiles(const std::filesystem::path& source, const std::filesystem::path& destination)
{
	for (const auto& file: commonItems::GetAllFilesInFolder(source))
	{
		if (commonItems::DoesFileExist(destination / file))
			continue;
		std::filesystem::copy_file(source / file, destination / file);
	}
}

void V2::World::updateCountryDetails()
{
	for (const auto& [tag, country]: countries)
	{
		for (const auto& party: country->getParties()) // load parties from countryDetails
		{
			if (!party.getPolicies().contains("social_policy"))
			{
				if (const auto& partyType = partyTypeMapper.getPartyTypeByIdeology(party.getIdeology()); partyType)
				{
					const auto& defaultPosition = partyType->getPolicyPosition("social_policy");
					country->addPolicy(party.getName(), "social_policy", defaultPosition);
				}
			}
		}
	}
}

void V2::World::processShatteredHre(const std::optional<std::string>& eu4HreTag)
{
	if (!eu4HreTag)
		return;

	const auto& v2HreTag = countryMapper.getV2Tag(*eu4HreTag);
	if (!v2HreTag)
		return;
	const auto& hre = getCountry(*v2HreTag);
	if (!hre)
		return;

	decisions["shattered_hre.txt"] = customizeFile("blankMod/output/decisions/shattered_hre.txt", std::regex("\\bHLR\\b"), *v2HreTag);
	events["shattered_hre.txt"] = customizeFile("blankMod/output/events/shattered_hre.txt", std::regex("\\bHLR\\b"), *v2HreTag);

	const auto& tagAdj = hre->getLocalisation().getLocalAdjective();
	localisations["0_shattered_hre.csv"] = customizeFile("blankMod/output/localisation/0_shattered_hre.csv", std::regex("\\bHoly Roman\\b"), tagAdj);
}

std::string V2::World::customizeFile(const std::string& filePath, const std::regex& oldRegex, const std::string& newString)
{
	std::ifstream input(filePath);
	if (!input.is_open())
		throw std::runtime_error("Could not open " + filePath + " for reading!");
	std::stringstream inStream;
	inStream << input.rdbuf();
	auto fileString = inStream.str();
	input.close();
	return std::regex_replace(fileString, oldRegex, newString);
}

void V2::World::outputDynamicContent() const
{
	for (const auto& [file, decision]: decisions)
	{
		std::ofstream out("output" / theConfiguration.getOutputName() / "decisions" / file);
		if (!out.is_open())
			throw std::runtime_error("Could not open " + file + " for writing!");
		out << decision;
	}

	for (const auto& [file, event]: events)
	{
		std::ofstream out("output" / theConfiguration.getOutputName() / "events" / file);
		if (!out.is_open())
			throw std::runtime_error("Could not open " + file + " for writing!");
		out << event;
	}

	for (const auto& [file, localisation]: localisations)
	{
		std::ofstream out("output" / theConfiguration.getOutputName() / "localisation" / file);
		if (!out.is_open())
			Log(LogLevel::Debug) << "Could not open " + file + " for writing!";
		out << localisation;
	}
}

void V2::World::addSetupDecisions()
{
	for (const auto& [unused, country]: countries)
	{
		if (!country->getProvinces().empty())
		{
			country->addDecision("syrian_question");
			break;
		}
	}
}