#include "Country.h"
#include "../../Mappers/CountryMappings/CountryMappings.h"
#include "../../Mappers/CultureMapper/CultureMapper.h"
#include "../../Mappers/GovernmentMapper/GovernmentMapper.h"
#include "../../Mappers/LeaderTraits/LeaderTraitMapper.h"
#include "../../Mappers/PartyNames/PartyNameMapper.h"
#include "../../Mappers/PartyTypes/PartyTypeMapper.h"
#include "../../Mappers/RegimentCosts/RegimentCostsMapper.h"
#include "../../Mappers/ReligionMapper/ReligionMapper.h"
#include "../../Mappers/StartingInventionMapper/StartingInventionMapper.h"
#include "../../Mappers/StartingTechMapper/StartingTechMapper.h"
#include "../../Mappers/TechGroups/TechGroupsMapper.h"
#include "../../Mappers/TechSchools/TechSchoolMapper.h"
#include "../../Mappers/Unreleasables/Unreleasables.h"
#include "../Flags/Flags.h"
#include "CommonFunctions.h"
#include "Configuration.h"
#include "Log.h"
#include "OSCompatibilityLayer.h"
#include <algorithm>
#include <cmath>
#include <ranges>

V2::Country::Country(const std::string& countriesFileLine,
	 const bool _dynamicCountry,
	 const mappers::PartyNameMapper& partyNameMapper,
	 const mappers::PartyTypeMapper& partyTypeMapper):
	 dynamicCountry(_dynamicCountry)
{
	// Load from a country file, if one exists. Otherwise rely on defaults.
	auto start = countriesFileLine.find_first_of('/');
	start++;
	const auto size = countriesFileLine.find_last_of('\"') - start;
	const auto filename = countriesFileLine.substr(start, size);
	details = CountryDetails(filename);
	tag = countriesFileLine.substr(0, 3);
	commonCountryFile = Localisation::convert(filename);
	modCommons = ModCommons(tag, filename);
	initParties(partyNameMapper, partyTypeMapper);
}

V2::Country::Country(std::string _tag,
	 const std::string& _commonCountryFile,
	 const mappers::PartyNameMapper& partyNameMapper,
	 const mappers::PartyTypeMapper& partyTypeMapper):
	 tag(std::move(_tag)),
	 commonCountryFile(Localisation::convert(_commonCountryFile))
{
	newCountry = true;
	dynamicCountry = false;

	initParties(partyNameMapper, partyTypeMapper);
}

void V2::Country::initParties(const mappers::PartyNameMapper& partyNameMapper, const mappers::PartyTypeMapper& partyTypeMapper)
{
	// Check mod parties first
	std::vector<Party> parties;
	if (!modCommons.getParties().empty())
		parties = modCommons.getParties();
	else
		parties = details.parties;

	// We're a new nation so no parties are specified. Grab some.
	if (parties.empty())
		loadPartiesFromBlob(partyNameMapper, partyTypeMapper); // Can load also for mod, only names are used

	// set a default ruling party
	for (const auto& party: parties)
	{
		// We're pinging against this date only to protect against later-game parties.
		if (party.isActiveOn(date("1836.1.1")))
		{
			// This will get overridden if this country is initialized against extant EU4 country.
			details.rulingParty = party.getName();
			break;
		}
	}
}

void V2::Country::loadPartiesFromBlob(const mappers::PartyNameMapper& partyNameMapper, const mappers::PartyTypeMapper& partyTypeMapper)
{
	size_t ideology = 0;
	for (const auto& [partyName, partyLanguageMap]: partyNameMapper.getPartyToLanguageMap())
	{
		auto partyKey = tag + '_' + partyName;
		auto languageMap = partyLanguageMap.getLanguageToNameMap();
		auto partyType = partyTypeMapper.getPartyTypeByIdeology(partyName);
		if (!partyType)
		{
			Log(LogLevel::Warning) << "Party type " << partyName << " has no entry in party_blobs.txt!";
			continue;
		}
		partyType->setName(partyKey);
		Party newParty(*partyType);
		details.parties.push_back(newParty);
		localisation.setPartyKey(ideology, partyKey);

		for (const auto& [language, name]: languageMap)
			localisation.setPartyName(ideology, language, name);

		++ideology;
	}
}

