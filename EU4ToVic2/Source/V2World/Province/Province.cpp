#include "Province.h"
#include "../../Configuration.h"
#include "../../EU4World/Regions/Regions.h"
#include "../../Mappers/CountryMappings/CountryMappings.h"
#include "../../Mappers/CultureMapper/CultureMapper.h"
#include "../../Mappers/Geography/Continents.h"
#include "../../Mappers/ReligionMapper/ReligionMapper.h"
#include "../Army/Regiment.h"
#include "../Country/Country.h"
#include "CommonFunctions.h"
#include "Log.h"
#include "OSCompatibilityLayer.h"
#include <algorithm>
#include <cmath>

V2::Province::Province(std::filesystem::path _filename,
	 const mappers::ClimateMapper& climateMapper,
	 const mappers::TerrainDataMapper& terrainDataMapper,
	 const ProvinceNameParser& provinceNameParser,
	 const mappers::NavalBaseMapper& navalBaseMapper):
	 filename(std::move(_filename))
{
	const auto temp = filename.filename();
	try
	{
		provinceID = std::stoi(temp.string());
	}
	catch (std::exception& e)
	{
		Log(LogLevel::Error) << "Failed to extract province number from file name: " << filename.string() << " " << e.what();
		throw std::runtime_error("Failed to extract province number from file name: " + filename.string() + " " + e.what());
	}

	// In case we're overriding provinces (not true by default)
	if (commonItems::DoesFileExist("blankMod/output/history/provinces" / filename))
	{
		details = mappers::ProvinceDetailsMapper("blankMod/output/history/provinces/" / filename).getProvinceDetails();
	}
	else
	{
		details = mappers::ProvinceDetailsMapper(theConfiguration.getVic2Path() / "history/provinces" / filename).getProvinceDetails();
	}

	for (const auto& climate: climateMapper.getClimateMap())
	{
		if (count(climate.second.begin(), climate.second.end(), provinceID))
		{
			details.climate = climate.first;
			break;
		}
	}

	if (details.terrain.empty() && !theConfiguration.isHpmEnabled())
	{
		auto terrain = terrainDataMapper.getTerrainForID(provinceID);
		if (terrain)
			details.terrain = *terrain;
	}

	auto potentialName = provinceNameParser.getProvinceName(provinceID);
	if (potentialName)
		name = *potentialName;

	if (navalBaseMapper.isProvinceCoastal(provinceID))
		coastal = true;
}

std::optional<std::string> V2::Province::getDominantCulture()
{
	if (pops.empty())
		return std::nullopt;
	std::map<std::string, long> census;
	for (const auto& pop: pops)
		census[pop->getCulture()] += pop->getSize();

	using pair_type = decltype(census)::value_type;
	const auto pr = std::max_element(std::begin(census), std::end(census), [](const pair_type& p1, const pair_type& p2) {
		return p1.second < p2.second;
	});
	return pr->first;
}

void V2::Province::addVanillaPop(std::shared_ptr<Pop> vanillaPop)
{
	vanillaPops.push_back(vanillaPop);
	vanillaPopulation += vanillaPop->getSize();
}

void V2::Province::addMinorityPop(std::shared_ptr<Pop> minorityPop)
{
	minorityPops.push_back(minorityPop);
}

void V2::Province::addCore(const std::string& newCore)
{
	// only add if not a territorial core/colony of the current owner
	if (!(newCore == details.owner && territorialCore))
	{
		details.cores.insert(newCore);
	}
}

