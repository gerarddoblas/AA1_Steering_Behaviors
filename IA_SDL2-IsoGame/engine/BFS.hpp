#pragma once
#include "PathFinding.hpp"
class BFS : public PathFinding
{
protected:
	float Priority(float g, float h, int intersection) override;
	bool UpdatesDiscoveredNodes() override;
	void SetPathType() override;
};