void V2::Country::initFromEU4Country(const EU4::Regions& eu4Regions,
	 std::shared_ptr<EU4::Country> _srcCountry,
	 const mappers::TechSchoolMapper& techSchoolMapper,
	 const mappers::CultureMapper& cultureMapper,
	 const mappers::IdeaEffectMapper& ideaEffectMapper,
	 const mappers::ReligionMapper& religionMapper,
	 const mappers::ProvinceMapper& provinceMapper,
	 const mappers::GovernmentMapper& governmentMapper,
	 const mappers::CountryMappings& countryMapper)
{
	srcCountry = _srcCountry;

	if (!srcCountry->getRandomName().empty())
		newCountry = true;

	auto possibleFilename = getFileFromTag("blankMod/output/history/countries", tag);
	if (!possibleFilename)
	{
		possibleFilename = getFileFromTag(theConfiguration.getVic2Path() / "history/countries", tag);
	}

	if (!possibleFilename)
	{
		auto countryName = commonCountryFile;
		countryName = countryName.filename();
		details.filename = tag + " - " + countryName.string();
	}
	else
	{
		details.filename = *possibleFilename;
	}

	// Color
	nationalColors = srcCountry->getNationalColors();

	// Localization
	localisation.setTag(tag);
	localisation.readFromCountry(*srcCountry);

	// Capital
	const auto oldCapital = srcCountry->getCapital();
	const auto& potentialCapitals = provinceMapper.getVic2ProvinceNumbers(oldCapital);
	if (!potentialCapitals.empty())
		details.capital = potentialCapitals.front();

	// HRE / Emperors
	details.inHRE = srcCountry->getInHRE();
	details.holyRomanEmperor = srcCountry->getHolyRomanEmperor();
	if (!theConfiguration.isVN())
		details.celestialEmperor = srcCountry->getCelestialEmperor();

	// religion
	setReligion(_srcCountry->getReligion(), religionMapper);

	// culture - accepted cultures are irrelevant at this stage and we decided not to use eu4's sources at all.
	setPrimaryCulture(cultureMapper, eu4Regions);

	// Government
	determineGovernmentType(ideaEffectMapper, governmentMapper);

	// Apply government effects to reforms
	finalizeInvestments(ideaEffectMapper);

	//  Politics
	resolvePolitics();

	// Generate Reforms
	reforms = Reforms(details, *srcCountry);

	// Relations
	generateRelations(countryMapper);

	// Literacy and Tech school
	calculateLiteracy();
	determineTechSchool(techSchoolMapper);

	// Consciousness
	calculateConsciousness();

	// Misc
	buildCanals();
	setHPMFlags();
}

void V2::Country::setHPMFlags()
{
	if (!theConfiguration.isHpmEnabled())
		return;

	if (srcCountry->getNewWorld())
		details.countryFlags.emplace("new_world_nation");
}


void V2::Country::calculateConsciousness()
{
	const auto& legitimacy = srcCountry->getLegitimacy();
	const auto& stability = srcCountry->getStability();
	const auto& autonomy = srcCountry->getAverageAutonomy();

	// Range is [1-4] for starting countries.
	details.consciousness = 2 + (0.5 + (50 - legitimacy) / 100) - stability / 3;
	details.nonstateConsciousness = details.consciousness * autonomy / 100;
}

void V2::Country::setReligion(const std::string& religion, const mappers::ReligionMapper& religionMapper)
{
	// EU4 keeps no religion for some dead nations. If they are ever released, events in Noculture.txt give them the religion of their capital.
	if (religion.empty() && srcCountry->getProvinces().empty())
		return;

	std::optional<std::string> match = religionMapper.getVic2Religion(religion);
	if (!match)
	{
		Log(LogLevel::Warning) << "No religion mapping defined for " << religion << " (" << srcCountry->getTag() << " -> " << tag << ')';
	}
	else
	{
		details.religion = *match;
	}
}

void V2::Country::setPrimaryCulture(const mappers::CultureMapper& cultureMapper, const EU4::Regions& eu4Regions)
{
	const auto oldCapital = srcCountry->getCapital();

	// primary culture
	auto primCulture = srcCountry->getPrimaryCulture();
	if (primCulture.empty())
	{
		primCulture = "noculture";
		Log(LogLevel::Warning) << "No primary culture for " << srcCountry->getTag()
									  << "! Using noculture. (Is this a CK2 import? Forgot to fix CK2 converter culture/religion bugs?)";
	}

	const auto& matched = cultureMapper.cultureMatch(eu4Regions, primCulture, details.religion, oldCapital, srcCountry->getTag());
	if (!matched)
	{
		Log(LogLevel::Warning) << "No culture mapping defined for " << primCulture << " (" << srcCountry->getTag() << " -> " << tag << ')';
	}
	else
	{
		details.primaryCulture = *matched;
		details.eu4PrimaryCulture = primCulture;
	}
}

V2::NationalValue V2::Country::getNationalValueScores() const
{
	NationalValue investments;
	investments.order = details.nationalValues.order;
	investments.liberty = details.nationalValues.liberty;
	investments.equality = details.nationalValues.equality;
	return investments;
}

V2::Relation& V2::Country::getRelation(const std::string& target)
{
	const auto& relation = relations.find(target);
	if (relation != relations.end())
		return relation->second;
	Relation newRelation(target);
	relations.insert(std::make_pair(target, newRelation));
	const auto& newRelRef = relations.find(target);
	return newRelRef->second;
}

void V2::Country::absorbColony(Country& vassal)
{
	// change province ownership and drop provinces to colony status.
	// We are NOT dropping colonial nation cores, so the player may release the nation manually if desired.
	for (auto& province: vassal.getProvinces())
	{
		province.second->setOwner(tag);
		province.second->setController(tag);
		if (!province.second->isColony())
			province.second->setColonial(2);
		province.second->setTerritorialCore(true);
	}
	vassal.provinces.clear();

	// take vassal's armies
	srcCountry->takeArmies(vassal.getSourceCountry());

	// assume the vassal's decisions (just canals, at the moment)
	for (const auto& decision: vassal.decisions)
		decisions.insert(decision);
	vassal.decisions.clear();
}

void V2::Country::determineGovernmentType(const mappers::IdeaEffectMapper& ideaEffectMapper, const mappers::GovernmentMapper& governmentMapper)
{
	const auto& possibleGovernment = governmentMapper.matchGovernment(srcCountry->getGovernment());
	if (possibleGovernment)
		details.government = *possibleGovernment;

	for (const auto& reformStr: srcCountry->getReforms())
	{
		auto enforce = ideaEffectMapper.getEnforceFromIdea(reformStr);
		if (enforce)
			details.government = *enforce;
	}

	// Almost but not quite. Hardcoded but hey.
	if (srcCountry->isRevolutionary())
	{
		details.government = "bourgeois_dictatorship";
	}
}

