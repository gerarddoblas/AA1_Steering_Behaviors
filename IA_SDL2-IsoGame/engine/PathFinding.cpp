#include "PathFinding.hpp"
#include "Node.hpp"
#include <queue>
#include <limits>
#include <chrono>

PathFindingResult PathFinding::Find(Tiles start,Tiles objective, World& world)
{
    PathFindingResult result;

    //Si start i objective son forà del mapa, es retorna un resultat buit
    if (!world.isWalkable(start.x, start.y) || !world.isWalkable(objective.x, objective.y))
        return result;

#pragma region Find Config
    const std::chrono::time_point startTimePoint = std::chrono::steady_clock::now();
    bool isDiagonal;
    const int tiles = world.widthTiles * world.heightTiles;
    std::vector<bool> tileFounds(tiles);
    std::priority_queue<Node> frontier;

    //StartNode
    Node startNode;
    startNode.tile = start;
    startNode.intersection = 0;
    startNode.priority = Priority(0, Heuristic(start, objective), startNode.intersection);

    frontier.push(startNode);
    //Cost del millor camí conegut
    //https://en.cppreference.com/cpp/types/numeric_limits/infinity
    std::vector<float> g(tiles, std::numeric_limits<float>::infinity());
    //g index
    int startIndex = start.y * world.widthTiles + start.x;
    g[startIndex] = 0;
    //L'index de la casella des de la qual s'ha arribat pel millor camí
    std::vector<int> parents(tiles, -1);
    //Contador de insercions
    int inserctionCount = 1;
    //Boolea que serveix per saber si ha trobat el cami o no
    bool isFound = false;
#pragma endregion

    while (!frontier.empty())
    {
        Node currentNode = frontier.top();

        frontier.pop();

        //Optimitzacio de crides
        short x = currentNode.tile.x;
        short y = currentNode.tile.y;

        int index = (y * world.widthTiles) + x;

        if (tileFounds[index])
            continue;

        tileFounds[index] = true;

        //S'emmagatzema al vector de result les tiles que s'exploren
        result._explorationOrder.push_back(currentNode.tile);

        //Comprova si el currentNode es l'objectiu
        if (currentNode.tile == objective)
        {
            isFound = true;
            break;
        }
        //Buscant les caselles adyacents
        for (short dx = -1; dx <= 1; dx++)
        {
            for (short dy = -1; dy <= 1; dy++)
            {
                isDiagonal = (dx != 0 && dy != 0);
                //Ignorem la posicio inicial
                if (dx == 0 && dy == 0)
                    continue;
                //Assignem la posicio adyacent
                short ax = x + dx;
                short ay = y + dy;

                //Si no es transitable
                if (!world.isWalkable(ax, ay))
                    continue;
                //Si la opció transitable es diagonal i alguna de les posicions ortogonals no es transitable
                if ((isDiagonal) && (!world.isWalkable(ax, y) || !world.isWalkable(x, ay)))
                    continue;
                //Guardo l'index del vei
                int neighborIndex = (ay * world.widthTiles) + ax;
                //Comprova si ja ha sigut recorregut
                if (tileFounds[neighborIndex])
                    continue;
                //Assigna a una variable el cost del pas
                float cost;
                //Recta = 1 si es Diagonal = Raiz de 2
                if (isDiagonal)
                    cost = diagonalCost;
                else
                    cost = 1;
                //El g de la casella actual més el cost del pas
                //Seguiment del cost acumulat
                float totalCost = g[index] + cost;
                //Comrpovacio de si l'algoritme pot revisar una casella ja explorada
                if (!UpdatesDiscoveredNodes() && g[neighborIndex] != std::numeric_limits<float>::infinity())
                    continue;
                //Si el cost nou es menor que el del vei, actualitza el cost del vei, apunta el index dels pares al index actual i crea un Node per a la veïna i fer push amb la Tile, priority i el numero d'interseccio
                //Si es mes barat el cost nou, llavors es la millor ruta
                if (totalCost < g[neighborIndex])
                {
                    //S'actualitza el cost del vector y la posició del pare
                    g[neighborIndex] = totalCost;
                    parents[neighborIndex] = index;
                    //El node vei que sera l'actual
                    Node neighborNode;
                    neighborNode.tile.x = ax;
                    neighborNode.tile.y = ay;
                    neighborNode.intersection = inserctionCount;
                    neighborNode.priority = Priority(totalCost,Heuristic(neighborNode.tile,objective),neighborNode.intersection);

                    inserctionCount++;

                    frontier.push(neighborNode);
                }
            }
        }
    }
    //Temps en el que s'atura de buscar el camí optim
	const std::chrono::time_point endTimePoint = std::chrono::steady_clock::now();
    //Boolea que indica si s'ha trobat el camí
    result.isFound = isFound;
	//Variable que guarda el nombre de nodes explorats
    result._exploredNodes = result._explorationOrder.size();
    //Durada de temps que ha trigat en trobar el camí fins a l'objectiu
    const std::chrono::duration<double, std::milli> elapsedTime = { endTimePoint - startTimePoint };
    result.time = elapsedTime.count();
     
    if (!isFound)
        return result;
    //L'index de l'objectiu
    int objectiveIndex = objective.y * world.widthTiles + objective.x;
    //El cost total del camí optim
    result._cost = g[objectiveIndex];
    //L'index actual es converteix en el del objectiu, després s'anira decrementant fins arribar al de start
	int currentIndex = objectiveIndex;
    //Bucle que crea Tiles i després les guarda al vector "_path" de result, es a dir, guardem el camí optim
    while (currentIndex != -1)
    {
        Tiles tile;
        tile.x = currentIndex % world.widthTiles;
        tile.y = currentIndex / world.widthTiles;
        result._path.push_back(tile);

		currentIndex = parents[currentIndex];
    }
    //Invertir el vector perque ha de començar desde el start fins a l'objectiu
    std::reverse(result._path.begin(), result._path.end());
    return result;
}

float PathFinding::OctilDistance(Tiles a, Tiles b)
{
	int absoluteX = std::abs(a.x - b.x);
	int absoluteY = std::abs(a.y - b.y);
    return (absoluteX + absoluteY + (diagonalCost - 2) * std::min(absoluteX, absoluteY));
}

std::string PathFinding::GetPathType()
{
    switch (_pathType)
    {
        case PathFindingType::APUNTERO:
			return "APUNTERO";
		case PathFindingType::GREEDY:
			return "GREEDY";
		case PathFindingType::BFS:
			return "BFS";
		case PathFindingType::DIJKSTRA:
			return "DIJKSTRA";
            default:
				return "NONE";
    }
}

float PathFinding::Heuristic(Tiles a, Tiles b)
{
    return 0.0f;
}

bool PathFinding::UpdatesDiscoveredNodes()
{
    return true;
}
