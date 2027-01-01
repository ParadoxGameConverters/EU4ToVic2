#ifndef UNCIV_REFORMS_H
#define UNCIV_REFORMS_H

#include <array>
#include <ostream>

namespace V2
{
class Country;
class UncivReforms
{
  public:
	UncivReforms() = default;
	UncivReforms(int westernizationProgress, double milFocus, double socioEcoFocus, Country& country, bool hpm = false);

	void adoptForeignWeapons(Country& country);
	void adoptForeignArtillery(Country& country); // Exists in HPM only.

	friend std::ostream& operator<<(std::ostream& output, const UncivReforms& uncivReforms);

  private:
	double enactReforms(size_t firstReform, size_t endReform, double progress);
	void applyReformEffects(Country& country) const;

	std::array<bool, 16> reforms = {};
	bool foreignArtillery = false;
};
} // namespace V2


#endif // UNCIV_REFORMS_H