void V2::Province::convertFromOldProvince(const std::vector<std::shared_ptr<EU4::Province>>& provinceSources,
	 const std::map<std::string, std::shared_ptr<EU4::Country>>& theEU4Countries,
	 const EU4::Regions& eu4Regions,
	 mappers::CultureMapper& cultureMapper,
	 const mappers::CultureMapper& slaveCultureMapper,
	 const mappers::Continents& continentsMapper,
	 const mappers::ReligionMapper& religionMapper,
	 const mappers::CountryMappings& countryMapper,
	 const mappers::ProvinceMapper& provinceMapper,
	 bool hreDecentralized,
	 const std::optional<std::string>& v2HreTag)
{
	// Drop vanilla cores
	details.cores.clear();

	if (provinceSources.empty())
		return; // Let's not do damage.

	// Store the numbers.
	for (const auto& oldProvince: provinceSources)
		eu4IDs.insert(oldProvince->getNum());

	importHRECore(provinceSources, hreDecentralized, v2HreTag);
	importColonialStatus(provinceSources);
	importBuildings(provinceSources);

	const auto& countryItr = theEU4Countries.find(provinceSources[0]->getOwnerString());
	if (countryItr != theEU4Countries.end())
	{
		importedIdeas = countryItr->second->exportNationalIdeas();
	}

	for (const auto& oldProvince: provinceSources)
		for (const auto& core: oldProvince->getCores())
		{
			auto potentialCore = countryMapper.getV2Tag(core);
			if (potentialCore)
				addCore(*potentialCore);
		}

	determineColonial(); // Sanity check at most, we would probably be ok without it.

	// onto development and weight data

	// Extreme rebalancing note:
	// When mapping M-to-N, generally speaking, we're summing up all incoming development, and distributing
	// it across target provinces. This way we maintain total investment and aren't wasting dev.
	//
	// Devpush shaping note:
	// For devpush we're averaging our investment factor from the incoming provinces, without regard to other
	// provinces around us.
	std::set<int> coTargets; // These would be all the target provinces in the same mapping link.
	for (const auto& oldProvince: provinceSources)
	{
		const auto& targets = provinceMapper.getVic2ProvinceNumbers(oldProvince->getNum());
		coTargets.insert(targets.begin(), targets.end());
		investmentFactor += oldProvince->getInvestmentFactor() / 100.0;
		provinceWeight += oldProvince->getProvinceWeight();
	}
	investmentFactor /= static_cast<double>(provinceSources.size());
	const auto totalSourceDevelopmentWeight = provinceWeight;

	provinceWeight /= static_cast<double>(coTargets.size()); // dividing by target provinces.

	const auto& continentMatch = continentsMapper.getEU4Continent(provinceSources.front()->getNum());
	if (continentMatch)
		details.continent = *continentMatch;

	// And finally, demographics
	for (const auto& oldProvince: provinceSources)
	{
		const auto provincePopulationWeight = oldProvince->getProvinceWeight() / totalSourceDevelopmentWeight;
		determineDemographics(eu4Regions, *oldProvince, provincePopulationWeight, cultureMapper, slaveCultureMapper, continentsMapper, religionMapper);
	}
}

void V2::Province::importHRECore(const std::vector<std::shared_ptr<EU4::Province>>& provinceSources,
	 const bool hreDecentralized,
	 const std::optional<std::string>& v2HreTag)
{
	// Single HRE province is enough
	inHRE = inHRE || std::ranges::any_of(provinceSources, [](const std::shared_ptr<EU4::Province>& oldProvince) {
		return oldProvince->inHre();
	});
	if (!inHRE || hreDecentralized)
		return;

	const auto hreTag = v2HreTag.value_or("HLR");
	addCore(hreTag);
	details.hreCore = hreTag;
}

void V2::Province::importColonialStatus(const std::vector<std::shared_ptr<EU4::Province>>& provinceSources)
{
	territorialCore = false; // A single territorial core will be sufficient to trip this.
	for (const auto& oldProvince: provinceSources)
	{
		if (!oldProvince->isCity())
		{
			colonial = 1;
			territorialCore = true;
		}
		else if (oldProvince->isTerritorialCore())
		{
			colonial = 2;
			territorialCore = true;
		}
		else
		{
			colonial = 0;
		}
	}
	// Single colonized province is enough
	for (const auto& oldProvince: provinceSources)
		if (oldProvince->wasColonized())
			wasColonised = true;
}

void V2::Province::importBuildings(const std::vector<std::shared_ptr<EU4::Province>>& provinceSources)
{
	// For buildings, we go with averages.
	for (const auto& oldProvince: provinceSources)
	{
		mfgCount += oldProvince->getManufactoryCount();
		navalBaseLevel += countNavalBases(*oldProvince);
		fortLevel += countForts(*oldProvince);

		// Add up different building types.
		auto provinceBuildings = oldProvince->getBuildings();
		importedBuildings.insert(provinceBuildings.begin(), provinceBuildings.end());
	}
	mfgCount = lround(mfgCount / provinceSources.size()); // Since these are built everywhere, use average.
	navalBaseLevel = std::min(navalBaseLevel, 2);			// Don't go over 2 for naval bases.
	fortLevel = std::min(fortLevel, 1);							// Don't go over 1 for forts.
}

int V2::Province::countNavalBases(const EU4::Province& oldProvince)
{
	// Shipyard and dock are worthless in terms of 19th century. However, grand shipyard and dry-dock are cumulative.
	auto navalBases = 0;
	if (oldProvince.hasBuilding("grand_shipyard") || oldProvince.hasBuilding("naval_base")) // naval_base is obsolete, but not cumulative if it appears
		++navalBases;
	if (oldProvince.hasBuilding("drydock"))
		++navalBases;
	return navalBases;
}

