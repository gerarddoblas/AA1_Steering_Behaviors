#include "BFS.hpp"

float BFS::Priority(float g, float h, int intersection)
{
    return intersection;
}

bool BFS::UpdatesDiscoveredNodes()
{
    return false;
}

void BFS::SetPathType()
{
    _pathType = PathFindingType::BFS;
}
