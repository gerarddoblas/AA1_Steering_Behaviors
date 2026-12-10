#pragma once
#include "PathFinding.hpp"

class Dijkstra : public PathFinding
{
protected:
	float Priority(float g, float h, int intersection) override;
	void SetPathType() override;
};