int V2::Province::countForts(const EU4::Province& oldProvince)
{
	// castle, bastion and star fort are worthless against 19th century artillery.
	auto forts = 0;
	if (oldProvince.hasBuilding("fort_18th"))
		++forts;
	if (oldProvince.hasBuilding("fort6"))
		++forts; // obsolete, exclusive with fort_18th_century
	return forts;
}

void V2::Province::sterilizeProvince()
{
	details.owner = "";
	details.controller = "";
	details.cores.clear();
	details.colonial = 0;
	details.colonyLevel = 0;
	details.navalBaseLevel = 0;
	details.fortLevel = 0;
	details.railLevel = 0;
}

void V2::Province::determineDemographics(const EU4::Regions& eu4Regions,
	 const EU4::Province& sourceProvince,
	 double provPopRatio,
	 mappers::CultureMapper& cultureMapper,
	 const mappers::CultureMapper& slaveCultureMapper,
	 const mappers::Continents& continentsMapper,
	 const mappers::ReligionMapper& religionMapper)
{
	for (const auto& popRatio: sourceProvince.getPopRatios())
	{
		Demographic demographic;
		demographic.culture = determineCulture(eu4Regions, popRatio, sourceProvince, cultureMapper);
		demographic.religion = determineReligion(popRatio, religionMapper);
		demographic.slaveCulture = determineSlaveCulture(eu4Regions, popRatio, sourceProvince, slaveCultureMapper, continentsMapper);
		demographic.upperRatio = popRatio.getUpperRatio() * provPopRatio;
		demographic.middleRatio = popRatio.getMiddleRatio() * provPopRatio;
		demographic.lowerRatio = popRatio.getLowerRatio() * provPopRatio;

		demographics.push_back(demographic);
	}
}

std::string V2::Province::determineCulture(const EU4::Regions& eu4Regions,
	 const EU4::PopRatio& popRatio,
	 const EU4::Province& sourceProvince,
	 mappers::CultureMapper& cultureMapper)
{
	auto dstCulture =
		 cultureMapper.cultureMatch(eu4Regions, popRatio.getCulture(), popRatio.getReligion(), sourceProvince.getNum(), sourceProvince.getOwnerString());

	// No panic, yet. We may be dealing with a neoculture.
	if (!dstCulture && !popRatio.getOriginalCulture().empty())
		dstCulture = determineNeoCulture(eu4Regions, popRatio, sourceProvince, cultureMapper);

	if (!dstCulture)
	{
		Log(LogLevel::Warning) << "Could not convert eu4 culture " << popRatio.getCulture() << " for pops in Vic2 province " << provinceID
									  << "! Check mappings, substituting noculture.";
		return "noculture";
	}
	if (*dstCulture == "noculture")
	{
		Log(LogLevel::Warning) << "Incoming eu4 noculture pops for Vic2 province " << provinceID
									  << "! Your EU4 save seems borked there, troubles with CK2 import?";
	}
	return *dstCulture;
}

std::string V2::Province::determineNeoCulture(const EU4::Regions& eu4Regions,
	 const EU4::PopRatio& popRatio,
	 const EU4::Province& sourceProvince,
	 mappers::CultureMapper& cultureMapper)
{
	// This is a neoculture. Failure to map is not an option. Locate a mapping based on original culture if one exists, but ping for
	// area, region or superregion. We're not interested in general mappings.
	const auto& originalCulture = popRatio.getOriginalCulture();
	const auto& regionalCulture =
		 cultureMapper.cultureRegionalMatch(eu4Regions, originalCulture, popRatio.getReligion(), sourceProvince.getNum(), sourceProvince.getOwnerString());

	// Use the predefined neoculture from the mapper, with a very special hack for ck3 dyncultures which *do* return from culturemapper unchanged -
	// if this is a dynculture then use original neoculture name after all, instead of eu4 name.
	if (regionalCulture && !originalCulture.starts_with("dynamic-"))
		return *regionalCulture;

	// There is no overriding rule. We're good to force neoculture.
	generatedNeoCultures.emplace(regionalCulture.value_or(originalCulture), popRatio.getCulture());
	superRegion = popRatio.getSuperRegion();
	return popRatio.getCulture();
}

std::string V2::Province::determineReligion(const EU4::PopRatio& popRatio, const mappers::ReligionMapper& religionMapper) const
{
	const auto& religion = religionMapper.getVic2Religion(popRatio.getReligion());
	if (!religion)
	{
		Log(LogLevel::Warning) << "Could not convert eu4 religion " << popRatio.getReligion() << " for pops in Vic2 province " << provinceID
									  << "! Check mappings, substituting no_religion.";
		return "noreligion";
	}
	if (*religion == "noreligion")
	{
		Log(LogLevel::Warning) << "Incoming eu4 noreligion pops for Vic2 province " << provinceID
									  << "! Your EU4 save seems borked there, troubles with CK2 import?";
	}
	return *religion;
}

