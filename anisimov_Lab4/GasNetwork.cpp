#include "GasNetwork.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <queue>
#include <utility>

bool GasNetwork::isPipeConnected(int pipeId) const
{
    return connections.count(pipeId) != 0;
}

bool GasNetwork::connect(int pipeId, int inletId, int outletId)
{
    if (pipeId <= 0 || inletId <= 0 || outletId <= 0 || inletId == outletId) return false;
    return connections.emplace(pipeId, Connection{ inletId, outletId }).second;
}

void GasNetwork::disconnectPipe(int pipeId)
{
    connections.erase(pipeId);
}

void GasNetwork::disconnectStation(int stationId)
{
    for (auto it = connections.begin(); it != connections.end(); )
    {
        if (it->second.inletId == stationId || it->second.outletId == stationId)
            it = connections.erase(it);
        else ++it;
    }
}

bool GasNetwork::topologicalSort(const std::vector<int>& stationIds, std::vector<int>& order) const
{
    order.clear();
    std::unordered_map<int, int> indegree;
    std::unordered_map<int, std::vector<int>> adjacent;
    for (int id : stationIds) indegree.emplace(id, 0);
    for (const auto& [pipeId, connection] : connections)
    {
        if (!indegree.count(connection.inletId) || !indegree.count(connection.outletId)) return false;
        adjacent[connection.inletId].push_back(connection.outletId);
        ++indegree.at(connection.outletId);
    }

    std::queue<int> ready;
    for (int id : stationIds)
        if (indegree.at(id) == 0) ready.push(id);
    while (!ready.empty())
    {
        const int id = ready.front();
        ready.pop();
        order.push_back(id);
        for (int next : adjacent[id])
            if (--indegree.at(next) == 0) ready.push(next);
    }
    if (order.size() == stationIds.size()) return true;
    order.clear();
    return false;
}

double GasNetwork::maxFlow(int source, int sink, const std::unordered_map<int, Pipe>& pipes) const
{
    if (source == sink) return 0;
    struct Edge
    {
        int to;
        std::size_t reverseIndex;
        double remaining;
    };

    std::unordered_map<int, std::vector<Edge>> residual;
    for (const auto& [pipeId, connection] : connections)
    {
        const double capacity = pipes.at(pipeId).getCapacity();
        if (capacity == 0) continue;

        const auto [from, to] = connection;
        auto& outgoing = residual[from];
        auto& incoming = residual[to];
        const auto forwardIndex = outgoing.size();
        outgoing.push_back({to, incoming.size(), capacity});
        incoming.push_back({from, forwardIndex, 0});
    }

    double total = 0;
    while (true)
    {
        std::unordered_map<int, std::pair<int, std::size_t>> previous;
        std::queue<int> pending;
        previous.emplace(source, std::make_pair(source, 0));
        pending.push(source);
        while (!pending.empty() && !previous.count(sink))
        {
            const int from = pending.front();
            pending.pop();
            const auto& edges = residual[from];
            for (std::size_t index = 0; index < edges.size(); ++index)
            {
                const auto& edge = edges[index];
                if (edge.remaining > 0 && previous.try_emplace(edge.to, from, index).second)
                {
                    if (edge.to == sink) break;
                    pending.push(edge.to);
                }
            }
        }
        if (!previous.count(sink)) return total;

        double added = std::numeric_limits<double>::infinity();
        for (int to = sink; to != source; )
        {
            const auto [from, index] = previous.at(to);
            added = std::min(added, residual.at(from)[index].remaining);
            to = from;
        }
        for (int to = sink; to != source; )
        {
            const auto [from, index] = previous.at(to);
            auto& edge = residual.at(from)[index];
            edge.remaining -= added;
            residual.at(to)[edge.reverseIndex].remaining += added;
            to = from;
        }
        total += added;
    }
}

double GasNetwork::shortestPath(int source, int sink, const std::unordered_map<int, Pipe>& pipes,
    std::vector<int>& path) const
{
    path.clear();
    constexpr double infinity = std::numeric_limits<double>::infinity();
    std::unordered_map<int, std::vector<int>> outgoing;
    for (const auto& [pipeId, connection] : connections)
        outgoing[connection.inletId].push_back(pipeId);

    using QueueEntry = std::pair<double, int>;
    std::priority_queue<QueueEntry, std::vector<QueueEntry>, std::greater<QueueEntry>> pending;
    std::unordered_map<int, double> distances;
    std::unordered_map<int, int> previousPipe;
    distances.emplace(source, 0);
    pending.emplace(0, source);
    while (!pending.empty())
    {
        const auto [distance, station] = pending.top();
        pending.pop();
        if (distance != distances.at(station)) continue;
        if (station == sink)
        {
            for (int to = sink; to != source; )
            {
                const int pipeId = previousPipe.at(to);
                path.push_back(pipeId);
                to = connections.at(pipeId).inletId;
            }
            std::reverse(path.begin(), path.end());
            return distance;
        }
        for (int pipeId : outgoing[station])
        {
            const double weight = pipes.at(pipeId).getWeight();
            if (!std::isfinite(weight)) continue;

            const int next = connections.at(pipeId).outletId;
            const double candidate = distance + weight;
            const auto old = distances.find(next);
            if (old == distances.end() || candidate < old->second)
            {
                distances[next] = candidate;
                previousPipe[next] = pipeId;
                pending.emplace(candidate, next);
            }
        }
    }
    return infinity;
}