void V2::Country::finalizeInvestments(const mappers::IdeaEffectMapper& ideaEffectMapper)
{
	// Collect and finalize all idea/reform/government effects. We have combined reforms + ideas incoming, but lack government component (the last 33%)
	// Resulting scores for all of these will be between -5 and 5, with 0 being average and ignored.
	// Each point above or below 5 should alter absolute values by 10%.
	const auto& government = details.government;

	details.technologies.army = addGovernmentEffect(srcCountry->getArmy(), ideaEffectMapper.getArmyFromIdea(government));
	details.technologies.navy = addGovernmentEffect(srcCountry->getNavy(), ideaEffectMapper.getNavyFromIdea(government));
	details.technologies.commerce = addGovernmentEffect(srcCountry->getCommerce(), ideaEffectMapper.getCommerceFromIdea(government));
	details.technologies.industry = addGovernmentEffect(srcCountry->getIndustry(), ideaEffectMapper.getIndustryFromIdea(government));
	details.technologies.culture = addGovernmentEffect(srcCountry->getCulture(), ideaEffectMapper.getCultureFromIdea(government));

	details.reforms.slavery = addGovernmentEffect(srcCountry->getSlavery(), ideaEffectMapper.getSlaveryFromIdea(government));
	details.reforms.upper_house_composition =
		 addGovernmentEffect(srcCountry->getUpper_house_composition(), ideaEffectMapper.getUpper_house_compositionFromIdea(government));
	details.reforms.vote_franchise = addGovernmentEffect(srcCountry->getVote_franchise(), ideaEffectMapper.getVote_franchiseFromIdea(government));
	details.reforms.voting_system = addGovernmentEffect(srcCountry->getVoting_system(), ideaEffectMapper.getVoting_systemFromIdea(government));
	details.reforms.public_meetings = addGovernmentEffect(srcCountry->getPublic_meetings(), ideaEffectMapper.getPublic_meetingsFromIdea(government));
	details.reforms.press_rights = addGovernmentEffect(srcCountry->getPress_rights(), ideaEffectMapper.getPress_rightsFromIdea(government));
	details.reforms.trade_unions = addGovernmentEffect(srcCountry->getTrade_unions(), ideaEffectMapper.getTrade_unionsFromIdea(government));
	details.reforms.political_parties = addGovernmentEffect(srcCountry->getPolitical_parties(), ideaEffectMapper.getPolitical_partiesFromIdea(government));

	details.nationalValues.liberty = addGovernmentEffect(srcCountry->getLiberty(), ideaEffectMapper.getLibertyFromIdea(government));
	details.nationalValues.equality = addGovernmentEffect(srcCountry->getEquality(), ideaEffectMapper.getEqualityFromIdea(government));
	details.nationalValues.order = addGovernmentEffect(srcCountry->getOrder(), ideaEffectMapper.getOrderFromIdea(government));

	details.upperHouses.reactionary = addGovernmentEffect(srcCountry->getReactionary(), ideaEffectMapper.getReactionaryFromIdea(government));
	details.upperHouses.liberal = addGovernmentEffect(srcCountry->getLiberal(), ideaEffectMapper.getLiberalFromIdea(government));

	details.literacyInvestment = addGovernmentEffect(srcCountry->getLiteracy(), ideaEffectMapper.getLiteracyFromIdea(government));

	// Finally a patch for those silly democracies that go too low.
	if (details.government == "democracy" && details.reforms.vote_franchise < -2.5)
		details.reforms.vote_franchise = -2;
	if (details.government == "democracy" && details.reforms.upper_house_composition < 0)
		details.reforms.upper_house_composition = 1;
}

double V2::Country::addGovernmentEffect(const double investment, const std::optional<int>& governmentEffect)
{
	if (!governmentEffect || *governmentEffect == 0)
		return investment;
	return (2 * investment + *governmentEffect) / 3;
}

void V2::Country::resolvePolitics()
{
	details.upperHouseReactionary = static_cast<int>(5 * (1 + details.upperHouses.reactionary * 20 / 100));
	details.upperHouseLiberal = static_cast<int>(10 * (1 + details.upperHouses.liberal * 20 / 100));
	details.upperHouseConservative = 100 - (details.upperHouseReactionary + details.upperHouseLiberal);

	if (srcCountry->isRevolutionary())
	{
		details.upperHouseReactionary = static_cast<int>(details.upperHouseReactionary / 3);
		details.upperHouseLiberal = static_cast<int>(details.upperHouseLiberal * 3);
		details.upperHouseConservative = 100 - (details.upperHouseReactionary + details.upperHouseLiberal);
	}

	std::string ideology;

	auto liberalEffect = details.upperHouses.liberal;
	const auto reactionaryEffect = details.upperHouses.reactionary;

	if (srcCountry->isRevolutionary())
	{
		liberalEffect += 10;
	}

	if (liberalEffect >= 2 * reactionaryEffect)
	{
		ideology = "liberal";
		details.upperHouseLiberal = static_cast<int>(details.upperHouseLiberal * 1.1);
		details.upperHouseConservative = 100 - (details.upperHouseReactionary + details.upperHouseLiberal);
	}
	else if (reactionaryEffect >= 2 * liberalEffect)
	{
		ideology = "reactionary";
		details.upperHouseReactionary = static_cast<int>(details.upperHouseReactionary * 1.1);
		details.upperHouseConservative = 100 - (details.upperHouseReactionary + details.upperHouseLiberal);
	}
	else
	{
		ideology = "conservative";
	}

	for (const auto& party: getActiveParties())
	{
		if (party.isActiveOn(date("1836.1.1")) && party.getIdeology() == ideology)
		{
			details.rulingParty = party.getName();
			break;
		}
	}
}

