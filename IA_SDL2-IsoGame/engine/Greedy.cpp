#include "Greedy.hpp"

float Greedy::Priority(float g, float h, int intersection)
{
    return h;
}

float Greedy::Heuristic(Tiles a, Tiles b)
{
    return OctilDistance(a, b);
}

bool Greedy::UpdatesDiscoveredNodes()
{
    return false;
}

void Greedy::SetPathType()
{
    _pathType = PathFindingType::GREEDY;
}