std::string V2::Province::determineSlaveCulture(const EU4::Regions& eu4Regions,
	 const EU4::PopRatio& popRatio,
	 const EU4::Province& sourceProvince,
	 const mappers::CultureMapper& slaveCultureMapper,
	 const mappers::Continents& continentsMapper) const
{
	const auto& culture = popRatio.getCulture();
	const auto& originalCulture = popRatio.getOriginalCulture();
	const auto& religion = popRatio.getReligion();
	const auto eu4ProvID = sourceProvince.getNum();

	auto slaveCulture = slaveCultureMapper.cultureMatch(eu4Regions, culture, religion, eu4ProvID, sourceProvince.getOwnerString());
	if (!slaveCulture && !originalCulture.empty())
	{
		// if original culture was dynamic, we can immediately map to the neoculture instead. dynamics don't have mappings to slaves.
		if (originalCulture.starts_with("dynamic-"))
			slaveCulture = culture;
		else
			slaveCulture = slaveCultureMapper.cultureMatch(eu4Regions, originalCulture, religion, eu4ProvID, sourceProvince.getOwnerString());
	}
	if (slaveCulture)
		return *slaveCulture;

	static const std::set<std::string> nativeSlaveContinents = {"asia", "africa", "oceania"};
	const auto thisContinent = continentsMapper.getEU4Continent(eu4ProvID).value_or("unknown continent");
	if (nativeSlaveContinents.contains(thisContinent))
	{
		Log(LogLevel::Warning) << "No mapping for slave culture " << culture << "(" << originalCulture << ")/" << religion << " in province " << provinceID << "/"
									  << thisContinent << " - using native culture (" << culture << ").";
		return culture;
	}
	Log(LogLevel::Warning) << "No mapping for slave culture " << culture << "(" << originalCulture << ")/" << religion << " for pops in Vic2 province "
								  << provinceID << "/" << thisContinent << " - using african_minor.";
	return "african_minor";
}

std::optional<std::shared_ptr<V2::Factory>> V2::Province::addFactory(std::shared_ptr<Factory> factory)
{
	auto itr = factories.find(factory->getTypeName());
	if (itr == factories.end())
	{
		factories.insert(std::make_pair(factory->getTypeName(), factory));
		return std::move(factory);
	}
	itr->second->increaseLevel();
	return std::nullopt;
}

void V2::Province::addPopDemographic(const Demographic& d)
{
	auto combined = false;
	for (auto& demographic: demographics)
	{
		if (demographic.culture == d.culture && demographic.religion == d.religion)
		{
			combined = true;
			demographic.upperRatio += d.upperRatio;
			demographic.middleRatio += d.middleRatio;
			demographic.lowerRatio += d.lowerRatio;
		}
	}
	if (!combined)
	{
		demographics.push_back(d);
	}
}

void V2::Province::determineColonial()
{
	if (territorialCore && colonial == 0)
		colonial = 2;
}

int V2::Province::getTotalPopulation() const
{
	auto total = 0;
	for (const auto& pop: pops)
		total += pop->getSize();
	return total;
}

std::vector<std::string> V2::Province::getCulturesOverThreshold(double percentOfPopulation) const
{
	const auto totalPopulation = getTotalPopulation();
	if (!totalPopulation)
		return std::vector<std::string>();

	std::map<std::string, int> cultureTotals;
	for (const auto& pop: pops)
		cultureTotals[pop->getCulture()] += pop->getSize();

	std::vector<std::string> culturesOverThreshold;
	for (const auto& cultureAmount: cultureTotals)
	{
		if (static_cast<double>(cultureAmount.second) / totalPopulation >= percentOfPopulation)
		{
			culturesOverThreshold.push_back(cultureAmount.first);
		}
	}

	return culturesOverThreshold;
}

std::optional<std::pair<int, std::vector<std::shared_ptr<V2::Pop>>>> V2::Province::getPopsForOutput() const
{
	// TODO: This functionality is wrong. We don't need vanilla pops but customized pops from surrounding areas.
	if (resettable && theConfiguration.getResetProvinces() == "yes" && !vanillaPops.empty())
	{
		return std::pair(provinceID, vanillaPops);
	}
	if (!pops.empty())
		return std::pair(provinceID, pops);
	if (!vanillaPops.empty())
		return std::pair(provinceID, vanillaPops);
	return std::nullopt;
}

