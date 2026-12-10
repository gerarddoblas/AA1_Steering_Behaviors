#include "Army.hpp"
#include <cmath>
#include <iostream>

Army::Army()
{
	//Añado los Steerings con su peso en un WeightedBlending, es decir, la mezcla de las 3 reglas de Reynold
	_flocking.Add(&_separation, _separationWeight);
	_flocking.Add(&_alignmentBehavior, _alignmentWeight);
	_flocking.Add(&_cohesionBehavior, _cohesionWeight);

	//Creo 2 WeightedBlending, uno para cuando el jugador este en seek y otro para cuando este en Arrive
	//Añado en ambos WeightedBlending el anterior, es decir, un flocking.
	//También, un peso para decidir si esta en arrive o en seek.
	_farBlend.Add(&_flocking, _flockingWeight);
	_farBlend.Add(&_seekBehavior, _goalWeight);

	_nearBlend.Add(&_flocking, _flockingWeight);
	_nearBlend.Add(&_arriveBehavior, _goalWeight);

	//Luego añado en una PrioritizedList el WeightedBlending de lejos y un limite de emergencia para que se llame a un Separation
	_farPriority.Add(&_emergencySeparation);
	_farPriority.Add(&_farBlend);
	//Luego añado en una PrioritizedList el WeightedBlending de cerca y un limite de emergencia para que se llame a un Separation
	_nearPriority.Add(&_emergencySeparation);
	_nearPriority.Add(&_nearBlend);
	//Una PrioritizedList basica para el Lider, tanto de lejos como de cerca
	_leaderFar.Add(&_emergencySeparation);
	_leaderFar.Add(&_seekBehavior);

	_leaderNear.Add(&_emergencySeparation);
	_leaderNear.Add(&_arriveBehavior);
}

void Army::SetPathFollowing(PathFollowing* pathFollowing)
{
	if (pathFollowing == nullptr || _pathFollowing != nullptr)
		return; //Nomes es munta una vegada
	_pathFollowing = pathFollowing;

	//Seguidors: el mateix flocking de l'AA1 + el PathFollowing en lloc del Seek/Arrive
	_pathBlend.Add(&_flocking, _flockingWeight);
	_pathBlend.Add(_pathFollowing, _pathWeight);

	_pathPriority.Add(&_emergencySeparation);
	_pathPriority.Add(&_pathBlend);

	//Lider: com _leaderFar/_leaderNear pero amb el PathFollowing en lloc del Seek/Arrive
	_leaderPath.Add(&_emergencySeparation);
	_leaderPath.Add(_pathFollowing);
}

bool Army::IsPathMode() const
{
	return _usePathFollowing && _pathFollowing != nullptr && _pathFollowing->HasPath();
}

void Army::UpdatePathMode(std::vector<Agent>& agents)
{
	(void)agents;

	if (_blueAgents.empty())
		return;

	Agent& leader = *_blueAgents[0];

	if (leader.hasTarget && _pathFollowing->IsFinished(leader))
		leader.hasTarget = false;

	for (size_t i = 0; i < _blueAgents.size(); ++i)
	{
		Agent& agent = *_blueAgents[i];

		SteeringBehavior* pathSteering =
			(i == 0) ? (SteeringBehavior*)&_leaderPath
			: (SteeringBehavior*)&_pathPriority;

		if (agent.GetSteering() != pathSteering)
			agent.SetSteering(pathSteering);
	}
}

Vector2 Army::FormationSlot(const Agent& leader, size_t i) const
{
	const float row = (float)((i + 1) / 2);
	const float side = (i % 2 == 1) ? -1.0f : 1.0f;

	const Vector2 forward(std::cos(leader.heading), std::sin(leader.heading));
	const Vector2 right(-forward.y, forward.x);

	return leader.position
		- forward * (row * _slotSpacing)
		+ right * (side * row * _slotSpacing * _slotSideFactor);
}

