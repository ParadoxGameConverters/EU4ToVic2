#ifndef MAPPING_CHECKER_H
#define MAPPING_CHECKER_H

namespace mappers
{
class ReligionMapper;
class CultureMapper;
} // namespace mappers

namespace EU4
{
class World;
}

namespace V2
{
class MappingChecker
{
  public:
	void check(const EU4::World& sourceWorld, const mappers::ReligionMapper& religionMapper, const mappers::CultureMapper& cultureMapper) const;

  private:
	static void checkAllEU4ReligionsMapped(const EU4::World& sourceWorld, const mappers::ReligionMapper& religionMapper);
	static void checkAllEU4CulturesMapped(const EU4::World& sourceWorld, const mappers::CultureMapper& cultureMapper);
};
} // namespace V2
#endif // MAPPING_CHECKER_H