const std::vector<V2::Party>& V2::Country::getActiveParties() const
{
	return modCommons.getParties().empty() ? details.parties : modCommons.getParties();
}

std::shared_ptr<V2::UnitNames> V2::Country::getUnitNames() const
{
	return modCommons.getUnitNames() ? modCommons.getUnitNames() : details.unitNames;
}

void V2::Country::generateRelations(const mappers::CountryMappings& countryMapper)
{
	for (auto srcRelation: srcCountry->getRelations())
	{
		const auto& V2Tag = countryMapper.getV2Tag(srcRelation.first);
		if (V2Tag)
		{
			Relation newRelations(*V2Tag, srcRelation.second);
			relations.insert(std::make_pair(*V2Tag, newRelations));
		}
	}
}

void V2::Country::calculateLiteracy()
{
	details.literacy = 0.4;

	static const std::set<std::string> literateReligions = {"protestant", "anglican", "confucian", "reformed"};
	if (literateReligions.contains(srcCountry->getReligion()))
		details.literacy += 0.1;

	static const std::set<std::string> literacyModifiers = {"the_school_establishment_act",
		 "sunday_schools",
		 "the_education_act",
		 "monastic_education_system",
		 "western_embassy_mission"};
	for (const auto& modifier: literacyModifiers)
		if (srcCountry->hasModifier(modifier))
			details.literacy += 0.05;

	details.literacy += getSchoolLiteracy();

	if (details.literacy > theConfiguration.getMaxLiteracy())
	{
		details.literacy = theConfiguration.getMaxLiteracy();
	}

	// Finally apply collective national literacy modifier.

	details.literacy *= 1 + details.literacyInvestment * 10 / 100;
}

double V2::Country::getSchoolLiteracy() const
{
	// Universities grant at most 10% literacy, with either having 10 or when having them in 10% of provinces, whichever comes sooner.
	// Colleges do half of what universities do.

	const auto& sourceProvinces = srcCountry->getProvinces();
	const auto numProvinces = sourceProvinces.size();
	auto numColleges = 0;
	auto numUniversities = 0;

	for (const auto& province: sourceProvinces)
	{
		if (province->hasBuilding("college"))
			numColleges++;
		if (province->hasBuilding("university"))
			numUniversities++;
	}

	double collegeBonus1 = 0;
	double universityBonus1 = 0;
	if (numProvinces > 0)
	{
		collegeBonus1 = static_cast<double>(numColleges) / numProvinces;
		universityBonus1 = static_cast<double>(numUniversities) * 2 / numProvinces;
	}
	const auto collegeBonus2 = numColleges * 0.005;
	const auto universityBonus2 = numUniversities * 0.01;

	const auto collegeBonus = std::min(std::max(collegeBonus1, collegeBonus2), 0.05);
	const auto universityBonus = std::min(std::max(universityBonus1, universityBonus2), 0.1);

	return collegeBonus + universityBonus;
}

void V2::Country::determineTechSchool(const mappers::TechSchoolMapper& techSchoolMapper)
{
	details.techSchool = techSchoolMapper.findBestTechSchool(details.technologies.army,
		 details.technologies.commerce,
		 details.technologies.culture,
		 details.technologies.industry,
		 details.technologies.navy);
}

void V2::Country::buildCanals()
{
	for (const auto& prov: srcCountry->getProvinces())
	{
		if (prov->hasGreatProject("suez_canal"))
			decisions.insert("enable_suez_canal");
		if (prov->hasGreatProject("kiel_canal"))
			decisions.insert("enable_kiel_canal");
		if (prov->hasGreatProject("panama_canal"))
			decisions.insert("enable_panama_canal");
	}
}

// used only for countries which are NOT converted (i.e. unions, dead countries, etc)
void V2::Country::initFromHistory(const mappers::Unreleasables& unreleasablesMapper,
	 const mappers::PartyNameMapper& partyNameMapper,
	 const mappers::PartyTypeMapper& partyTypeMapper)
{
	// Ping unreleasable_tags for this country's TAG
	details.isReleasableVassal = unreleasablesMapper.isTagReleasable(tag);

	// Don't fire up Details if there's no point.
	auto possibleFilename = getFileFromTag("blankMod/output/history/countries", tag);
	if (!possibleFilename)
		possibleFilename = getFileFromTag(theConfiguration.getVic2Path() / "history/countries", tag);
	if (!possibleFilename)
	{
		auto countryName = commonCountryFile;
		countryName = countryName.filename();
		details.filename = tag + " - " + countryName.string();
		return;
	}
	details = CountryDetails(*possibleFilename);
	// Country's own history can also forbid its release.
	if (!unreleasablesMapper.isTagReleasable(tag))
		details.isReleasableVassal = false;
	initParties(partyNameMapper, partyTypeMapper);
}

