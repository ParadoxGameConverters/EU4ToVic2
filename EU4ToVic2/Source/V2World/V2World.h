#ifndef WORLD_H
#define WORLD_H
#include "../../EU4ToVic2/Source/EU4World/Localization/EU4Localization.h"
#include "../EU4World/Country/EU4Country.h"
#include "../Helpers/CountryRanks.h"
#include "../Mappers/AcceptedCultureThresholds/AcceptedCultureThresholdsMapper.h"
#include "../Mappers/AfricaReset/AfricaResetMapper.h"
#include "../Mappers/CountryFlags/CountryFlags.h"
#include "../Mappers/CountryMappings/CountryMappings.h"
#include "../Mappers/CulturalUnions/CulturalUnionMapper.h"
#include "../Mappers/CultureGroups/CultureGroupsManager.h"
#include "../Mappers/CultureMapper/CultureMapper.h"
#include "../Mappers/DeadDefinitionMapper/DeadDefinitionMapper.h"
#include "../Mappers/FactoryTypes/FactoryTypeMapper.h"
#include "../Mappers/Geography/ClimateMapper.h"
#include "../Mappers/Geography/Continents.h"
#include "../Mappers/Geography/TerrainDataMapper.h"
#include "../Mappers/GovernmentMapper/GovernmentMapper.h"
#include "../Mappers/LeaderTraits/LeaderTraitMapper.h"
#include "../Mappers/MinorityPops/MinorityPopMapper.h"
#include "../Mappers/NavalBases/NavalBaseMapper.h"
#include "../Mappers/PartyNames/PartyNameMapper.h"
#include "../Mappers/PartyTypes/PartyTypeMapper.h"
#include "../Mappers/PortProvinces/PortProvinces.h"
#include "../Mappers/ProvinceMappings/ProvinceMapper.h"
#include "../Mappers/RGORandomization/BucketList.h"
#include "../Mappers/RegimentCosts/RegimentCostsMapper.h"
#include "../Mappers/RegionLocalizations/RegionLocalizations.h"
#include "../Mappers/ReligionMapper/ReligionMapper.h"
#include "../Mappers/ReligiousGroups/ReligiousGroups.h"
#include "../Mappers/StartingInventionMapper/StartingInventionMapper.h"
#include "../Mappers/StartingTechMapper/StartingTechMapper.h"
#include "../Mappers/StateMapper/StateMapper.h"
#include "../Mappers/TechDefines/TechDefinesMapper.h"
#include "../Mappers/TechSchools/TechSchoolMapper.h"
#include "../Mappers/Unreleasables/Unreleasables.h"
#include "../Mappers/VNColonialMapper/VNColonialMapper.h"
#include "../Mappers/WarGoalMapper/WarGoalMapper.h"
#include "ConverterVersion.h"
#include "Country/Country.h"
#include "Diplomacy/Diplomacy.h"
#include "MappingChecker/MappingChecker.h"
#include "Output/ModFile.h"
#include "Province/Province.h"
#include "Province/ProvinceNameParser.h"
#include "ProvinceRenamings/ProvinceRenamings.h"
#include "UnionTagsMapper/UnionTagsMapper.h"
#include "War/War.h"
#include <list>
#include <memory>
#include <set>

namespace mappers
{
class TechGroupsMapper;
} // namespace mappers

namespace V2
{
class World
{
  public:
	World(const EU4::World& sourceWorld,
		 const mappers::IdeaEffectMapper& ideaEffectMapper,
		 const mappers::TechGroupsMapper& techGroupsMapper,
		 const commonItems::ConverterVersion& converterVersion);

  private:
	long totalWorldPopulation = 0;
	int stateId = 0; // ID counter for generated states

	std::map<std::string, std::list<int>> popRegions;
	std::map<int, std::shared_ptr<Province>> provinces;
	std::map<std::string, std::shared_ptr<Country>> countries;
	std::map<std::string, std::shared_ptr<Country>> potentialCountries;
	std::map<std::string, std::shared_ptr<Country>> dynamicCountries;
	std::vector<War> wars;
	std::vector<std::pair<std::string, EU4::HistoricalEntry>> historicalData; // HoI4 export dynasty+rulers
	std::set<std::string> neoCultureLocalizations;									  // raw strings for output.
	std::map<int, std::string> localizedProvinces;
	std::map<std::string, std::string> decisions;
	std::map<std::string, std::string> events;
	std::map<std::string, std::string> localisations;

	[[nodiscard]] std::optional<std::string> determineProvinceOwnership(const std::set<int>& eu4ProvinceNumbers, const EU4::World& sourceWorld) const;
	[[nodiscard]] static bool hasFullCore(const std::vector<std::shared_ptr<EU4::Province>>& claims);
	[[nodiscard]] std::shared_ptr<Province> getProvince(int provID) const;
	[[nodiscard]] std::shared_ptr<Country> getCountry(const std::string& tag) const;
	[[nodiscard]] unsigned int countCivilizedNations() const;
	[[nodiscard]] std::shared_ptr<Country> getHreEmperor() const;
	[[nodiscard]] std::filesystem::path clipCountryFileName(const std::filesystem::path& incoming) const;

