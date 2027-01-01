#ifndef PROVINCE_NAME_PARSER_H
#define PROVINCE_NAME_PARSER_H
#include <filesystem>
#include <istream>
#include <map>
#include <optional>
#include <string>

namespace V2
{
class ProvinceNameParser
{
  public:
	ProvinceNameParser();
	explicit ProvinceNameParser(std::istream& theStream);

	[[nodiscard]] std::optional<std::string> getProvinceName(int provID) const;

  private:
	std::map<int, std::string> provinceNames;

	void importProvinceLocalizations(const std::filesystem::path& file);
	void importProvinceLocalizations(std::istream& theStream);
};
} // namespace V2
#endif // PROVINCE_NAME_PARSER_H
