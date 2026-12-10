// Mapa d'influencia, A* tactic i triggers de replanificacio.
// Tot son plantilles: no cal incloure cap capcalera del projecte ni tocar el CMake / .vcxproj.
#pragma once
#include <algorithm>
#include <chrono>
#include <cmath>
#include <functional>
#include <queue>
#include <utility>
#include <vector>

namespace tactical {

    constexpr float kInfluenceRadius = 6.0f;   // abast d'un enemic, en caselles
    constexpr int   kLookAhead = 8;            // caselles del cami que es vigilen
    constexpr float kBlockDistance = 1.5f;     // enemic "al mig del cami", en caselles
    constexpr float kDangerLevel = 0.35f;      // influencia a partir de la qual un tram es perillos
    constexpr float kDangerRise = 0.25f;       // quant ha d'haver pujat des que es va planificar
    constexpr float kCooldown = 0.4f;          // segons minims entre replanificacions (evita oscil.lar)
    constexpr float kPeriod = 2.0f;            // temporitzador
    constexpr bool  kDiagonals = true;         // 8 veins, com l'heuristica octil de l'APuntero

    // Influencia dels enemics al mapa del lider: 1 a la seva posicio i decreix linealment fins a 0.
    // Amb diversos enemics s'agafa el maxim, aixi el valor es mante a [0, 1].
    template <class Agent, class World, class Team>
    void BuildInfluence(Agent& leader, const std::vector<Agent>& agents, World& world, Team enemyTeam)
    {
        leader.clearInfluence();
        const int r = (int)std::ceil(kInfluenceRadius);

        for (const Agent& enemy : agents)
        {
            if (enemy.team != enemyTeam)
                continue;

            int ex, ey;
            world.worldToTile(enemy.position, ex, ey);
            for (int y = ey - r; y <= ey + r; ++y)
            {
                for (int x = ex - r; x <= ex + r; ++x)
                {
                    if (!world.inBounds(x, y))
                        continue;
                    const float d = (world.tileCenter(x, y) - enemy.position).length() / (float)world.tileSize;
                    const float v = 1.0f - d / kInfluenceRadius;
                    if (v > leader.influenceAt(x, y))
                        leader.setInfluence(x, y, v);
                }
            }
        }
    }

    // A* on entrar a una casella costa 1 + w * influencia.
    // Com que aquest cost mai es menor que 1, l'heuristica continua sent admissible.
    // El resultat NO inclou la casella d'origen (aixi el lider no recula en replanificar).
    template <class Tiles, class World, class Agent, class Result>
    void FindPath(Tiles start, Tiles goal, World& world, const Agent& map, float w, Result& out)
    {
        const auto t0 = std::chrono::steady_clock::now();
        out = Result{};

        if (!world.inBounds(start.x, start.y) || !world.isWalkable(goal.x, goal.y))
            return;

        const int width = world.widthTiles;
        const int total = width * world.heightTiles;
        const int startId = start.y * width + start.x;
        const int goalId = goal.y * width + goal.x;

        auto heuristic = [&](int x, int y) {
            const float dx = std::fabs((float)(x - goal.x));
            const float dy = std::fabs((float)(y - goal.y));
            return kDiagonals ? std::max(dx, dy) + 0.41421356f * std::min(dx, dy) : dx + dy;
            };

        std::vector<float> g(total, 1e30f);
        std::vector<int> parent(total, -1);
        std::vector<bool> closed(total, false);
        using Node = std::pair<float, int>;   // (f, casella)
        std::priority_queue<Node, std::vector<Node>, std::greater<Node>> open;

        g[startId] = 0.0f;
        open.push({ heuristic(start.x, start.y), startId });

        const int dirs[8][2] = { {1,0}, {-1,0}, {0,1}, {0,-1}, {1,1}, {1,-1}, {-1,1}, {-1,-1} };
        int explored = 0;

        while (!open.empty())
        {
            const int id = open.top().second;
            open.pop();
            if (closed[id])
                continue;
            closed[id] = true;

            const int x = id % width, y = id / width;
            ++explored;
            out._explorationOrder.push_back(Tiles{ x, y });

            if (id == goalId)
            {
                out.isFound = true;
                break;
            }

            for (int i = 0; i < (kDiagonals ? 8 : 4); ++i)
            {
                const int nx = x + dirs[i][0], ny = y + dirs[i][1];
                if (!world.inBounds(nx, ny) || !world.isWalkable(nx, ny))
                    continue;
                // en diagonal no es pot retallar la cantonada d'un obstacle
                if (i >= 4 && (!world.isWalkable(nx, y) || !world.isWalkable(x, ny)))
                    continue;

                const int next = ny * width + nx;
                const float length = (i >= 4) ? 1.41421356f : 1.0f;
                const float cost = g[id] + length * (1.0f + w * std::max(0.0f, (float)map.influenceAt(nx, ny)));
                if (!closed[next] && cost < g[next])
                {
                    g[next] = cost;
                    parent[next] = id;
                    open.push({ cost + heuristic(nx, ny), next });
                }
            }
        }

        out._exploredNodes = static_cast<decltype(out._exploredNodes)>(explored);
        if (out.isFound)
        {
            out._cost = static_cast<decltype(out._cost)>(g[goalId]);
            for (int id = goalId; id != startId; id = parent[id])
                out._path.push_back(Tiles{ id % width, id / width });
            if (out._path.empty())            // origen == desti
                out._path.push_back(goal);
            std::reverse(out._path.begin(), out._path.end());
        }

        const std::chrono::duration<double, std::milli> ms = std::chrono::steady_clock::now() - t0;
        out.time = static_cast<decltype(out.time)>(ms.count());
    }