	static std::optional<std::string> determineProvinceControllership(const std::set<int>& eu4ProvinceNumbers, const EU4::World& sourceWorld);
	std::shared_ptr<Country> createOrLocateCountry(const std::string& V2Tag, const EU4::Country& sourceCountry);
	static std::set<std::filesystem::path> discoverProvinceFilenames();

	void dropStates(const mappers::TechGroupsMapper& techGroupsMapper);
	[[nodiscard]] static bool hasCoreOrCivilizedPeople(const State& state, const std::string& tag, const mappers::TechGroupsMapper& techGroupsMapper);
	void dropCores();
	void dropProvinceCores(Province& province, const std::map<std::string, std::set<std::string>>& cultureCache, const std::set<std::string>& deadCache) const;
	[[nodiscard]] bool isCoreSurviving(const std::string& core,
		 const Province& province,
		 const std::string& dominantCulture,
		 const std::map<std::string, std::set<std::string>>& cultureCache,
		 const std::set<std::string>& deadCache) const;
	[[nodiscard]] bool isOnCapitalContinent(const std::string& tag, const Province& province) const;
	void importProvinces();
	void shuffleRgos();
	void importDefaultPops();
	void importPopsFromFile(const std::filesystem::path& filename);
	void importPopsFromProvince(int provinceID, const std::vector<mappers::PopDetails>& popsDetails);
	void importPotentialCountries();
	void importPotentialCountry(const std::string& line, bool dynamicCountry);
	void initializeCultureMappers();
	void convertCountries(const EU4::World& sourceWorld, const mappers::IdeaEffectMapper& ideaEffectMapper);
	void convertProvinces(const EU4::World& sourceWorld, const mappers::TechGroupsMapper& techGroupsMapper, const EU4::Regions& eu4Regions);
	[[nodiscard]] static std::vector<std::shared_ptr<EU4::Province>> getProvinceSources(const std::set<int>& eu4ProvinceNumbers, const EU4::World& sourceWorld);
	[[nodiscard]] static bool isMappingValid(const Province& province, const std::set<int>& eu4ProvinceNumbers);
	bool assignOwnership(Province& province, const std::set<int>& eu4ProvinceNumbers, const EU4::World& sourceWorld) const;
	[[nodiscard]] bool isAfricaResettable(const Country& owner,
		 const std::set<int>& eu4ProvinceNumbers,
		 const mappers::TechGroupsMapper& techGroupsMapper,
		 const EU4::World& sourceWorld) const;
	void initializeCountries(const EU4::World& sourceWorld, const mappers::IdeaEffectMapper& ideaEffectMapper);
	void convertNationalValues();
	static void assignNationalValue(const std::string& nationalValue,
		 const std::list<std::pair<std::shared_ptr<Country>, double>>& candidates,
		 int countriesLeft,
		 std::set<std::shared_ptr<Country>>& countriesToSet);
	void convertPrestige();
	void addAllPotentialCountries();
	void setupStates();
	[[nodiscard]] std::vector<std::shared_ptr<Province>> getStateNeighbors(const Province& province) const;
	void convertUncivReforms(const EU4::World& sourceWorld, const mappers::TechGroupsMapper& techGroupsMapper);
	void convertLandlessReforms();
	void convertTechs();
	void allocateFactories(const EU4::World& sourceWorld);
	[[nodiscard]] std::deque<std::pair<double, std::shared_ptr<Country>>> weighIndustries(const EU4::World& sourceWorld) const;
	[[nodiscard]] static bool canIndustrialize(const Country& country);
	static double restrictIndustries(std::deque<std::pair<double, std::shared_ptr<Country>>>& weightedCountries);
	static void distributeFactories(std::vector<std::pair<int, std::shared_ptr<Country>>>& factoryCounts, std::deque<std::shared_ptr<Factory>>& factoryList);
	static bool placeFactory(Country& country, std::deque<std::shared_ptr<Factory>>& factoryList);
	void setupPops(const EU4::World& sourceWorld);
	void addUnions(bool hreDecentralized, const std::shared_ptr<Country>& emperor);
	void addUnionCores(Province& province, const std::string& culture, bool imperialCulture) const;
	void decentralizeHRE(bool hreDecentralized, const std::shared_ptr<Country>& emperor);
	void convertArmies();
	void output(const commonItems::ConverterVersion& converterVersion, const EU4::EU4Localization& localization) const;
	void createModFile() const;
	void outputPops() const;
	static void outputVersion(const commonItems::ConverterVersion& converterVersion);
	void modifyDefines() const;
	void outputCommonCountries() const;
	void outputLocalisation(const EU4::EU4Localization& localization) const;
	void outputCountryNames(const std::filesystem::path& localisationPath) const;
	void outputProvinceNames(const std::filesystem::path& localisationPath) const;
	void outputDynCultureNames(const std::filesystem::path& localisationPath, const EU4::EU4Localization& localization) const;
	void outputProvinces() const;
	void outputCountries() const;
	static bool copyVic2File(const std::filesystem::path& file);
	void outputCountryHistory(const Country& country) const;
	void outputCountryCommons(const Country& country) const;
	static void outputCountryOOB(const Country& country);
	void outputWars() const;
	void outputHistory() const;
	void outputCultures() const;
	void outputNeoCultures() const;
	void outputReligions() const;
	void verifyCountriesWritten() const;
	void convertWars(const EU4::World& sourceWorld);
	void transcribeHistoricalData();
	void transcribeNeoCultures();
	[[nodiscard]] static std::string combineNames(const std::optional<std::string>& cultureName, const std::optional<std::string>& regionAdjective);
	void modifyPrimaryAndAcceptedCultures();
	void acceptNeoCultures(Country& country, const std::map<std::string, std::string>& generatedNeoCultures) const;
	void addAcceptedCultures(const EU4::Regions& eu4Regions);
	[[nodiscard]] static std::map<std::string, long> takeCensus(const Country& country, bool coresOnly);
	[[nodiscard]] static long getTotalPopulation(const std::map<std::string, long>& census);
	[[nodiscard]] std::set<std::string> getRelevantCultures(const Country& country,
		 const std::map<std::string, long>& census,
		 const mappers::CultureGroup& cultureGroup) const;
	void acceptOverlordCulture(const Country& colony, std::set<std::string>& acceptedCultures, const EU4::Regions& eu4Regions) const;
	void addReligionCulture();
	void convertCountryFlags();
	void updateDeadNations();
	void copyHpmFiles() const;
	static void overwriteFiles(const std::filesystem::path& source, const std::filesystem::path& destination, const std::set<std::string>& skippedFiles = {});
	static void addMissingFiles(const std::filesystem::path& source, const std::filesystem::path& destination);
	void updateCountryDetails();
	void outputGTFO(std::map<std::string, std::shared_ptr<Country>> countries) const;
	void outputReturnCores(std::map<std::string, std::shared_ptr<V2::Country>> countries) const;
	void localizeProvinces();
	void processShatteredHre(const std::optional<std::string>& eu4HreTag);
	std::string customizeFile(const std::string& filePath, const std::regex& oldRegex, const std::string& newString);
	void outputDynamicContent() const;
	void distributeVNColonies();
	[[nodiscard]] std::shared_ptr<Country> getVNColonyOwner(const mappers::VNColonialMapping& colony) const;
	[[nodiscard]] static bool isVNReassignable(const Province& province, const std::string& newOwnerTag, bool onlyEmpty);
	void reassignVNProvince(const std::shared_ptr<Province>& province, const std::shared_ptr<Country>& newOwner) const;
	void addSetupDecisions();

