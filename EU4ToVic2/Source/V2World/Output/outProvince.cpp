#include "output.h"

namespace
{
void outputLevel(std::ostream& output, const std::string& key, const int level)
{
	if (level > 0)
		output << key << level << "\n";
}
} // namespace

std::ostream& V2::operator<<(std::ostream& output, const Province& province)
{
	if (!province.details.owner.empty())
	{
		output << "owner=" << province.details.owner << "\n";
		output << "controller=" << province.details.controller << "\n";
	}
	for (const auto& core: province.details.cores)
	{
		output << "add_core=" << core << "\n";
	}
	if (!province.details.rgoType.empty())
	{
		output << "trade_goods = " << province.details.rgoType << "\n";
	}
	outputLevel(output, "life_rating = ", province.details.lifeRating);
	if (!province.details.terrain.empty())
	{
		output << "terrain = " << province.details.terrain << "\n";
	}
	outputLevel(output, "colonial=", province.colonial);
	outputLevel(output, "naval_base = ", province.navalBaseLevel);
	outputLevel(output, "fort = ", province.fortLevel);
	outputLevel(output, "railroad = ", province.railLevel);
	if (province.details.slaveState)
	{
		output << "is_slave = yes\n";
	}
	for (const auto& factory: province.factories)
	{
		output << *factory.second;
	}
	return output;
}

std::ostream& V2::operator<<(std::ostream& output, const std::optional<std::pair<int, std::vector<std::shared_ptr<Pop>>>>& pops)
{
	if (!pops)
		return output;
	if (!pops->first)
		return output;

	output << pops->first << " = {\n";
	for (const auto& pop: pops->second)
	{
		output << *pop;
	}
	output << "}\n";

	return output;
}