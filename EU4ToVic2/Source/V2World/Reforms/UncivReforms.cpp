#include "UncivReforms.h"
#include "../Country/Country.h"
#include "../Province/Province.h"

V2::UncivReforms::UncivReforms(const int westernizationProgress, const double milFocus, const double socioEcoFocus, Country& country, bool hpm)
{
	// Get all valid socio-economic reforms
	const auto socioEconProgress = enactReforms(0, 8, westernizationProgress * socioEcoFocus);

	// Get all valid military reforms
	auto milProgress = westernizationProgress * milFocus;
	if (hpm)
	{
		milProgress = enactReforms(9, 10, milProgress); // yes_foreign_weapons
		enactReforms(8, 9, milProgress);						// yes_foreign_training
	}
	else
	{
		milProgress = enactReforms(8, 16, milProgress);

		// Use remaining progress to get any reforms in preferred category
		auto remainingProgress = socioEconProgress + milProgress;
		if (socioEconProgress >= milProgress)
			remainingProgress = enactReforms(0, 8, remainingProgress);
		else
			remainingProgress = enactReforms(8, 16, remainingProgress);

		// Use any remaining progress to get any possible reforms
		enactReforms(0, 16, remainingProgress);
	}

	applyReformEffects(country);
}

double V2::UncivReforms::enactReforms(const size_t firstReform, const size_t endReform, double progress)
{
	static constexpr std::array westernizationCost = {15, 15, 15, 20, 15, 15, 20, 25, 10, 10, 10, 10, 10, 10, 10, 10};

	for (auto i = firstReform; i < endReform; i++)
	{
		if (!reforms[i] && progress >= westernizationCost[i] - 0.001)
		{
			reforms[i] = true;
			progress -= westernizationCost[i];
		}
	}
	return progress;
}

void V2::UncivReforms::applyReformEffects(Country& country) const
{
	if (reforms[5])
		country.addRailroadtoCapitalState();
	if (reforms[9])
		country.addTech("flintlock_rifles");
	if (reforms[10])
	{
		country.addTech("post_napoleonic_thought");
		const auto& provinces = country.getProvinces();
		const auto& provItr = provinces.find(country.getCapital());
		if (provItr != provinces.end())
			provItr->second->setFortLevel(2);
	}
	if (reforms[11])
		country.addTech("military_staff_system");
	if (reforms[15])
		country.addTech("post_nelsonian_thought");
}

void V2::UncivReforms::adoptForeignWeapons(Country& country)
{
	if (reforms[9])
		return;
	reforms[9] = true;
	country.addTech("flintlock_rifles");
}

void V2::UncivReforms::adoptForeignArtillery(Country& country)
{
	if (foreignArtillery)
		return;
	foreignArtillery = true;
	country.addTech("bronze_muzzle_loaded_artillery");
}