void V2::Province::doCreatePops(double popWeightRatio,
	 const Country& _owner,
	 CIV_ALGORITHM popConversionAlgorithm,
	 const mappers::ProvinceMapper& provinceMapper,
	 const mappers::CustomPopShaping& popShapeTypes)
{
	// Override for VN and provinces that don't exist in the mapper, we are moving vanilla pops into actual pops.
	if (theConfiguration.isVN() && provinceMapper.getEU4ProvinceNumbers(provinceID).empty())
	{
		pops = vanillaPops;
		return;
	}

	// convert pops
	for (const auto& demographic: demographics)
	{
		createPops(demographic, popWeightRatio, _owner, popConversionAlgorithm, popShapeTypes);
	}
	combinePops();
	addMinorities();
	combinePops();
}

void V2::Province::addMinorities()
{
	// organize pops for adding minorities
	std::map<std::string, int> totals;
	std::map<std::string, std::vector<std::shared_ptr<Pop>>> thePops;
	for (const auto& pop: pops)
	{
		auto type = pop->getType();

		totals[type] += pop->getSize();
		thePops[type].push_back(pop);
	}

	// decrease non-minority pops and create the minorities
	std::vector<std::shared_ptr<Pop>> actualMinorities;
	for (const auto& minority: minorityPops)
	{
		const auto totalTypePopulation = totals[minority->getType()];

		auto thePopsItr = thePops.find(minority->getType());
		if (thePopsItr != thePops.end() && totalTypePopulation > 0)
		{
			for (const auto& popsItr: thePopsItr->second)
			{
				auto newCulture = minority->getCulture();
				auto newReligion = minority->getReligion();
				if (newCulture.empty())
					newCulture = popsItr->getCulture();
				if (newReligion.empty())
					newReligion = popsItr->getReligion();

				auto newMinority = std::make_shared<Pop>(minority->getType(),
					 lround(1.0 * popsItr->getSize() / totalTypePopulation * minority->getSize()),
					 newCulture,
					 newReligion);
				actualMinorities.push_back(newMinority);

				popsItr->changeSize(static_cast<int>(-1.0 * popsItr->getSize() / totalTypePopulation * minority->getSize()));
			}
		}
	}

	// add minority pops to the main pops
	for (const auto& minority: actualMinorities)
	{
		pops.push_back(minority);
	}
}

V2::Province::pop_points V2::Province::getPopPoints_1(const Demographic& demographic, const double newPopulation, const Country& _owner) const
{
	static const std::vector<std::pair<std::string, int>> governmentBuildings =
		 {{"temple", 1}, {"courthouse", 2}, {"spy_agency", 3}, {"town_hall", 4}, {"college", 6}, {"cathedral", 8}};
	static const std::vector<std::pair<std::string, int>> armyBuildings =
		 {{"armory", 1}, {"training_fields", 2}, {"barracks", 3}, {"regimental_camp", 4}, {"arsenal", 6}, {"conscription_center", 8}};
	static const std::vector<std::pair<std::string, int>> extraArmyBuildings = {{"ramparts", 4},
		 {"soldier_households", 8},
		 {"impressment_offices", 4},
		 {"coastal_defence", 4}};
	static const std::vector<std::pair<std::string, int>> productionBuildings =
		 {{"constable", 1}, {"workshop", 2}, {"counting_house", 3}, {"treasury_office", 4}, {"mint", 6}, {"stock_exchange", 8}};
	static const std::vector<std::pair<std::string, int>> tradeBuildings =
		 {{"marketplace", 1}, {"trade_depot", 2}, {"canal", 3}, {"road_network", 4}, {"post_office", 6}, {"customs_house", 8}};

	auto armyLevel = getBuildingLevel(armyBuildings);
	for (const auto& [building, level]: extraArmyBuildings)
		if (importedBuildings.contains(building))
			armyLevel += level;

	pop_points pts;
	pts.artisans = 400 + getBuildingLevel(productionBuildings) * 125;
	pts.soldiers = 100 + armyLevel * 45;
	pts.officers = 2 * (armyLevel + 2);
	pts.clergymen = 95;
	pts.bureaucrats = 10 + getBuildingLevel(governmentBuildings) * 2;
	pts.aristocrats = 7 * (getBuildingLevel(tradeBuildings) + 11);

	applyIdeas(pts);
	applyAristocracy(pts);
	if (importedBuildings.contains("state_house"))
		pts.bureaucrats *= 2;

	if (!factories.empty())
		addIndustryPoints(pts, demographic, newPopulation, _owner, 181, 2639);
	return pts;
}