void V2::Country::addProvince(std::shared_ptr<Province> _province)
{
	const auto& itr = provinces.find(_province->getID());
	if (itr != provinces.end())
		Log(LogLevel::Error) << "Inserting province " << _province->getID() << " multiple times (addProvince())";
	provinces.insert(make_pair(_province->getID(), _province));
}

void V2::Country::moveCapitalToOwnedProvince(const mappers::ProvinceMapper& provinceMapper)
{
	if (!srcCountry)
		return;

	// Provinces of the capital's link may end up with different owners. Take the first one that's ours. If none are, the capital remains in the
	// first one.
	const auto& potentialCapitals = provinceMapper.getVic2ProvinceNumbers(srcCountry->getCapital());
	const auto& ownedCapital = std::ranges::find_if(potentialCapitals, [this](const int provinceID) {
		return provinces.contains(provinceID);
	});
	if (ownedCapital != potentialCapitals.end())
		details.capital = *ownedCapital;
}

void V2::Country::addState(std::shared_ptr<State> newState, const mappers::PortProvinces& portProvincesMapper)
{
	int highestNavalLevel = 0;
	std::shared_ptr<Province> navalBaseProvince;

	states.push_back(newState);
	auto newProvinces = newState->getProvinces();

	std::set<int> newProvinceNums;
	for (const auto& province: newProvinces)
	{
		newProvinceNums.insert(province->getID());
	}
	auto portProvinces = Army::getPortProvinces(newProvinceNums, provinces, portProvincesMapper);

	for (const auto& province: newProvinces)
	{
		auto itr = provinces.find(province->getID());
		if (itr == provinces.end())
		{
			provinces.insert(make_pair(province->getID(), province));
		}

		// find the province with the highest naval base level
		const auto isPortProvince = std::find(portProvinces.begin(), portProvinces.end(), province->getID()) != portProvinces.end();
		if (province->getNavalBaseLevel() > highestNavalLevel && isPortProvince)
		{
			highestNavalLevel = province->getNavalBaseLevel();
			navalBaseProvince = province;
		}
		province->setNavalBaseLevel(0);
	}
	if (navalBaseProvince)
	{
		navalBaseProvince->setNavalBaseLevel(highestNavalLevel);
	}
}

void V2::Country::convertLeaders(const mappers::LeaderTraitMapper& leaderTraitMapper)
{
	if (!srcCountry)
		return;
	if (provinces.empty())
		return;
	auto eu4Leaders = srcCountry->getMilitaryLeaders();
	if (eu4Leaders.empty())
		return;

	for (const auto& eu4Leader: eu4Leaders)
	{
		if (eu4Leader.isFemale())
			continue; // Sorry. No female generals or admirals.
		Leader newLeader(eu4Leader, leaderTraitMapper);
		leaders.push_back(newLeader);
	}
}

void V2::Country::convertUncivReforms(const CIV_ALGORITHM techGroupAlgorithm,
	 const double topTech,
	 const int topInstitutions,
	 const mappers::TechGroupsMapper& techGroupsMapper)
{
	switch (techGroupAlgorithm)
	{
		case (CIV_ALGORITHM::older):
			oldCivConversionMethod();
			break;
		case (CIV_ALGORITHM::newer):
			newCivConversionMethod(topTech, topInstitutions, techGroupsMapper);
			break;
		default:
			break;
	}
}

// civilization level conversion method for games up to 1.18
void V2::Country::oldCivConversionMethod()
{
	if (!srcCountry)
		return;

	static const std::set<std::string> civilizedTechGroups = {"western", "high_american", "eastern", "ottoman"};
	if (civilizedTechGroups.contains(srcCountry->getTechGroup()) || srcCountry->numEmbracedInstitutions() >= 7) // civilized, do nothing
	{
		details.civilized = true;
		return;
	}

	const auto totalTechs = srcCountry->getMilTech() + srcCountry->getAdmTech();
	const auto militaryDev = srcCountry->getMilTech() / totalTechs;
	const auto socioEconDev = srcCountry->getAdmTech() / totalTechs;
	uncivReforms = UncivReforms(getOldWesternizationProgress(), militaryDev, socioEconDev, *this);
}

int V2::Country::getOldWesternizationProgress() const
{
	static const std::set<std::string> americanTechGroups = {"north_american", "mesoamerican", "south_american", "new_world", "andean"};
	static const std::map<std::string, int> techGroupProgress =
		 {{"muslim", 44}, {"indian", 40}, {"chinese", 36}, {"nomad_group", 30}, {"sub_saharan", 20}, {"central_african", 20}, {"east_african", 20}};

	const auto& techGroup = srcCountry->getTechGroup();
	const auto institutions = srcCountry->numEmbracedInstitutions();
	const auto openToWorld = srcCountry->getIsolationism() == 0;

	if (americanTechGroups.contains(techGroup) && institutions <= 3)
		return 0;

	// Most favourable of tech group, institutions and isolationism wins.
	auto progress = 0;
	if (const auto& groupItr = techGroupProgress.find(techGroup); groupItr != techGroupProgress.end())
		progress = groupItr->second;
	if (openToWorld)
		progress = std::max(progress, 40);
	if (institutions >= 6)
		progress = std::max(progress, openToWorld ? 50 : 44);
	else if (institutions == 5)
		progress = std::max(progress, 36);
	else if (institutions == 4)
		progress = std::max(progress, 20);

	if (progress == 0)
		Log(LogLevel::Warning) << "Unhandled tech group (" << techGroup << " with " << institutions << " institutions) for " << tag << " - giving no reforms";
	return progress;
}

