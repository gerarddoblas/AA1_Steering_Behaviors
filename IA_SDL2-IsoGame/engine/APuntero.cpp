#include "APuntero.hpp"

float APuntero::Priority(float g, float h, int intersection)
{
    return g + h;
}

float APuntero::Heuristic(Tiles a, Tiles b)
{
	return OctilDistance(a, b);
}

void APuntero::SetPathType()
{
	_pathType = PathFindingType::APUNTERO;
}
