#pragma once
#include <vector>
#include <algorithm>
#include <limits>
#include <chrono>
#include "Tiles.hpp"
#include "APuntero.hpp"
#include "World.hpp"
#include "PathFindingResult.hpp"

namespace TSP
{
	struct Result
	{
		std::vector<int> order;
		float cost = 0.0f;
		double time = 0.0;
	};

	//tiles = [origen, bandera1..banderaK, objetivo final]
	inline std::vector<std::vector<float>> BuildDistanceMatrix(const std::vector<Tiles>& tiles, World& world)
	{
		std::vector<std::vector<float>> costs(tiles.size(), std::vector<float>(tiles.size(), 0.0f));
		APuntero astar;

		for (size_t i = 0; i < tiles.size(); ++i)
		{
			for (size_t j = i + 1; j < tiles.size(); ++j)
			{
				PathFindingResult r = astar.Find(tiles[i], tiles[j], world);
				float c = r.isFound ? r._cost : std::numeric_limits<float>::infinity();
				costs[i][j] = c;
				costs[j][i] = c;
			}
		}
		return costs;
	}

	inline float RouteCost(const std::vector<int>& order, const std::vector<std::vector<float>>& costs)
	{
		float total = 0.0f;
		for (size_t i = 0; i + 1 < order.size(); ++i)
			total += costs[order[i]][order[i + 1]];
		return total;
	}

	//Fuerza bruta: prueba todas las permutaciones de las banderas
	inline Result Solve(const std::vector<std::vector<float>>& costs)
	{
		//Timer
		const std::chrono::time_point startTimePoint = std::chrono::steady_clock::now();
		Result result;
		const int n = (int)costs.size();

		if (n == 0)
			return result;

		if (n <= 2)
		{
			for (int i = 0; i < n; ++i)
				result.order.push_back(i);
			result.cost = RouteCost(result.order, costs);
			const std::chrono::time_point endTimePoint = std::chrono::steady_clock::now();
			const std::chrono::duration<double, std::milli> elapsedTime = { endTimePoint - startTimePoint };
			result.time = elapsedTime.count();
			return result;
		}

		//Origen (0) y destino (n-1) fijos, se permutan las banderas 1..n-2
		std::vector<int> flags(n - 2);
		for (int i = 0; i < n - 2; ++i)
			flags[i] = i + 1;

		std::vector<int> bestOrder;
		float bestCost = std::numeric_limits<float>::infinity();
		std::vector<int> currentOrder(n);
		currentOrder.front() = 0;
		currentOrder.back() = n - 1;

		do
		{
			std::copy(flags.begin(), flags.end(), currentOrder.begin() + 1);
			float c = RouteCost(currentOrder, costs);
			if (c < bestCost)
			{
				bestCost = c;
				bestOrder = currentOrder;
			}
		} while (std::next_permutation(flags.begin(), flags.end()));

		result.order = bestOrder;
		result.cost = bestCost;

		const std::chrono::time_point endTimePoint = std::chrono::steady_clock::now();
		const std::chrono::duration<double, std::milli> elapsedTime = { endTimePoint - startTimePoint };
		result.time = elapsedTime.count();
		return result;
	}

	//Vecino mas cercano
	inline Result SolveHeuristica(const std::vector<std::vector<float>>& costs)
	{
		//Timer
		const std::chrono::time_point startTimePoint = std::chrono::steady_clock::now();
		Result result;
		const int n = (int)costs.size();

		if (n == 0)
			return result;

		std::vector<bool> visited(n, false);
		int currentNode = 0;
		visited[0] = true;
		result.order.push_back(0);

		//El objetivo final se reserva para el final
		if (n > 1)
			visited[n - 1] = true;

		for (int step = 0; step < n - 2; ++step)
		{
			int nextNode = -1;
			float bestDistance = std::numeric_limits<float>::infinity();
			for (int j = 1; j < n - 1; ++j)
			{
				if (!visited[j] && (nextNode == -1 || costs[currentNode][j] < bestDistance))
				{
					bestDistance = costs[currentNode][j];
					nextNode = j;
				}
			}
			if (nextNode == -1)
				break;
			visited[nextNode] = true;
			result.order.push_back(nextNode);
			currentNode = nextNode;
		}

		if (n > 1)
			result.order.push_back(n - 1);

		result.cost = RouteCost(result.order, costs);

		const std::chrono::time_point endTimePoint = std::chrono::steady_clock::now();
		const std::chrono::duration<double, std::milli> elapsedTime = { endTimePoint - startTimePoint };
		result.time = elapsedTime.count();
		return result;
	}
}