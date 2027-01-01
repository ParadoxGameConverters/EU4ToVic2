#ifndef FLAGS_H
#define FLAGS_H
#include "ColonialFlags/ColonialFlagsMapper.h"
#include "CountryMappings/CountryMappings.h"
#include "EU4World/Country/EU4NationalSymbol.h"
#include "FlagColors/FlagColorMapper.h"
#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace V2
{
class Country;
class Flags
{
  public:
	void setV2Tags(const std::map<std::string, std::shared_ptr<Country>>& V2Countries, const mappers::CountryMappings& countryMapper);
	void output() const;

  private:
	void determineUseableFlags();
	static std::set<std::filesystem::path> determineAvailableFlags();
	void getRequiredTags(const std::map<std::string, std::shared_ptr<Country>>& V2Countries);
	void mapTrivialTags();
	void mapTitleFlags(const std::map<std::string, std::shared_ptr<Country>>& V2Countries, const mappers::CountryMappings& countryMapper);
	[[nodiscard]] static std::optional<std::string> getRandomTitle(const std::string& religion, const mappers::TitleMapper& titleMapper);
	void dropNonTitleFlags();
	[[nodiscard]] std::vector<std::shared_ptr<Country>> mapColonialFlags(const std::map<std::string, std::shared_ptr<Country>>& V2Countries);
	void mapRandomColonialFlags(std::vector<std::shared_ptr<Country>> colonialFail);
	void mapRandomFlags();
	void mapCustomFlags(const std::map<std::string, std::shared_ptr<Country>>& V2Countries);

	static void createOutputFolders();
	void copyFlags() const;
	void createCustomFlags() const;
	void createColonialFlags() const;
	[[nodiscard]] bool createFlagWithOverlord(const std::string& V2Tag,
		 const std::string& overlord,
		 const std::filesystem::path& colonialFlagPath,
		 const std::string& suffix) const;
	static bool copyFlag(const std::filesystem::path& sourceFlagPath, const std::string& V2Tag, const std::string& suffix);
	static void copyDefaultFlag(const std::string& V2Tag, const std::string& suffix);
	[[nodiscard]] static std::filesystem::path getOutputFlagPath(const std::string& V2Tag, const std::string& suffix);

	std::set<std::string> usableFlagTags;
	std::set<std::string> requiredTags;

	std::map<std::string, std::string> tagMap;
	std::map<std::string, mappers::ColonialFlag> colonialFlagMapping; // tag, {base,overlordtag}
	std::map<std::string, EU4::CustomColors> customFlagMapping;

	mappers::ColonialFlagsMapper colonialFlagsMapper;
	mappers::FlagColorMapper flagColorMapper;

	std::vector<std::string> flagFileSuffixes = {".tga", "_communist.tga", "_fascist.tga", "_monarchy.tga", "_republic.tga"};
};
} // namespace V2
#endif // FLAGS_H