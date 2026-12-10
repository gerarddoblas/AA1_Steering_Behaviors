#pragma once
#include <vector>
#include <functional>
#include "Agent.hpp"
#include "Seek.hpp"
#include "Arrive.hpp"
#include "Separation.hpp"
#include "Cohesion.hpp"
#include "Alignment.hpp"
#include "WeightedBlending.hpp"
#include "PrioritizedList.hpp"
#include "PathFollowing.hpp"

class Army
{
public:
	Army();
	Army(const Army&) = delete;
	Army& operator=(const Army&) = delete;
	void Update(std::vector<Agent>& _agents, float dt);

	void ExaggerateSeek(float factor = 5.0f);
	void ExaggerateArrive(float factor = 5.0f);
	void ExaggerateSeparation(float factor = 5.0f);
	void ExaggerateAlignment(float factor = 5.0f);
	void ExaggerateCohesion(float factor = 5.0f);
	//Patrulla vermella: planPath(from, to) calcula l'A* i el guarda al PathFollowing vermell (false = sense cami)
	void UpdatePatrol(const std::vector<Vector2>& points, float dt,
		const std::function<bool(const Vector2&, const Vector2&)>& planPath);
	void ResetWeights();

	//AA3 - Tasca 3
	//Rep el PathFollowing (el crea el Game) i munta els composites que el fan servir
	void SetPathFollowing(PathFollowing* pathFollowing);
	//PathFollowing propi de l'equip vermell (patrulla)
	void SetRedPathFollowing(PathFollowing* pathFollowing);
	//Tecla U: alterna entre PathFollowing i el comportament de l'AA1
	void TogglePathFollowing() { _usePathFollowing = !_usePathFollowing; }
	bool IsUsingPathFollowing() const { return _usePathFollowing; }

private:
	Vector2 FormationSlot(const Agent& leader, size_t i) const;
	//Mode PathFollowing actiu i amb un cami valid
	bool IsPathMode() const;
	//Aplica los pesos actuales a todos los WeightedBlending con SetWeight (sin reconstruirlos)
	void ApplyWeights();
	void UpdatePathMode(std::vector<Agent>& agents);

	size_t _patrolIndex = 0;
	float _patrolTimer = 0.0f;
	bool _patrolPlanned = false;   //ja s'ha planificat el primer cami de patrulla

	std::vector<Agent*> _blueAgents;
	std::vector<Agent*> _redAgents;
	//Steering Variables
	float _slowRadiusArrive = 250.0f;
	float _stopRadiusArrive = 20.0f;
	float _arriveEnterDist = 300.f;
	float _arriveExitDist = 350.f;
	//Variables de lider
	bool  _followLeader = false;   // se activa tras el primer clic
	float _leaderStopDist = 20.0f;  // distancia a la que el líder "llega"
	float _followerStopDist = 24.0f; // distancia a la que un seguidor se queda quieto
	float _slotSpacing = 90.0f;
	float _slotSideFactor = 0.8f;
	//Separation
	float _separationRadius = 80.0f;
	//Alignment
	float _alignmentRadius = 192.f;
	//Cohesion
	float _cohesionRadius = 256.f;
	//PrioritiList
	float _priorityThreshold = 1.f;
	float _emergencyRadius = 40.0f;
	//Wheights
	float _separationWeight = 1.5f;
	float _alignmentWeight = 1.0f;
	float _cohesionWeight = 0.8f;
	float _flockingWeight = 1.0f;
	float _goalWeight = 1.2f;

	//Steering behaviors
	Seek _seekBehavior;
	Arrive _arriveBehavior = { _slowRadiusArrive, _stopRadiusArrive };
	Separation _separation = { _separationRadius };
	Alignment _alignmentBehavior = { _alignmentRadius };
	Cohesion _cohesionBehavior = { _cohesionRadius };
	Separation _emergencySeparation = { _emergencyRadius };
	//WeightedBlending
	WeightedBlending _flocking;
	WeightedBlending _farBlend;
	WeightedBlending _nearBlend;
	//PrioritizedList
	PrioritizedList _farPriority{ _priorityThreshold };
	PrioritizedList _nearPriority{ _priorityThreshold };
	PrioritizedList _leaderFar{ _priorityThreshold };
	PrioritizedList _leaderNear{ _priorityThreshold };

	//PathFollowing (AA3 - Tasca 3)
	PathFollowing* _pathFollowing = nullptr;
	bool _usePathFollowing = false;
	float _pathWeight = 1.2f;
	//Seguidors: flocking + seguir el cami, amb separacio d'emergencia per davant
	WeightedBlending _pathBlend;
	PrioritizedList _pathPriority{ _priorityThreshold };
	//Lider: nomes segueix el cami, amb separacio d'emergencia per davant
	PrioritizedList _leaderPath{ _priorityThreshold };

	//PathFollowing de l'equip vermell (patrulla): mateixa estructura que l'blau
	PathFollowing* _redPathFollowing = nullptr;
	WeightedBlending _redPathBlend;
	PrioritizedList _redPathPriority{ _priorityThreshold };
	PrioritizedList _redLeaderPath{ _priorityThreshold };
};