// civilization level conversion method for games 1.19+
void V2::Country::newCivConversionMethod(double topTech, int topInstitutions, const mappers::TechGroupsMapper& techGroupsMapper)
{
	if (!srcCountry)
		return;

	auto totalTechs = srcCountry->getMilTech() + srcCountry->getAdmTech() + srcCountry->getDipTech();

	// set civilization cut off for 6 techs behind the the tech leader (30 years behind tech)
	// set number for civilization level based on techs and institutions
	// at 31 techs behind completely uncivilized
	// each institution behind is equivalent to 2 techs behind

	auto civLevel = (totalTechs + 31.0 - topTech) * 4;
	civLevel = civLevel + (static_cast<double>(srcCountry->numEmbracedInstitutions()) - topInstitutions) * 8;
	civLevel = std::clamp(civLevel, 0.0, 100.0);

	const auto& techGroup = srcCountry->getTechGroup();
	const auto foreignWeapons = techGroupsMapper.hasForeignWeapons(techGroup, civLevel);
	const auto foreignArtillery = techGroupsMapper.hasForeignArtillery(techGroup, civLevel);

	if (theConfiguration.getEuroCentrism() == Configuration::EUROCENTRISM::EuroCentric)
	{
		// For eurocentric setups, we do some overrides. Literacy is boosted or reduced according to specs
		details.literacy *= 1 + (static_cast<double>(techGroupsMapper.getLiteracyFromTechGroup(techGroup)) - 5.0) * 10.0 / 100.0;
		// Westernization=10 countries must be civilized even if lagging behind in tech and scores, otherwise we scale it according to config file.
		if (techGroupsMapper.getWesternizationFromTechGroup(techGroup) == 10)
			civLevel = 100;
		else
			civLevel = civLevel * (static_cast<double>(techGroupsMapper.getWesternizationFromTechGroup(techGroup)) / 10.0);
	}

	// Hardcoded exception for shinto countries so japan-likes may retain high industrialization potential
	if (details.religion == "shinto")
		details.literacy *= theConfiguration.getMaxLiteracy();
	else
		details.literacy *= theConfiguration.getMaxLiteracy() * (pow(10, civLevel / 100 * 0.9 + 0.1) / 10);

	details.literacy *= yearCapFactor(theConfiguration.getVic2StartDate());

	if (static_cast<int>(civLevel) == 100)
	{
		details.civilized = true;
		details.industryFactor = techGroupsMapper.getIndustryFromTechGroup(techGroup) / 5.0; // ranges 0.0-2.0
	}

	if (details.civilized == false)
	{
		totalTechs = totalTechs - srcCountry->getDipTech();
		const auto militaryDev = srcCountry->getMilTech() / totalTechs;
		const auto socioEconDev = srcCountry->getAdmTech() / totalTechs;
		uncivReforms = UncivReforms(lround(civLevel), militaryDev, socioEconDev, *this, theConfiguration.isHpmEnabled());
		if (foreignWeapons)
			uncivReforms->adoptForeignWeapons(*this);
		if (foreignArtillery)
			uncivReforms->adoptForeignArtillery(*this);
	}
}

