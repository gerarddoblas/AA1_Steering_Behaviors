#pragma once
#include "SteeringBehavior.hpp"
#include "Tiles.hpp"
#include "Vector2.hpp"
#include <vector>
#include <unordered_map>

class World;

//Steering behavior fulla (no composite): segueix el cami calculat pel PathFinding.
//S'afegeix dins d'un composite (BlendedSteering) junt amb els behaviors de flocking.
class PathFollowing : public SteeringBehavior
{
public:
	//waypointRadius: distancia (unitats de mon) per considerar que s'ha arribat a un waypoint
	//slowRadius: distancia a l'ultim waypoint a partir de la qual es frena (arrive)
	PathFollowing(const World& world, float waypointRadius, float slowRadius);

	//Rep PathFindingResult::_path i el converteix a coordenades de mon (centre de cada casella)
	void SetPath(const std::vector<Tiles>& path);
	void ClearPath();
	bool HasPath() const { return !_waypoints.empty(); }
	//Indica si l'agent ja ha arribat a l'ultim waypoint
	bool IsFinished(const Agent& agent) const;
	//Per debug (pintar el cami)
	const std::vector<Vector2>& GetWaypoints() const { return _waypoints; }

	Steering GetSteering(const Agent& agent) const override;

private:
	//Retorna l'index del waypoint actual de l'agent i l'avanca si cal
	size_t UpdateProgress(const Agent& agent) const;

	const World& _world;
	std::vector<Vector2> _waypoints;
	float _waypointRadius;
	float _slowRadius;

	//GetSteering es const i el behavior el comparteixen tots els agents de l'exercit:
	//cada agent guarda el seu propi progres pel cami.
	mutable std::unordered_map<const Agent*, size_t> _progress;
};