#include "PathFollowing.hpp"
#include "World.hpp"
#include "Agent.hpp"

PathFollowing::PathFollowing(const World& world, float waypointRadius, float slowRadius)
	: _world(world), _waypointRadius(waypointRadius), _slowRadius(slowRadius)
{
}

void PathFollowing::SetPath(const std::vector<Tiles>& path)
{
	_waypoints.clear();
	_progress.clear(); //Cami nou: tots els agents tornen a comencar

	//El primer tile es la casella d'inici (on ja es el lider), el saltem
	for (size_t i = 1; i < path.size(); i++)
		_waypoints.push_back(_world.tileCenter(path[i].x, path[i].y));

	//Si el cami nomes tenia l'inici, el fem servir com a desti
	if (_waypoints.size() > 1)
		_waypoints.push_back(_waypoints.front());
}

void PathFollowing::ClearPath()
{
	_waypoints.clear();
	_progress.clear();
}

size_t PathFollowing::UpdateProgress(const Agent& agent) const
{
	size_t& index = _progress[&agent]; //Si l'agent no hi era, comenca a 0
	const size_t last = _waypoints.size() - 1;

	if (index == last &&
		distance(_waypoints[index], agent.position) < _waypointRadius)
	{
		index = 0;
		return index;
	}

	while (index < last)
	{
		float distCurrent = distance(_waypoints[index], agent.position);
		float distNext = distance(_waypoints[index + 1], agent.position);

		//Avanca si ha arribat al waypoint o si ja es mes a prop del seguent
		//(els agents en formacio no passen exactament pel centre de cada casella)
		if (distCurrent < _waypointRadius || distNext < distCurrent)
			index++;
		else
			break;
	}
	return index;
}

bool PathFollowing::IsFinished(const Agent& agent) const
{
	if (_waypoints.empty())
		return true;
	auto it = _progress.find(&agent);
	if (it == _progress.end() || it->second < _waypoints.size() - 1)
		return false;
	return distance(_waypoints.back(), agent.position) < _waypointRadius;
}

Steering PathFollowing::GetSteering(const Agent& agent) const
{
	if (_waypoints.empty())
		return Steering();

	const size_t index = UpdateProgress(agent);
	const bool isLast = (index == _waypoints.size() - 1);

	Vector2 toTarget = _waypoints[index] - agent.position;
	float dist = toTarget.length();

	//Velocitat desitjada: Seek als waypoints intermedis, Arrive a l'ultim
	float desiredSpeed = agent.maxSpeed;
	if (isLast && dist < _slowRadius)
		desiredSpeed *= dist / _slowRadius;

	Vector2 desiredVelocity = toTarget.normalized() * desiredSpeed;

	//Mateixa formula que el Seek de l'AA1: desitjada - actual, truncat a la forca maxima
	return Steering((desiredVelocity - agent.velocity).truncated(agent.maxForce));
}