	mappers::ProvinceMapper provinceMapper;
	mappers::Continents continentsMapper;
	mappers::CountryMappings countryMapper;
	mappers::ClimateMapper climateMapper;
	mappers::TerrainDataMapper terrainDataMapper;
	mappers::CultureMapper cultureMapper;
	mappers::CultureMapper slaveCultureMapper;
	mappers::GovernmentMapper governmentMapper;
	mappers::MinorityPopMapper minorityPopMapper;
	mappers::PartyNameMapper partyNameMapper;
	mappers::PartyTypeMapper partyTypeMapper;
	mappers::RegimentCostsMapper regimentCostsMapper;
	mappers::ReligionMapper religionMapper;
	mappers::StateMapper stateMapper;
	mappers::TechDefinesMapper techDefinesMapper;
	mappers::TechSchoolMapper techSchoolMapper;
	helpers::CountryRanks countryRanks;
	std::unique_ptr<mappers::CulturalUnionMapper> culturalUnionMapper;
	std::unique_ptr<mappers::CulturalUnionMapper> culturalNationalitiesMapper;
	mappers::FactoryTypeMapper factoryTypeMapper;
	mappers::Unreleasables unreleasablesMapper;
	mappers::LeaderTraitMapper leaderTraitMapper;
	mappers::NavalBaseMapper navalBaseMapper;
	mappers::BucketList bucketShuffler;
	mappers::PortProvinces portProvincesMapper;
	mappers::WarGoalMapper warGoalMapper;
	mappers::StartingTechMapper startingTechMapper;
	mappers::StartingInventionMapper startingInventionMapper;
	mappers::CultureGroupsManager cultureGroupsMapper;
	mappers::ReligiousGroups religiousGroupsMapper;
	mappers::RegionLocalizations regionLocalizations;
	mappers::AfricaResetMapper africaResetMapper;
	mappers::AcceptedCultureThresholdsMapper acceptedCultureThresholdsMapper;
	mappers::DeadDefinitionMapper deadDefinitionMapper;
	ProvinceNameParser provinceNameParser;
	MappingChecker mappingChecker;
	ModFile modFile;
	Diplomacy diplomacy;
	mappers::CountryFlags countryFlags;
	mappers::UnionTagsMapper unionTagsMapper;
	mappers::ProvinceRenamings provinceRenamingsMapper;
	mappers::VNColonialMapper vnColonialMapper;
};

std::ostream& operator<<(std::ostream& output, const std::vector<std::pair<std::string, EU4::HistoricalEntry>>& historicalData);
} // namespace V2

#endif // WORLD_H
