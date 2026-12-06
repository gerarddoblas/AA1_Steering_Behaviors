#include "Dijkstra.hpp"

float Dijkstra::Priority(float g, float h, int intersection)
{
    return g;
}

void Dijkstra::SetPathType()
{
    _pathType = PathFindingType::DIJKSTRA;
}
