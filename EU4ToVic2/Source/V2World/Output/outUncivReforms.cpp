#include "output.h"

std::ostream& V2::operator<<(std::ostream& output, const UncivReforms& uncivReforms)
{
	// Order of reforms within UncivReforms. Finance reform takes two slots.
	static const std::array<std::string, 16> reformNames = {"land_reform",
		 "admin_reform",
		 "finance_reform",
		 "finance_reform",
		 "education_reform",
		 "transport_improv",
		 "pre_indust",
		 "industrial_construction",
		 "foreign_training",
		 "foreign_weapons",
		 "military_constructions",
		 "foreign_officers",
		 "army_schools",
		 "foreign_naval_officers",
		 "naval_schools",
		 "foreign_navies"};

	for (size_t i = 0; i < reformNames.size(); i++)
	{
		if (i == 3)
			continue;
		if (i == 2 && uncivReforms.reforms[2] && uncivReforms.reforms[3])
			output << "finance_reform=finance_reform_two\n";
		else
			output << reformNames[i] << "=" << (uncivReforms.reforms[i] ? "yes_" : "no_") << reformNames[i] << "\n";
	}
	if (uncivReforms.foreignArtillery)
		output << "foreign_artillery=yes_foreign_artillery\n";
	return output;
}
