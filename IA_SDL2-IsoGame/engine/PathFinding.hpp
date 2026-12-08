#pragma once
#include"World.hpp"
#include"string"
#include"Tiles.hpp"
#include"PathFindingResult.hpp"
#include"vector"
#include <cmath>

enum class PathFindingType
{
	NONE,
	APUNTERO,
	GREEDY,
	BFS,
	DIJKSTRA
};

class PathFinding
{
public:
	//Destructor virtual: Game fa delete dels algorismes a traves de PathFinding*
	virtual ~PathFinding() = default;
	PathFindingResult Find(Tiles start, Tiles objective, World& world);
	//Serveix per no repteri el calcul de la heuristica, ja que s'utilitza el mateix a A* i a Greedy
	float OctilDistance(Tiles a, Tiles b);
	virtual void SetPathType() = 0;
	std::string GetPathType();
protected:
	virtual float Heuristic(Tiles a, Tiles b);
	virtual float Priority(float g, float h, int intersection) = 0;
	virtual bool UpdatesDiscoveredNodes();

	PathFindingType _pathType = PathFindingType::NONE;
private:
	//Optimització de crides
	const float diagonalCost = sqrt(2.f);
};