#pragma once
#include "PathFinding.hpp"
class APuntero : public PathFinding
{
protected:
	float Priority(float g, float h, int intersection) override;
	float Heuristic(Tiles a, Tiles b) override;
	void SetPathType() override;
};