    // Estat del pla actual i decisio de quan deixa de ser valid.
    struct State
    {
        float w = 4.0f;
        bool  hasGoal = false;
        int   goalX = 0, goalY = 0;
        float sinceReplan = 0.0f;
        std::vector<std::pair<int, int>> path;
        std::vector<float> plannedInfluence;   // influencia de cada casella quan es va planificar

        void SetGoal(int x, int y)
        {
            goalX = x;
            goalY = y;
            hasGoal = true;
        }

        template <class Result, class Agent>
        void Remember(const Result& result, const Agent& map)
        {
            path.clear();
            plannedInfluence.clear();
            sinceReplan = 0.0f;
            if (!result.isFound)
                return;
            for (const auto& t : result._path)
            {
                path.push_back({ t.x, t.y });
                plannedInfluence.push_back((float)map.influenceAt(t.x, t.y));
            }
        }

        // Retorna el motiu per replanificar, o nullptr si el pla continua sent valid.
        template <class Agent, class World, class Team>
        const char* CheckTriggers(const Agent& leader, const std::vector<Agent>& agents,
            World& world, Team enemyTeam, float dt)
        {
            sinceReplan += dt;
            if (!hasGoal || w <= 0.0f || sinceReplan < kCooldown)
                return nullptr;   // amb w = 0 la influencia no canvia el cami

            // Casella del cami mes propera al lider: a partir d'aqui es el "tram proper"
            size_t nearest = 0;
            float best = 1e30f;
            for (size_t i = 0; i < path.size(); ++i)
            {
                const float d = (world.tileCenter(path[i].first, path[i].second) - leader.position).length();
                if (d < best)
                {
                    best = d;
                    nearest = i;
                }
            }

            const size_t end = std::min(path.size(), nearest + kLookAhead);
            const float blockLevel = 1.0f - kBlockDistance / kInfluenceRadius;

            // Trigger 1: un enemic s'ha posat al mig del cami
            for (size_t i = nearest; i < end; ++i)
            {
                if (plannedInfluence[i] >= blockLevel)
                    continue;   // ja hi era quan es va planificar
                const auto center = world.tileCenter(path[i].first, path[i].second);
                for (const Agent& enemy : agents)
                {
                    if (enemy.team == enemyTeam && (center - enemy.position).length() < kBlockDistance * world.tileSize)
                        return "enemic al mig del cami";
                }
            }

            // Trigger 2: un tram proper ha passat a tenir massa influencia
            for (size_t i = nearest; i < end; ++i)
            {
                const float now = (float)leader.influenceAt(path[i].first, path[i].second);
                if (now > kDangerLevel && now > plannedInfluence[i] + kDangerRise)
                    return "massa influencia al tram proper";
            }

            // Trigger 3: temporitzador (aprofita forats que s'hagin obert; reintenta si no hi havia cami)
            if (sinceReplan >= kPeriod)
                return "temporitzador";

            return nullptr;
        }
    };

} // namespace tactical