void Army::Update(std::vector<Agent>& agents, float dt)
{
	(void)dt;

	_redAgents.clear();
	_blueAgents.clear();

	// Guardar únicamente los agentes azules
	for (Agent& agent : agents)
	{
		if (agent.team == Team::BLUE)
		{
			_blueAgents.push_back(&agent);
		}
		else if (agent.team == Team::RED) {
			_redAgents.push_back(&agent);
		}
	}

	// Si no hay agentes azules, no hay formación
	if (_blueAgents.empty())
		return;

	// Asignar a cada agente azul el vector de compañeros
	for (Agent* agent : _blueAgents)
	{
		agent->SetAgents(_blueAgents);
	}

	// Modo PathFollowing
	if (IsPathMode())
	{
		UpdatePathMode(agents);
		return;
	}

	//Se asigna un lider
	if (_blueAgents.empty())
		return;

	Agent& leader = *_blueAgents[0];

	if (leader.hasTarget)
	{
		_followLeader = true;   // ya hubo un clic, los seguidores pueden seguirlo

		float leaderDist = (leader.target - leader.position).length();
		if (leaderDist < _leaderStopDist)
		{
			leader.hasTarget = false;
			leader.velocity = Vector2(0.0f, 0.0f);
		}
	}
	//Se el asigna el seguir al lider si este a hecho un click, si no se iran a la formación si detectan que están lo suficientemente cerca de otros minions.
	for (size_t i = 1; i < _blueAgents.size(); ++i)
	{
		Agent& follower = *_blueAgents[i];

		if (!_followLeader)
		{
			follower.hasTarget = false;
			continue;
		}

		Vector2 slot = FormationSlot(leader, i);
		float d = (slot - follower.position).length();
		if (d < _followerStopDist)
		{
			follower.hasTarget = false;
		}
		else
		{
			follower.target = slot;
			follower.hasTarget = true;
		}
	}
	for (size_t i = 0; i < _blueAgents.size(); ++i)
	{
		Agent& agent = *_blueAgents[i];
		SteeringBehavior* far = (i == 0) ? (SteeringBehavior*)&_leaderFar : (SteeringBehavior*)&_farPriority;
		SteeringBehavior* near = (i == 0) ? (SteeringBehavior*)&_leaderNear : (SteeringBehavior*)&_nearPriority;
		//Se eligen lalista del lider y la de los seguidores

		//Si no tiene steering o venia del modo PathFollowing, vuelve al de lejos
		if (agent.GetSteering() == nullptr ||
			agent.GetSteering() == &_leaderPath || agent.GetSteering() == &_pathPriority)
			agent.SetSteering(far);

		if (!agent.hasTarget)
			continue;

		float dist = (agent.target - agent.position).length();

		//Si el actual steering del agente es uno de lejos y la distancia es más pequeña que al marjen de arrive pasa a usar arrive y viceversa
		if (agent.GetSteering() == far && dist < _arriveEnterDist)
		{
			agent.SetSteering(near);
		}
		else if (agent.GetSteering() == near && dist > _arriveExitDist)
		{
			agent.SetSteering(far);
		}
	}
}

void Army::ApplyWeights()
{
	//Los composites se construyen una sola vez (constructor y SetPathFollowing).
	//Para cambiar un peso basta con SetWeight: no hace falta recrear los WeightedBlending
	//ni volver a anadir los hijos, y los punteros que otros composites tienen a ellos siguen validos.
	_flocking.SetWeight(&_separation, _separationWeight);
	_flocking.SetWeight(&_alignmentBehavior, _alignmentWeight);
	_flocking.SetWeight(&_cohesionBehavior, _cohesionWeight);

	_farBlend.SetWeight(&_flocking, _flockingWeight);
	_farBlend.SetWeight(&_seekBehavior, _goalWeight);

	_nearBlend.SetWeight(&_flocking, _flockingWeight);
	_nearBlend.SetWeight(&_arriveBehavior, _goalWeight);

	//PathFollowing (si aun no se ha anadido, SetWeight no encuentra el hijo y no hace nada)
	_pathBlend.SetWeight(&_flocking, _flockingWeight);
	_pathBlend.SetWeight(_pathFollowing, _pathWeight);
}

void Army::ExaggerateSeek(float factor) {
	ResetWeights();
	//Solo el Seek del blend de lejos (el Arrive comparte _goalWeight, por eso no se usa ApplyWeights)
	_farBlend.SetWeight(&_seekBehavior, _goalWeight * factor);
	//En modo PathFollowing, el "objetivo" es el camino
	_pathBlend.SetWeight(_pathFollowing, _pathWeight * factor);
}

void Army::ExaggerateArrive(float factor) {
	ResetWeights();
	_slowRadiusArrive *= factor;
	//Se reasigna el objeto (misma direccion de memoria), los composites siguen apuntando a el
	_arriveBehavior = Arrive{ _slowRadiusArrive, _stopRadiusArrive };
	_nearBlend.SetWeight(&_arriveBehavior, _goalWeight * factor);
}

void Army::ExaggerateSeparation(float factor) {
	ResetWeights();
	_separationRadius *= factor;
	_separationWeight *= factor;
	_separation = Separation{ _separationRadius };
	_flocking.SetWeight(&_separation, _separationWeight);
}

void Army::ExaggerateAlignment(float factor) {
	ResetWeights();
	_alignmentWeight *= factor;
	_flocking.SetWeight(&_alignmentBehavior, _alignmentWeight);
}

void Army::ExaggerateCohesion(float factor) {
	ResetWeights();
	_cohesionWeight *= factor;
	_flocking.SetWeight(&_cohesionBehavior, _cohesionWeight);
}

void Army::ResetWeights() {
	_separationWeight = 1.5f;
	_alignmentWeight = 1.0f;
	_cohesionWeight = 0.8f;
	_flockingWeight = 1.0f;
	_goalWeight = 1.2f;
	_pathWeight = 1.2f;
	_slowRadiusArrive = 250.0f;
	_stopRadiusArrive = 20.0f;
	_separationRadius = 80.0f;
	_alignmentRadius = 192.f;
	_cohesionRadius = 256.f;

	//Se reinicializan los comportamientos con sus radios originales
	//(se reasigna el objeto, no cambia su direccion, asi que los composites siguen siendo validos)
	_arriveBehavior = Arrive{ _slowRadiusArrive, _stopRadiusArrive };
	_separation = Separation{ _separationRadius };
	_alignmentBehavior = Alignment{ _alignmentRadius };
	_cohesionBehavior = Cohesion{ _cohesionRadius };

	ApplyWeights();
}