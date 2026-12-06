#pragma once
#include "PathFinding.hpp"

class Greedy : public PathFinding
{
protected:
	float Priority(float g, float h, int intersection) override;
	float Heuristic(Tiles a, Tiles b) override;
	bool UpdatesDiscoveredNodes() override;
	void SetPathType() override;
};