int V2::Province::getBuildingLevel(const std::vector<std::pair<std::string, int>>& buildingLevels) const
{
	for (const auto& [building, level]: buildingLevels)
		if (importedBuildings.contains(building))
			return level;
	return 0;
}

void V2::Province::applyIdeas(pop_points& pts) const
{
	if (importedIdeas.contains("quantity_ideas"))
		pts.soldiers *= 2;
	if (importedIdeas.contains("quality_ideas"))
		pts.officers += 5;
	if (importedIdeas.contains("religious_ideas"))
		pts.clergymen += 10;
	if (importedIdeas.contains("innovative_ideas"))
		pts.clergymen += 10;
	if (importedIdeas.contains("administrative_ideas"))
		pts.bureaucrats += 10;
	if (importedIdeas.contains("expansion_ideas") && wasColonised)
		pts.bureaucrats += 10;
}

void V2::Province::applyAristocracy(pop_points& pts) const
{
	if (importedBuildings.contains("farm_estate") || importedBuildings.contains("plantations"))
		pts.aristocrats *= 2;
	if (importedIdeas.contains("aristocracy_ideas"))
		pts.aristocrats *= 2;
}

void V2::Province::addIndustryPoints(pop_points& pts,
	 const Demographic& demographic,
	 const double newPopulation,
	 const Country& _owner,
	 const int clerksPerFactory,
	 const int craftsmenPerFactory) const
{
	const auto numFactories = static_cast<double>(factories.size());
	const auto capsPerFactory = 40 + static_cast<double>(_owner.getNumFactories()) * 2;
	const auto actualCapitalists = numFactories * static_cast<double>(_owner.getNumFactories()) * capsPerFactory * demographic.upperRatio;
	pts.capitalists += 10000 * actualCapitalists / (demographic.upperRatio * newPopulation);

	const auto actualClerks = clerksPerFactory * numFactories * demographic.middleRatio;
	pts.clerks += 10000 * actualClerks / (demographic.middleRatio * newPopulation);

	const auto actualCraftsmen = craftsmenPerFactory * numFactories * demographic.lowerRatio;
	pts.craftsmen += 10000 * actualCraftsmen / (demographic.lowerRatio * newPopulation);
}

V2::Province::pop_points V2::Province::getPopPoints_2(const Demographic& demographic, const double newPopulation, const Country& _owner) const
{
	static const std::vector<std::pair<std::string, int>> adminBuildings = {{"courthouse", 1}, {"town_hall", 2}};
	static const std::vector<std::pair<std::string, int>> taxBuildings = {{"temple", 1}, {"cathedral", 2}};
	static const std::vector<std::pair<std::string, int>> manpowerBuildings = {{"barracks", 1}, {"training_fields", 2}};
	static const std::vector<std::pair<std::string, int>> armyBuildings = {{"regimental_camp", 1}, {"conscription_center", 2}};
	static const std::vector<std::pair<std::string, int>> productionBuildings = {{"workshop", 1}, {"counting_house", 2}};
	static const std::vector<std::pair<std::string, int>> tradeBuildings = {{"marketplace", 1}, {"trade_depot", 2}, {"stock_exchange", 3}};

	const auto militaryLevel = getBuildingLevel(manpowerBuildings) + getBuildingLevel(armyBuildings);

	pop_points pts;
	pts.artisans = 400 + getBuildingLevel(productionBuildings) * 500;
	pts.soldiers = 100 + militaryLevel * 90;
	pts.officers = 4 * (militaryLevel + 2);
	pts.clergymen = 65;
	pts.bureaucrats = 10 + (getBuildingLevel(adminBuildings) + getBuildingLevel(taxBuildings)) * 4;
	pts.aristocrats = 14 * (getBuildingLevel(tradeBuildings) + 6);

	applyIdeas(pts);
	applyAristocracy(pts);
	if (importedBuildings.contains("university"))
		pts.clergymen *= 2;

	if (!factories.empty())
		addIndustryPoints(pts, demographic, newPopulation, _owner, 493, 8170);
	return pts;
}