double V2::Country::yearCapFactor(const date& startDate)
{
	/*
	Drop nominal literacy and industry according to starting date. The curve is crafted to hit the following percentage points:
	1836: 1
	1821: 0.85
	1750: 0.5
	1650: 0.3
	1490: 0.2
	1350: 0.15
	It will fail to hit those points exactly but won't err by much.
	*/

	if (startDate >= HARD_ENDING_DATE)
		return 1;

	const auto currentYear = std::fmax(startDate.diffInYears(date("0.1.1")), 0);
	return (0.1 + 4'614'700 * currentYear) / (1 + static_cast<double>(103'810'000.0f) * currentYear - 54'029 * pow(currentYear, 2));
}

void V2::Country::addRailroadtoCapitalState() const
{
	for (const auto& state: states)
	{
		if (state->provInState(details.capital))
		{
			state->addRailroads();
			break;
		}
	}
}

void V2::Country::convertLandlessReforms(const Country& capitalOwner) // Use current capital owner to set up.
{
	// We can only copy reforms from the same civilized-level nation. This means India might be uncivilized, but inherit britain's civilized reforms,
	// which come into play once it is released and westernizes.

	if (capitalOwner.isCivilized())
	{
		reforms = capitalOwner.getReforms();
	}
	else
	{
		uncivReforms = capitalOwner.getUncivReforms();
	}
}

void V2::Country::setTechs(const mappers::StartingTechMapper& startingTechMapper,
	 const mappers::StartingInventionMapper& startingInventionMapper,
	 double armyScore,
	 double navyScore,
	 double cultureScore,
	 double industryScore,
	 double commerceScore)
{
	if (!details.civilized)
		return;

	const auto armyTechs = startingTechMapper.getTechsForGroupAndScore("army", armyScore);
	const auto navyTechs = startingTechMapper.getTechsForGroupAndScore("navy", navyScore);
	const auto cultureTechs = startingTechMapper.getTechsForGroupAndScore("culture", cultureScore);
	const auto industryTechs = startingTechMapper.getTechsForGroupAndScore("industry", industryScore);
	const auto commerceTechs = startingTechMapper.getTechsForGroupAndScore("commerce", commerceScore);

	techs.insert(armyTechs.begin(), armyTechs.end());
	techs.insert(navyTechs.begin(), navyTechs.end());
	techs.insert(cultureTechs.begin(), cultureTechs.end());
	techs.insert(industryTechs.begin(), industryTechs.end());
	techs.insert(commerceTechs.begin(), commerceTechs.end());

	inventions = startingInventionMapper.getInventionsForTechs(techs);
}

bool V2::Country::addFactory(std::shared_ptr<Factory> factory)
{
	if (!canBuildFactory(*factory))
		return false;

	// find a state to add the factory to, which meets the factory's requirements
	std::vector<std::pair<double, std::shared_ptr<State>>> candidates;
	for (const auto& candidate: states)
	{
		if (candidate->isColonial() || candidate->getFactoryCount() >= 8)
			continue;
		if (factory->requiresCoastal() && !candidate->isCoastal())
			continue;

		auto candidateScore = candidate->getSuppliedInputs(factory) * 100;
		candidateScore -= static_cast<double>(candidate->getFactoryCount()) * 10;
		candidateScore += candidate->getAverageInvestment();
		candidates.emplace_back(std::pair(candidateScore, candidate));
	}

	sort(candidates.begin(), candidates.end(), [](const std::pair<double, std::shared_ptr<State>>& lhs, const std::pair<double, std::shared_ptr<State>>& rhs) {
		if (lhs.first != rhs.first)
			return lhs.first > rhs.first;
		return lhs.second->getID() < rhs.second->getID();
	});

	if (candidates.empty())
		return false;

	candidates[0].second->addFactory(factory);
	details.numFactories++;
	return true;
}

void V2::Country::unlockFactory(const Factory& factory, const std::set<std::string>& technologies)
{
	techs.insert(technologies.begin(), technologies.end());
	if (const auto& requiredTech = factory.getRequiredTech(); !requiredTech.empty())
		techs.insert(requiredTech);
	if (const auto& requiredInvention = factory.getRequiredInvention(); !requiredInvention.empty())
	{
		inventions.insert(requiredInvention);
		startingInventions.insert(requiredInvention);
	}
}

bool V2::Country::canBuildFactory(const Factory& factory) const
{
	const auto& requiredTech = factory.getRequiredTech();
	if (!requiredTech.empty() && !techs.contains(requiredTech))
		return false;

	const auto& requiredInvention = factory.getRequiredInvention();
	return requiredInvention.empty() || inventions.contains(requiredInvention);
}

void V2::Country::setupPops(const double popWeightRatio,
	 const CIV_ALGORITHM popConversionAlgorithm,
	 const mappers::ProvinceMapper& provinceMapper,
	 const mappers::CustomPopShaping& popShapeTypes)
{
	// create the pops
	for (const auto& province: provinces | std::views::values)
		province->doCreatePops(popWeightRatio, *this, popConversionAlgorithm, provinceMapper, popShapeTypes);
}

void V2::Country::convertArmies(const mappers::RegimentCostsMapper& regimentCostsMapper,
	 const std::map<int, std::shared_ptr<Province>>& allProvinces,
	 const mappers::PortProvinces& portProvincesMapper,
	 const mappers::ProvinceMapper& provinceMapper)
{
	if (!srcCountry)
		return;
	if (provinces.empty())
		return;

	const auto& unitNames = getUnitNames();

	// set up armies with whatever regiments they deserve, rounded down
	// and keep track of the remainders for later
	for (auto& eu4Army: srcCountry->getArmies())
	{
		const auto army = std::make_shared<Army>(eu4Army,
			 tag,
			 details.civilized,
			 regimentCostsMapper,
			 allProvinces,
			 provinceMapper,
			 portProvincesMapper,
			 unitNames,
			 unitNameCount,
			 localisation.getLocalAdjective());
		if (army->success())
			armies.push_back(army); // That went well.
		// copy over remainders, if any.
		auto armyRemainders = army->getArmyRemainders();
		for (const auto& remainder: armyRemainders)
			countryRemainders[remainder.first] += remainder.second;
	}

	// allocate the remainders from the whole country to the armies according to their need, rounding up
	for (const auto& regimentType: countryRemainders | std::views::keys)
		allocateRemainder(regimentType, allProvinces, portProvincesMapper, provinceMapper);
}

void V2::Country::allocateRemainder(const REGIMENTTYPE regimentType,
	 const std::map<int, std::shared_ptr<Province>>& allProvinces,
	 const mappers::PortProvinces& portProvincesMapper,
	 const mappers::ProvinceMapper& provinceMapper)
{
	auto& remainder = countryRemainders.at(regimentType);
	while (remainder > 0.0)
	{
		const auto army = getArmyForRemainder(regimentType);
		if (!army)
			break;

		switch (army->addRegimentToArmy(regimentType,
			 allProvinces,
			 provinceMapper,
			 portProvincesMapper,
			 getUnitNames(),
			 unitNameCount,
			 localisation.getLocalAdjective()))
		{
			case AddRegimentToArmyResult::success:
				remainder -= 1.0;
				army->addRegimentRemainder(regimentType, -1.0);
				break;
			case AddRegimentToArmyResult::retry:
				break;
			case AddRegimentToArmyResult::fail:
				army->addRegimentRemainder(regimentType, -2000.0);
				break;
		}
	}
}

// find the army most in need of a regiment of this category
std::shared_ptr<V2::Army> V2::Country::getArmyForRemainder(const REGIMENTTYPE chosenType) const
{
	std::shared_ptr<Army> retval;
	auto retvalRemainder = -1000.0;
	for (const auto& army: armies)
	{
		// only add units to armies that originally had units of the same category
		if (army->hasRegimentsOfType(chosenType))
		{
			if (army->getRegimentRemainder(chosenType) > retvalRemainder)
			{
				retvalRemainder = army->getRegimentRemainder(chosenType);
				retval = army;
			}
		}
	}

	return retval;
}

std::string V2::Country::getColonialRegion() const
{
	if (!srcCountry)
		return std::string();
	return srcCountry->getColonialRegion();
}

std::optional<std::filesystem::path> V2::Country::getFileFromTag(const std::filesystem::path& directoryPath, const std::string& theTag) const
{
	auto foundFiles = commonItems::GetAllFilesInFolder(directoryPath);
	for (auto file: foundFiles)
	{
		if (theTag == file.string().substr(0, 3))
		{
			return file;
		}
	}

	return {};
}

void V2::Country::addPolicy(const std::string& partyName, const std::string& policy, const std::string& position)
{
	if (const auto& partyItr = std::find_if(details.parties.begin(),
			  details.parties.end(),
			  [partyName](const V2::Party& party) {
				  return party.getName() == partyName;
			  });
		 partyItr != details.parties.end())
		partyItr->addPolicy(policy, position);
}

void V2::Country::setHpmNationalValues()
{
	// Take nv_equality and nv_liberty from the Converter
	if (details.nationalValue == "nv_equality" || details.nationalValue == "nv_liberty")
		return;

	if (getProductionEfficiency() + getTradeEfficiency() >= 0.6)
		details.nationalValue = "nv_productivity";
	else if (srcCountry->getArmyTradition() > 50 || srcCountry->getNavyTradition() > 75 || srcCountry->getArmyProfessionalism() > 0.8)
		details.nationalValue = "nv_order";
	else if (srcCountry->getAbsolutism() > 75)
		details.nationalValue = "nv_autocracy";
	else
		details.nationalValue = "nv_tradition";
}

double V2::Country::getProductionEfficiency() const
{
	static const std::set<std::string> productionReforms = {"administrative_monarchy",
		 "administrative_republic",
		 "constitutional_republic",
		 "peasants_republic_legacy",
		 "general_estates_reform",
		 "peasants_republic"};
	static const std::vector<std::pair<std::string, double>> productionIdeas = {{"economic_ideas", 0.1}, {"custom_idea_production_efficiency", 0.05}};
	static const std::vector<std::pair<std::string, double>> productionPolicies = {{"the_combination_act", 0.2},
		 {"enlightened_aristocracy", 0.1},
		 {"the_transportation_act", 0.1},
		 {"the_statute_of_monopolies", 0.1},
		 {"taxation_with_representation", 0.1}};

	auto efficiency = hasAnyReform(productionReforms) ? 0.1 : 0.0;
	efficiency = addEfficiencies(efficiency, srcCountry->getNationalIdeas(), productionIdeas);
	return addEfficiencies(efficiency, srcCountry->getPolicies(), productionPolicies);
}

double V2::Country::getTradeEfficiency() const
{
	static const std::set<std::string> tradeReforms = {"constitutional_republic",
		 "imperial_city",
		 "dutch_republic_legacy",
		 "enforce_trader_privileges_reform",
		 "bengali_reform",
		 "free_city",
		 "dutch_republic"};
	static const std::vector<std::pair<std::string, double>> tradeIdeas = {{"trade_ideas", 0.1}, {"custom_idea_trade_efficiency", 0.05}};
	static const std::vector<std::pair<std::string, double>> tradePolicies = {{"the_statute_of_monopolies", 0.1},
		 {"the_banking_system", 0.1},
		 {"the_importation_act", 0.2},
		 {"cloth_quality_edict", 0.2},
		 {"encouragement_of_merchant_navy", 0.1},
		 {"public_road_act", 0.1}};

	auto efficiency = hasAnyReform(tradeReforms) ? 0.1 : 0.0;
	efficiency = addEfficiencies(efficiency, srcCountry->getNationalIdeas(), tradeIdeas);
	return addEfficiencies(efficiency, srcCountry->getPolicies(), tradePolicies);
}

bool V2::Country::hasAnyReform(const std::set<std::string>& reformNames) const
{
	return std::ranges::any_of(reformNames, [this](const std::string& reform) {
		return srcCountry->hasReform(reform);
	});
}

double V2::Country::addEfficiencies(double efficiency,
	 const std::set<std::string>& activeSources,
	 const std::vector<std::pair<std::string, double>>& efficiencySources)
{
	for (const auto& [source, sourceEfficiency]: efficiencySources)
		if (activeSources.contains(source))
			efficiency += sourceEfficiency;
	return efficiency;
}

bool V2::Country::isCountryOutsideVNScope(const mappers::ProvinceMapper& provinceMapper) const
{
	// Do we have provinces?
	if (provinces.empty())
		return false;

	// Are all of those provinces outside VN scope?
	bool outside = true;
	for (const auto& province: provinces)
		if (!provinceMapper.getEU4ProvinceNumbers(province.first).empty())
			outside = false;

	return outside;
}
