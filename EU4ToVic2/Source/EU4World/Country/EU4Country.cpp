#include "EU4Country.h"
#include "CommonRegexes.h"
#include "Configuration.h"
#include "EU4ActiveIdeas.h"
#include "EU4ActivePolicy.h"
#include "EU4CountryFlags.h"
#include "EU4CountryModifier.h"
#include "EU4GovernmentSection.h"
#include "EU4Technology.h"
#include "History/CountryHistory.h"
#include "Leader/EU4LeaderID.h"
#include "Log.h"
#include "OSCompatibilityLayer.h"
#include "ParserHelpers.h"
#include "Relations/EU4Relations.h"
#include "V2World/Localisation/Localisation.h"
#include <cmath>

EU4::Country::Country(std::string countryTag, const GameVersion& theVersion, std::istream& theStream, const mappers::IdeaEffectMapper& ideaEffectMapper):
	 tag(std::move(countryTag))
{
	registerKeys(theVersion);
	parseStream(theStream);
	clearRegisteredKeywords();

	// for countries lacking explicit culture/religion we grab the one in first history entry.
	if (primaryCulture.empty() && !historicalPrimaryCulture.empty())
		primaryCulture = historicalPrimaryCulture;
	if (religion.empty() && !historicalReligion.empty())
		religion = historicalReligion;

	// since custom_name was removed now we have to resort to this...
	if (tag[0] == 'D' && isdigit(tag[1]) && isdigit(tag[2]))
		customNation = true;

	determineJapaneseRelations();
	determineInvestments(ideaEffectMapper);
	determineLibertyDesire();
	filterLeaders();

	// finalize history data.
	if (government == "republic" || government == "theocracy")
		historicalEntry.monarchy = false;
}