void V2::Province::createPops(const Demographic& demographic,
	 double popWeightRatio,
	 const Country& _owner,
	 CIV_ALGORITHM popConversionAlgorithm,
	 const mappers::CustomPopShaping& popShapeTypes)
{
	const auto newPopulation = calculateNewPopulation(popWeightRatio, popShapeTypes);

	pop_points pts;
	switch (popConversionAlgorithm)
	{
		case CIV_ALGORITHM::older:
			pts = getPopPoints_1(demographic, newPopulation, _owner);
			break;
		case CIV_ALGORITHM::newer:
			pts = getPopPoints_2(demographic, newPopulation, _owner);
			break;
	}

	// Uncivilized cannot have capitalists, clerks, or craftsmen, and get fewer bureaucrats
	if (!_owner.isCivilized())
	{
		pts.capitalists = 0;
		pts.clerks = 0;
		pts.craftsmen = 0;
		pts.bureaucrats -= 5;
	}

	const auto upperPopulation = demographic.upperRatio * newPopulation;
	const auto middlePopulation = demographic.middleRatio * newPopulation;
	const auto lowerPopulation = demographic.lowerRatio * newPopulation;

	int farmers = lround(lowerPopulation);
	if (slaveProportion > 0.0)
	{
		const int size = lround(lowerPopulation * slaveProportion);
		farmers -= size;
		pops.push_back(std::make_shared<Pop>("slaves", size, demographic.slaveCulture, demographic.religion));
	}
	farmers -= createPop("soldiers", lowerPopulation, pts.soldiers, demographic);
	farmers -= createPop("craftsmen", lowerPopulation, pts.craftsmen, demographic);
	farmers -= createPop("artisans", middlePopulation, pts.artisans, demographic);
	farmers -= createPop("clergymen", middlePopulation, pts.clergymen, demographic);
	farmers -= createPop("clerks", middlePopulation, pts.clerks, demographic);
	farmers -= createPop("bureaucrats", middlePopulation, pts.bureaucrats, demographic);
	farmers -= createPop("officers", middlePopulation, pts.officers, demographic);
	farmers -= createPop("capitalists", upperPopulation, pts.capitalists, demographic);
	farmers -= createPop("aristocrats", upperPopulation, pts.aristocrats, demographic);

	pops.push_back(std::make_shared<Pop>("farmers", farmers, demographic.culture, demographic.religion));
}

long V2::Province::calculateNewPopulation(const double popWeightRatio, const mappers::CustomPopShaping& popShapeTypes) const
{
	const auto shapeFactor = theConfiguration.getPopShapingFactor() / 100.0;
	const auto lifeRatingMod = (static_cast<double>(details.lifeRating) - 35.0) / 200.0;
	const auto provinceDevModifier = 1 + (lifeRatingMod + investmentFactor * shapeFactor);

	switch (getShapingType(popShapeTypes))
	{
		case mappers::ShapingType::dev_push_type:
			return static_cast<long>(vanillaPopulation * provinceDevModifier);
		case mappers::ShapingType::absolute_type:
			return vanillaPopulation + static_cast<long>((static_cast<long>(popWeightRatio * provinceWeight) - vanillaPopulation) * shapeFactor);
		case mappers::ShapingType::vanilla_type:
			break;
	}
	return vanillaPopulation;
}

mappers::ShapingType V2::Province::getShapingType(const mappers::CustomPopShaping& popShapeTypes) const
{
	switch (theConfiguration.getPopShaping())
	{
		case Configuration::POPSHAPES::PopShaping:
			return mappers::ShapingType::dev_push_type;
		case Configuration::POPSHAPES::Extreme:
			return mappers::ShapingType::absolute_type;
		case Configuration::POPSHAPES::Custom:
			return popShapeTypes.getPopShapeType(provinceID);
		case Configuration::POPSHAPES::Vanilla:
			break;
	}
	return mappers::ShapingType::vanilla_type;
}

int V2::Province::createPop(const std::string& type, const double population, const double points, const Demographic& demographic)
{
	if (points <= 0)
		return 0;
	const int size = lround(population * (points / 10000));
	pops.push_back(std::make_shared<Pop>(type, size, demographic.culture, demographic.religion));
	return size;
}

void V2::Province::combinePops()
{
	for (auto lhs = pops.begin(); lhs != pops.end(); ++lhs)
	{
		if ((*lhs)->isTrashed())
			continue;
		auto rhs = lhs;
		for (++rhs; rhs != pops.end(); ++rhs)
		{
			if ((*rhs)->isTrashed())
				continue;
			if ((*lhs)->combine(**rhs))
			{
				(*rhs)->setTrashed();
				continue;
			}
			if ((*rhs)->getSize() < 1)
			{
				(*rhs)->setTrashed();
			}
		}
	}

	std::vector<std::shared_ptr<Pop>> consolidatedPops;
	for (const auto& pop: pops)
	{
		if (pop->isTrashed())
			continue;
		consolidatedPops.emplace_back(pop);
	}
	pops.swap(consolidatedPops);
}

