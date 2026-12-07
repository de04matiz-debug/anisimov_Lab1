#pragma once
#include "Pipe.h"
#include <map>
#include <unordered_map>
#include <vector>

struct Connection
{
    int inletId;
    int outletId;
};

class GasNetwork
{
    std::map<int, Connection> connections;

public:
    bool isPipeConnected(int pipeId) const;
    bool connect(int pipeId, int inletId, int outletId);
    void disconnectPipe(int pipeId);
    void disconnectStation(int stationId);
    void clear() { connections.clear(); }
    const std::map<int, Connection>& getConnections() const { return connections; }
    bool topologicalSort(const std::vector<int>& stationIds, std::vector<int>& order) const;
    double maxFlow(int source, int sink, const std::unordered_map<int, Pipe>& pipes) const;
    double shortestPath(int source, int sink, const std::unordered_map<int, Pipe>& pipes,
        std::vector<int>& path) const;
};