void EU4::Country::registerKeys(const GameVersion& theVersion)
{
	registerNameAndColorKeys();
	registerStatusKeys(theVersion);
	registerRelationAndHistoryKeys();
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void EU4::Country::registerNameAndColorKeys()
{
	registerKeyword("name", [this](const std::string& unused, std::istream& theStream) {
		name = commonItems::singleString(theStream).getString();
		// this is win1252 name, so convert to UTF8 before normalizing it.
		name = commonItems::convertWin1252ToUTF8(name);
		name = commonItems::normalizeUTF8Path(name); // normalize due to disk export!
	});
	// obsolete since 1.30 if not earlier. It used to be tied to random nations, then custom nations.
	// Now custom nations store their name in the same name field as regular ones, making identification bit more difficult.
	registerKeyword("custom_name", [this](const std::string& unused, std::istream& theStream) {
		randomName = V2::Localisation::convert(commonItems::singleString(theStream).getString());
		customNation = true;
	});
	registerKeyword("adjective", [this](const std::string& unused, std::istream& theStream) {
		adjective = commonItems::singleString(theStream).getString();
	});
	// This is obsolete and not applicable from at least 1.19+, probably further back
	registerKeyword("map_color", [this](const std::string& unused, std::istream& theStream) {
		auto colorColor = commonItems::Color::Factory{}.getColor(theStream);
		colorColor.RandomlyFluctuate(30);
		// Countries whose colors are included in the object here tend to be generated countries,
		// i.e. colonial nations which take on the color of their parent. To help distinguish
		// these countries from their parent's other colonies we randomly adjust the color.
		nationalColors.setMapColor(colorColor);
	});
	registerKeyword("colors", [this](const std::string& colorsString, std::istream& theStream) {
		nationalColors = NationalSymbol(theStream);
	});
}

void EU4::Country::registerStatusKeys(const GameVersion& theVersion)
{
	registerKeyword("capital", [this](const std::string& unused, std::istream& theStream) {
		capital = commonItems::singleInt(theStream).getInt();
	});
	registerKeyword("technology_group", [this](const std::string& unused, std::istream& theStream) {
		techGroup = commonItems::singleString(theStream).getString();
	});
	registerKeyword("liberty_desire", [this](const std::string& unused, std::istream& theStream) {
		libertyDesire = commonItems::singleDouble(theStream).getDouble();
	});
	registerKeyword("institutions", [this](const std::string& unused, std::istream& theStream) {
		for (auto institution: commonItems::intList(theStream).getInts())
			if (institution == 1)
				embracedInstitutions.push_back(true);
			else
				embracedInstitutions.push_back(false);
	});
	registerKeyword("isolationism", [this](const std::string& unused, std::istream& theStream) {
		isolationism = commonItems::singleInt(theStream).getInt();
	});
	registerKeyword("primary_culture", [this](const std::string& unused, std::istream& theStream) {
		primaryCulture = commonItems::singleString(theStream).getString();
	});
	registerKeyword("religion", [this](const std::string& unused, std::istream& theStream) {
		const commonItems::singleString theReligion(theStream);
		religion = theReligion.getString();
	});
	// Obsolete since 1.26.0
	registerKeyword("score", [this](const std::string& unused, std::istream& theStream) {
		score = commonItems::singleDouble(theStream).getDouble();
	});
	// Relevant since 1.20 but we only use it for 1.26+
	registerKeyword("age_score", [this, theVersion](std::istream& theStream) {
		loadAgeScore(theStream, theVersion);
	});
	registerKeyword("stability", [this](const std::string& unused, std::istream& theStream) {
		stability = commonItems::singleDouble(theStream).getDouble();
	});
	registerKeyword("technology", [this](const std::string& unused, std::istream& theStream) {
		const EU4Technology techBlock(theStream);
		admTech = techBlock.getAdm();
		dipTech = techBlock.getDip();
		milTech = techBlock.getMil();
	});
	registerRegex("flags|hidden_flags|variables", [this](const std::string& unused, std::istream& theStream) {
		const EU4CountryFlags flagsBlock(theStream);
		for (const auto& flag: flagsBlock.getFlags())
			flags.insert(flag);
	});
	registerKeyword("modifier", [this](const std::string& unused, std::istream& theStream) {
		const EU4CountryModifier newModifier(theStream);
		if (!newModifier.getModifier().empty())
			modifiers.insert(newModifier.getModifier());
	});
	registerKeyword("government", [this, theVersion](std::istream& theStream) {
		loadGovernment(theStream, theVersion);
	});
}

void EU4::Country::registerRelationAndHistoryKeys()
{
	registerKeyword("active_relations", [this](const std::string& unused, std::istream& theStream) {
		const EU4Relations activeRelations(theStream);
		relations = activeRelations.getRelations();
	});
	registerRegex("army|navy", [this](const std::string& armyFloats, std::istream& theStream) {
		const EU4Army theArmy(theStream, armyFloats);
		armies.push_back(theArmy);
	});
	registerKeyword("active_idea_groups", [this](const std::string& unused, std::istream& theStream) {
		const EU4ActiveIdeas activeIdeas(theStream);
		nationalIdeas = activeIdeas.getActiveIdeas();
	});
	registerRegex("legitimacy|meritocracy", [this](const std::string& unused, std::istream& theStream) {
		legitimacy = commonItems::getDouble(theStream);
	});
	registerKeyword("horde_unity", [this](std::istream& theStream) {
		hordeUnity = commonItems::getDouble(theStream);
	});
	registerKeyword("devotion", [this](std::istream& theStream) {
		devotion = commonItems::getDouble(theStream);
	});
	registerKeyword("republican_tradition", [this](std::istream& theStream) {
		republicanTradition = commonItems::getDouble(theStream);
	});
	registerKeyword("average_autonomy", [this](const std::string& unused, std::istream& theStream) {
		averageAutonomy = commonItems::singleDouble(theStream).getDouble();
	});
	registerKeyword("parent", [this](const std::string& unused, std::istream& theStream) {
		commonItems::ignoreItem(unused, theStream);
		colony = true;
	});
	registerKeyword("colonial_parent", [this](const std::string& unused, std::istream& theStream) {
		commonItems::ignoreItem(unused, theStream);
		colony = true;
	});
	registerKeyword("overlord", [this](const std::string& unused, std::istream& theStream) {
		overlord = commonItems::singleString(theStream).getString();
	});
	// This is obsolete and not applicable from at least 1.19+, probably further back:
	// In current save game implementation, custom_colors stores a color triplet, but apparently it used to
	// store a custom colors block with flag and symbol - which is now in colors block.
	registerKeyword("country_colors", [this](const std::string& unused, std::istream& theStream) {
		nationalColors.setCustomColors(std::make_shared<CustomColors>(theStream));
	});
	// This is obsolete and not applicable from at least 1.19+, probably further back
	registerKeyword("revolutionary_colors", [this](const std::string& unused, std::istream& theStream) {
		nationalColors.setRevolutionaryColor(commonItems::Color::Factory{}.getColor(theStream));
	});
	registerKeyword("history", [this](std::istream& theStream) {
		loadHistory(theStream);
	});
	registerKeyword("leader", [this](const std::string& unused, std::istream& theStream) {
		const LeaderID idBlock(theStream);
		activeLeaderIDs.insert(idBlock.getIDNum());
	});
	registerKeyword("active_policy", [this](const std::string& unused, std::istream& theStream) {
		const EU4ActivePolicy policyBlock(theStream);
		policies.insert(policyBlock.getPolicy());
	});
	registerKeyword("absolutism", [this](const std::string& unused, std::istream& theStream) {
		absolutism = commonItems::singleDouble(theStream).getDouble();
	});
	registerKeyword("army_tradition", [this](const std::string& unused, std::istream& theStream) {
		armyTradition = commonItems::singleDouble(theStream).getDouble();
	});
	registerKeyword("navy_tradition", [this](const std::string& unused, std::istream& theStream) {
		navyTradition = commonItems::singleDouble(theStream).getDouble();
	});
	registerKeyword("army_professionalism", [this](const std::string& unused, std::istream& theStream) {
		armyProfessionalism = commonItems::singleDouble(theStream).getDouble();
	});
}

void EU4::Country::loadAgeScore(std::istream& theStream, const GameVersion& theVersion)
{
	const auto& ageScores = commonItems::getDoubles(theStream);
	if (theVersion < GameVersion("1.26.0.0"))
		return;
	for (const auto& ageScore: ageScores)
		score += ageScore;
}

void EU4::Country::loadGovernment(std::istream& theStream, const GameVersion& theVersion)
{
	if (theVersion < GameVersion("1.23.0.0"))
	{
		government = commonItems::getString(theStream);
		return;
	}

	const GovernmentSection theSection(theStream);
	government = theSection.getGovernment();
	governmentReforms = theSection.getGovernmentReforms();
}

void EU4::Country::loadHistory(std::istream& theStream)
{
	const CountryHistory theCountryHistory(theStream);
	historicalLeaders = theCountryHistory.getLeaders();
	if (!theCountryHistory.getDynasty().empty())
	{
		historicalEntry.lastDynasty = theCountryHistory.getDynasty();
		if (!theCountryHistory.getRulerName().empty())
			historicalEntry.lastName = theCountryHistory.getRulerName();
	}
	historicalPrimaryCulture = theCountryHistory.getPrimaryCulture();
	historicalReligion = theCountryHistory.getReligion();
}

void EU4::Country::filterLeaders()
{
	// Dropping all leaders not currently in service (regardless of assignment).
	for (const auto& leader: historicalLeaders)
		if (activeLeaderIDs.find(leader.getID()) != activeLeaderIDs.end())
			militaryLeaders.push_back(leader);
}

double EU4::Country::getLegitimacy() const
{
	if (government == "republic")
		return republicanTradition;
	if (government == "theocracy")
		return devotion;
	if (government == "monarchy")
		return legitimacy;
	if (government == "tribe")
		return hordeUnity;
	return 50;
}

void EU4::Country::determineJapaneseRelations()
{
	// pre-dharma
	if (government == "daimyo")
		possibleDaimyo = true;
	if (government == "shogunate")
		possibleShogun = true;

	// post-dharma
	if (governmentReforms.count("shogunate"))
		possibleShogun = true;
	if (governmentReforms.count("indep_daimyo"))
		possibleDaimyo = true;
	if (governmentReforms.count("daimyo"))
		possibleDaimyo = true;
}

void EU4::Country::determineInvestments(const mappers::IdeaEffectMapper& ideaEffectMapper)
{
	// Let's not do this twice. Merge ideas and reforms, they are all the same anyway.
	std::set<std::string> mergedIdeas(nationalIdeas);
	mergedIdeas.insert(governmentReforms.begin(), governmentReforms.end());

	const auto investment = [&mergedIdeas, &ideaEffectMapper](const IdeaEffectGetter& getEffect) {
		return getAverageIdeaEffect(mergedIdeas, ideaEffectMapper, getEffect);
	};

	// Two upper house shares for the Aristocrats under the sky
	reactionary = investment(&mappers::IdeaEffectMapper::getReactionaryFromIdea);
	liberal = investment(&mappers::IdeaEffectMapper::getLiberalFromIdea);

	// Three national values for bureaucrats in their halls of stone
	liberty = investment(&mappers::IdeaEffectMapper::getLibertyFromIdea);
	equality = investment(&mappers::IdeaEffectMapper::getEqualityFromIdea);
	order = investment(&mappers::IdeaEffectMapper::getOrderFromIdea);

	// Five technologies for the Clergymen scribbling with bone
	army = investment(&mappers::IdeaEffectMapper::getArmyFromIdea);
	commerce = investment(&mappers::IdeaEffectMapper::getCommerceFromIdea);
	culture = investment(&mappers::IdeaEffectMapper::getCultureFromIdea);
	industry = investment(&mappers::IdeaEffectMapper::getIndustryFromIdea);
	navy = investment(&mappers::IdeaEffectMapper::getNavyFromIdea);

	// Eight political reforms for mortal Farmers doomed to die
	slavery = investment(&mappers::IdeaEffectMapper::getSlaveryFromIdea);
	upper_house_composition = investment(&mappers::IdeaEffectMapper::getUpper_house_compositionFromIdea);
	vote_franchise = investment(&mappers::IdeaEffectMapper::getVote_franchiseFromIdea);
	voting_system = investment(&mappers::IdeaEffectMapper::getVoting_systemFromIdea);
	public_meetings = investment(&mappers::IdeaEffectMapper::getPublic_meetingsFromIdea);
	press_rights = investment(&mappers::IdeaEffectMapper::getPress_rightsFromIdea);
	trade_unions = investment(&mappers::IdeaEffectMapper::getTrade_unionsFromIdea);
	political_parties = investment(&mappers::IdeaEffectMapper::getPolitical_partiesFromIdea);

	// One for the Capitalist on his cushy throne
	literacy = investment(&mappers::IdeaEffectMapper::getLiteracyFromIdea);
}

double EU4::Country::getAverageIdeaEffect(const std::set<std::string>& ideas,
	 const mappers::IdeaEffectMapper& ideaEffectMapper,
	 const IdeaEffectGetter& getEffect)
{
	double total = 0;
	auto appliedIdeas = 0;
	for (const auto& idea: ideas)
	{
		const auto& effect = getEffect(ideaEffectMapper, idea);
		if (!effect)
			continue;
		total += *effect;
		++appliedIdeas;
	}
	return appliedIdeas ? total / appliedIdeas : 0;
}

void EU4::Country::determineLibertyDesire()
{
	// Most of this function relates exclusively to old saves, approx. 1.26 (and potentially earlier).
	// Colonies in current saves have only two values - loyal (<50) or disloyal (>50), as this is a calculated
	// and not stored value, and colonies cannot be outraged, threatened, disloyal, etc.
	// So, we make due in V2's portion of relationship conversion, while leaving this for legacy reasons.

	if (!colony)
		return;

	const auto& relationship = relations.find(overlord);
	if (relationship == relations.end())
		return;

	static const std::map<std::string, double> attitudeLibertyDesires = {
		 {"attitude_rebellious", 95.0},
		 {"attitude_disloyal", 90.0},
		 {"attitude_disloyal_vassal", 90.0}, // _vassal for pre-1.14 games
		 {"attitude_outraged", 85.0},
		 {"attitude_rivalry", 80.0},
		 {"attitude_hostile", 75.0},
		 {"attitude_threatened", 65.0},
		 {"attitude_neutral", 50.0},
		 {"attitude_defensive", 35.0},
		 {"attitude_domineering", 20.0},
		 {"attitude_protective", 15.0},
		 {"attitude_allied", 10.0},
		 {"attitude_friendly", 10.0},
		 {"attitude_loyal", 5.0},
		 {"attitude_overlord", 5.0},
		 {"attitude_vassal", 5.0}, // _vassal for pre-1.14 games
	};

	const auto& attitude = relationship->second.getAttitude();
	if (const auto& desire = attitudeLibertyDesires.find(attitude); desire != attitudeLibertyDesires.end())
	{
		libertyDesire = desire->second;
	}
	else
	{
		Log(LogLevel::Warning) << "Unknown attitude type " << attitude << " while setting liberty desire for " << tag;
		libertyDesire = 95.0;
	}
}

void EU4::Country::readFromCommonCountry(const std::filesystem::path& fileName, const std::filesystem::path& fullFileName)
{
	if (name.empty())
	{
		// For this country's name we will use the stem of the file name.
		name = fileName.stem().string();
	}

	if (!nationalColors.getMapColor())
	{
		registerKeyword("color", [this](const std::string& unused, std::istream& theStream) {
			nationalColors.setMapColor(commonItems::Color::Factory{}.getColor(theStream));
		});
		registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

		parseFile(fullFileName);
	}
}

void EU4::Country::setLocalizationName(const std::string& language, const std::string& incName)
{
	// This is a workaround for vic2 crashes when there are 1-letter names for countries in localizations.
	// So, instead of U, there is now UU. Yay, victory.

	if (incName.size() == 1)
	{
		const auto newName = incName + incName;
		namesByLanguage[language] = newName;
	}
	else
	{
		namesByLanguage[language] = incName;
	}
}

void EU4::Country::setLocalizationAdjective(const std::string& language, const std::string& incAdjective)
{
	adjectivesByLanguage[language] = incAdjective;
}

void EU4::Country::addProvince(const std::shared_ptr<Province>& province)
{
	provinces.push_back(province);
}

void EU4::Country::addCore(const std::shared_ptr<Province>& core)
{
	cores.push_back(core);
}

bool EU4::Country::hasModifier(const std::string& modifier) const
{
	return modifiers.count(modifier);
}

bool EU4::Country::hasNationalIdea(const std::string& ni) const
{
	return nationalIdeas.count(ni);
}

bool EU4::Country::hasFlag(const std::string& flag) const
{
	return flags.count(flag);
}

bool EU4::Country::hasReform(const std::string& reform) const
{
	return governmentReforms.count(reform);
}

void EU4::Country::resolveRegimentTypes(const mappers::UnitTypeMapper& unitTypeMapper)
{
	for (auto& theArmy: armies)
		theArmy.resolveRegimentTypes(unitTypeMapper);
}

void EU4::Country::buildManufactoryCount(const std::map<std::string, std::shared_ptr<Country>>& theCountries)
{
	for (const auto& province: provinces)
		mfgCount += province->getManufactoryCount();
	if (!overlord.empty())
	{
		const auto transferCount = mfgCount - lround(mfgCount / 2);
		mfgTransfer -= transferCount;
		const auto& overlordCountry = theCountries.find(overlord);
		if (overlordCountry != theCountries.end())
			overlordCountry->second->increaseMfgTransfer(transferCount);
	}
}

double EU4::Country::getManufactoryDensity() const
{
	if (provinces.empty())
		return 0;
	else
		return static_cast<double>(mfgCount) / static_cast<double>(provinces.size());
}

void EU4::Country::eatCountry(const std::shared_ptr<Country>& target)
{
	// auto-cannibalism is forbidden
	if (target->getTag() == tag)
		return;

	Log(LogLevel::Info) << " - " << tag << " is assimilating " << target->getTag();

	// for calculation of weighted averages
	auto totalProvinces = static_cast<double>(target->provinces.size() + provinces.size());
	if (totalProvinces == 0.0)
		totalProvinces = 1;

	const auto myWeight = static_cast<double>(provinces.size()) / totalProvinces;
	const auto targetWeight = static_cast<double>(target->provinces.size()) / totalProvinces;

	// acquire target's cores (always)
	for (const auto& core: target->getCores())
	{
		addCore(core);
		core->addCore(tag);
		core->removeCore(target->tag);
	}

	// everything else, do only if this country actually currently exists
	if (!target->provinces.empty())
	{
		// acquire target's provinces
		for (const auto& province: target->provinces)
		{
			province->setOwnerString(tag);
			province->setControllerString(tag);
			addProvince(province);
		}

		// acquire target's armies, navies, admirals, and generals
		armies.insert(armies.end(), target->armies.begin(), target->armies.end());
		militaryLeaders.insert(militaryLeaders.end(), target->militaryLeaders.begin(), target->militaryLeaders.end());

		// re-balance prestige and techs from weighted average
		score = myWeight * score + targetWeight * target->score;
		admTech = myWeight * admTech + targetWeight * target->admTech;
		dipTech = myWeight * dipTech + targetWeight * target->dipTech;
		milTech = myWeight * milTech + targetWeight * target->milTech;
		army = myWeight * army + targetWeight * target->army;
		navy = myWeight * navy + targetWeight * target->navy;
		commerce = myWeight * commerce + targetWeight * target->commerce;
		industry = myWeight * industry + targetWeight * target->industry;
		culture = myWeight * culture + targetWeight * target->culture;
	}

	// coreless, landless countries will be cleaned up automatically
	target->clearProvinces();
	target->clearCores();
}

void EU4::Country::takeArmies(const std::shared_ptr<Country>& target)
{
	// acquire target's armies, navies, admirals, and generals
	armies.insert(armies.end(), target->armies.begin(), target->armies.end());
	militaryLeaders.insert(militaryLeaders.end(), target->militaryLeaders.begin(), target->militaryLeaders.end());
	target->clearArmies();
}

void EU4::Country::clearArmies()
{
	armies.clear();
	militaryLeaders.clear();
}

bool EU4::Country::cultureSurvivesInCores(const std::map<std::string, std::shared_ptr<Country>>& theCountries)
{
	// If this were a LANDLESS country, is there some other country that contains our people?
	// If so, we shouldn't delete this country as it may reappear.

	for (const auto& core: cores)
	{
		if (core->getOwnerString().empty()) // this core province belongs to noone.
			continue;
		if (core->getCulturePercent(primaryCulture) < 0.5) // this core province doesn't have our people.
			continue;

		auto owner = theCountries.find(core->getOwnerString());											  // ownerstring will be someone else, not us.
		if (owner != theCountries.end() && owner->second->getPrimaryCulture() != primaryCulture) // and they are not us, ethnically.
			return true;
	}
	return false;
}

std::string EU4::Country::getName(const std::string& language) const
{
	if (!randomName.empty()) // this applies for 1.29 and below.
		return randomName;

	// We're returning english base name as a default for all languages where we lack localization.
	if (namesByLanguage.empty())
		return name;

	if (const auto& findIter = namesByLanguage.find(language); findIter != namesByLanguage.end())
	{
		// Default to english base name for incomplete localization
		if (findIter->second.empty())
			return name;
		return findIter->second;
	}
	return name;
}

std::string EU4::Country::getAdjective(const std::string& language) const
{
	if (!randomName.empty())
		return randomName;

	// For dynamic countries there are no localizations save for the save game one,
	// so we return english for all languages.
	if (adjectivesByLanguage.empty())
		return adjective;

	const auto& engIter = adjectivesByLanguage.find("english");
	if (engIter == adjectivesByLanguage.end())
	{
		// localizations haven't loaded at all, otherwise this would exist. Bail.
		return adjective;
	}

	if (const auto& findIter = adjectivesByLanguage.find(language); findIter != adjectivesByLanguage.end())
	{
		// Default to english for incomplete localization
		if (findIter->second.empty())
			return engIter->second;
		return findIter->second;
	}
	// We're returning english adjective as a default for all languages where we lack localization.
	return engIter->second;
}

int EU4::Country::numEmbracedInstitutions() const
{
	auto total = 0;
	for (auto institution: embracedInstitutions)
		if (institution)
			total++;
	return total;
}

void EU4::Country::clearProvinces()
{
	provinces.clear();
}

void EU4::Country::clearCores()
{
	cores.clear();
}

double EU4::Country::getDevelopment() const
{
	auto development = 0.0;
	for (const auto& province: provinces)
		development += province->getTotalDevelopment();
	return development;
}

double EU4::Country::getCountryWeight() const
{
	auto totalDev = 0.0;
	for (const auto& province: provinces)
		totalDev += province->getProvinceWeight();
	return totalDev;
}