// pick a soldier pop to use for an army.  prefer larger pops to smaller ones, and grow only if necessary.
std::shared_ptr<V2::Pop> V2::Province::getSoldierPopForArmy(const bool force)
{
	auto soldierPops = getPops("soldiers");
	if (soldierPops.empty())
		return nullptr; // no soldier pops

	std::sort(soldierPops.begin(), soldierPops.end(), popSortBySizePredicate);
	// try largest to smallest, without growing
	for (auto soldier: soldierPops)
	{
		const auto growBy = getRequiredPopForRegimentCount(soldier->getSupportedRegimentCount() + 1) - soldier->getSize();
		if (growBy <= 0)
		{
			if (growSoldierPop(*soldier)) // won't actually grow, but will increment supported regiment count
			{
				return soldier;
			}
		}
	}
	// try largest to smallest, trying to grow
	for (const auto& soldier: soldierPops)
	{
		if (growSoldierPop(*soldier)) // Will actually grow and increment supported regiment count
		{
			return soldier;
		}
	}

	// no suitable pops
	if (force)
		return soldierPops[0];
	return nullptr;
}

std::vector<std::shared_ptr<V2::Pop>> V2::Province::getPops(const std::string& type) const
{
	std::vector<std::shared_ptr<Pop>> retval;
	for (const auto& pop: pops)
	{
		if (type == "*" || pop->getType() == type)
			retval.push_back(pop);
	}
	return retval;
}

bool V2::Province::popSortBySizePredicate(std::shared_ptr<Pop> pop1, std::shared_ptr<Pop> pop2)
{
	return pop1->getSize() > pop2->getSize();
}

// V2 requires 1000 for the first regiment and 3000 thereafter
// we require an extra 1/30 to stabilize the start of the game
int V2::Province::getRequiredPopForRegimentCount(const int count)
{
	if (count == 0)
		return 0;
	return 1033 + (count - 1) * 3100;
}

bool V2::Province::growSoldierPop(Pop& pop)
{
	const auto growBy = getRequiredPopForRegimentCount(pop.getSupportedRegimentCount() + 1) - pop.getSize();
	if (growBy > 0)
	{
		// gotta grow; find a same-culture same-religion farmer/laborer to pull from
		const auto provincePop = getTotalPopulation();
		auto foundSourcePop = false;
		for (auto& popSource: pops)
		{
			if (popSource->getType() == "farmers" || popSource->getType() == "labourers")
			{
				if (popSource->getCulture() == pop.getCulture() && popSource->getReligion() == pop.getReligion())
				{
					// don't let the farmer/laborer shrink beneath 10% of the province population
					if (static_cast<double>(popSource->getSize()) - growBy > provincePop * 0.10)
					{
						popSource->changeSize(-growBy);
						pop.changeSize(growBy);
						foundSourcePop = true;
						break;
					}
				}
			}
		}
		if (!foundSourcePop)
			return false;
	}
	pop.incrementSupportedRegimentCount();
	return true;
}

std::string V2::Province::getRegimentName(const REGIMENTTYPE chosenType)
{
	std::stringstream str;
	str << ++unitNameCount[chosenType] << cardinalToOrdinal(unitNameCount[chosenType]); // 1st, 2nd, etc
	str << " " << name << " ";																				// Hamburg, Lyon, etc
	switch (chosenType)
	{
		case REGIMENTTYPE::irregular:
			str << "Irregulars";
			break;
		case REGIMENTTYPE::infantry:
			str << "Infantry";
			break;
		case REGIMENTTYPE::cavalry:
			str << "Cavalry";
			break;
		case REGIMENTTYPE::artillery:
			str << "Artillery";
			break;
		case REGIMENTTYPE::manowar:
			str << "Man'o'war";
			break;
		case REGIMENTTYPE::frigate:
			str << "Frigate";
			break;
		case REGIMENTTYPE::clipper_transport:
			str << "Clipper Transport";
			break;
	}
	return str.str();
}

std::pair<int, int> V2::Province::getAvailableSoldierCapacity() const
{
	auto soldierCap = 0;
	auto draftCap = 0;
	const auto provincePop = getTotalPopulation();
	for (const auto& soldier: pops)
	{
		if (soldier->getType() == "soldiers")
		{
			// unused capacity is the size of the pop minus the capacity already used, or 0, if it's already overdrawn
			soldierCap += std::max(soldier->getSize() - getRequiredPopForRegimentCount(soldier->getSupportedRegimentCount()), 0);
		}
		else if (soldier->getType() == "farmers" || soldier->getType() == "labourers")
		{
			// unused capacity is the size of the pop in excess of 10% of the province pop, or 0, if it's already too small
			draftCap += std::max(soldier->getSize() - int(0.10 * provincePop), 0);
		}
	}
	return std::pair<int, int>(soldierCap, draftCap);
}
