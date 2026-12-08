#include "project/graph.h"

#include <algorithm>
#include <limits>
#include <queue>
#include <stack>
#include <stdexcept>
#include <unordered_set>

Graph::Graph() = default;

bool Graph::empty() const noexcept {
    return adjacency_.empty();
}

std::size_t Graph::vertexCount() const noexcept {
    return adjacency_.size();
}

std::size_t Graph::edgeCount() const noexcept {
    std::size_t count = 0;
    for (const auto& [vertex, neighbors] : adjacency_) {
        count += neighbors.size();
    }
    return count;
}

bool Graph::addVertex(const Vertex& vertex) {
    return adjacency_.emplace(vertex, decltype(adjacency_)::mapped_type{}).second;
}

bool Graph::addEdge(const Vertex& from, const Vertex& to, int weight) {
    adjacency_.emplace(from, decltype(adjacency_)::mapped_type{});
    adjacency_.emplace(to, decltype(adjacency_)::mapped_type{});

    auto& adj = adjacency_.at(from);
    if (adj.find(to) != adj.end()) {
        return false;
    }

    return adj.emplace(to, weight).second;
}

bool Graph::removeVertex(const Vertex& vertex) {
    const auto it = adjacency_.find(vertex);
    if (it == adjacency_.end()) {
        return false;
    }

    adjacency_.erase(it);

    for (auto& [_, adj] : adjacency_) {
        adj.erase(vertex);
    }

    return true;
}

bool Graph::removeEdge(const Vertex& from, const Vertex& to) {
    const auto it = adjacency_.find(from);
    if (it == adjacency_.end()) {
        return false;
    }

    return it->second.erase(to) != 0;
}

bool Graph::containsVertex(const Vertex& vertex) const {
    return adjacency_.find(vertex) != adjacency_.end();
}

bool Graph::containsEdge(const Vertex& from, const Vertex& to) const {
    const auto it = adjacency_.find(from);
    if (it == adjacency_.end()) {
        return false;
    }
    const auto& adj = it->second;
    return std::find_if(adj.begin(), adj.end(), [&to](const auto& entry) {
        return entry.first == to;
    }) != adj.end();
}

std::vector<Graph::Vertex> Graph::neighbors(const Vertex& vertex) const {
    const auto it = adjacency_.find(vertex);
    if (it == adjacency_.end()) {
        throw std::out_of_range("Vertex not found: " + vertex);
    }

    std::vector<Vertex> result;
    result.reserve(it->second.size());
    for (const auto& [to, _] : it->second) {
        result.push_back(to);
    }
    return result;
}

int Graph::weight(const Vertex& from, const Vertex& to) const {
    const auto from_it = adjacency_.find(from);
    if (from_it == adjacency_.end()) {
        return 0;
    }
    const auto edge_it = from_it->second.find(to);
    return edge_it == from_it->second.end() ? 0 : edge_it->second;
}

std::size_t Graph::inDegree(const Vertex& vertex) const {
    std::size_t degree = 0;
    for (const auto& [_, adj] : adjacency_) {
        degree += adj.count(vertex);
    }
    return degree;
}

std::size_t Graph::outDegree(const Vertex& vertex) const {
    const auto it = adjacency_.find(vertex);
    if (it == adjacency_.end()) {
        return 0;
    }
    return it->second.size();
}

std::vector<Graph::Vertex> Graph::vertices() const {
    std::vector<Vertex> result;
    result.reserve(adjacency_.size());
    for (const auto& [vertex, _] : adjacency_) {
        result.push_back(vertex);
    }
    std::sort(result.begin(), result.end());
    return result;
}

std::vector<std::pair<Graph::Vertex, Graph::Vertex>> Graph::edges() const {
    std::vector<std::pair<Vertex, Vertex>> result;
    result.reserve(edgeCount());
    for (const auto& [from, neighbors] : adjacency_) {
        for (const auto& [to, _] : neighbors) {
            result.emplace_back(from, to);
        }
    }
    std::sort(result.begin(), result.end());
    return result;
}

std::vector<Graph::Vertex> Graph::bfs(const Vertex& start) const {
    if (!containsVertex(start)) {
        throw std::out_of_range("Start vertex not found: " + start);
    }

    std::vector<Vertex> order;
    std::unordered_set<Vertex> visited;
    std::queue<Vertex> q;

    visited.insert(start);
    q.push(start);

    while (!q.empty()) {
        Vertex current = q.front();
        q.pop();
        order.push_back(current);

        for (const auto& [next, _] : adjacency_.at(current)) {
            if (visited.insert(next).second) {
                q.push(next);
            }
        }
    }

    return order;
}

std::vector<Graph::Vertex> Graph::dfs(const Vertex& start) const {
    if (!containsVertex(start)) {
        throw std::out_of_range("Start vertex not found: " + start);
    }

    std::unordered_map<Vertex, bool> visited;
    for (const auto& [v, _] : adjacency_) {
        visited[v] = false;
    }

    return dfsVisit(start, visited);
}

std::vector<Graph::Vertex> Graph::dfsVisit(
    const Vertex& vertex,
    std::unordered_map<Vertex, bool>& visited) const {
    if (!containsVertex(vertex)) {
        throw std::out_of_range("Vertex not found: " + vertex);
    }

    std::vector<Vertex> order;
    if (visited[vertex]) {
        return order;
    }

    visited[vertex] = true;
    order.push_back(vertex);

    for (const auto& [next, _] : adjacency_.at(vertex)) {
        if (!visited[next]) {
            std::vector<Vertex> sub = dfsVisit(next, visited);
            order.insert(order.end(), sub.begin(), sub.end());
        }
    }

    return order;
}

bool Graph::hasPath(const Vertex& from, const Vertex& to) const {
    if (!containsVertex(from) || !containsVertex(to)) {
        return false;
    }
    if (from == to) {
        return true;
    }

    std::unordered_set<Vertex> visited;
    std::queue<Vertex> q;

    visited.insert(from);
    q.push(from);

    while (!q.empty()) {
        Vertex current = q.front();
        q.pop();

        for (const auto& [next, _] : adjacency_.at(current)) {
            if (next == to) {
                return true;
            }
            if (visited.insert(next).second) {
                q.push(next);
            }
        }
    }

    return false;
}

std::vector<Graph::Vertex> Graph::shortestPath(const Vertex& from, const Vertex& to) const {
    if (!containsVertex(from) || !containsVertex(to)) {
        throw std::out_of_range("Vertex not found in shortestPath");
    }
    if (from == to) {
        return {from};
    }

    using State = std::pair<long long, Vertex>;
    std::priority_queue<State, std::vector<State>, std::greater<State>> pq;
    std::unordered_map<Vertex, long long> dist;
    std::unordered_map<Vertex, Vertex> parent;

    for (const auto& [v, _] : adjacency_) {
        dist[v] = std::numeric_limits<long long>::max();
    }

    dist[from] = 0;
    pq.emplace(0, from);

    while (!pq.empty()) {
        const auto [d, current] = pq.top();
        pq.pop();

        if (d > dist[current]) {
            continue;
        }
        if (current == to) {
            break;
        }

        for (const auto& [next, _] : adjacency_.at(current)) {
            const int w = weight(current, next);
            if (w < 0) {
                throw std::invalid_argument("Negative edge weights are not supported by shortestPath");
            }
            if (dist[current] != std::numeric_limits<long long>::max()) {
                const long long next_dist = dist[current] + static_cast<long long>(w);
                if (next_dist < dist[next]) {
                    dist[next] = next_dist;
                    parent[next] = current;
                    pq.emplace(next_dist, next);
                }
            }
        }
    }

    if (dist[to] == std::numeric_limits<long long>::max()) {
        return {};
    }

    std::vector<Vertex> path;
    for (Vertex at = to; ; at = parent.at(at)) {
        path.push_back(at);
        if (at == from) {
            break;
        }
    }
    std::reverse(path.begin(), path.end());
    return path;
}

Graph Graph::transpose() const {
    Graph rev;
    for (const auto& [v, _] : adjacency_) {
        rev.addVertex(v);
    }
    for (const auto& [from, adj] : adjacency_) {
        for (const auto& [to, _] : adj) {
            rev.addEdge(to, from, weight(from, to));
        }
    }
    return rev;
}

std::vector<std::vector<Graph::Vertex>> Graph::stronglyConnectedComponents() const {
    std::unordered_set<Vertex> visited;
    std::stack<Vertex> finish_order;

    auto collectFinishOrder = [&](const Vertex& start, auto& self) -> void {
        visited.insert(start);
        for (const auto& [next, _] : adjacency_.at(start)) {
            if (visited.find(next) == visited.end()) {
                self(next, self);
            }
        }
        finish_order.push(start);
    };

    for (const auto& [v, _] : adjacency_) {
        if (visited.find(v) == visited.end()) {
            collectFinishOrder(v, collectFinishOrder);
        }
    }

    const Graph rev = transpose();
    std::unordered_set<Vertex> rev_visited;
    std::vector<std::vector<Vertex>> sccs;

    while (!finish_order.empty()) {
        const Vertex v = finish_order.top();
        finish_order.pop();

        if (rev_visited.find(v) != rev_visited.end()) {
            continue;
        }

        std::vector<Vertex> component;
        std::queue<Vertex> q;
        rev_visited.insert(v);
        q.push(v);

        while (!q.empty()) {
            const Vertex current = q.front();
            q.pop();
            component.push_back(current);

            for (const auto& [next, _] : rev.adjacency_.at(current)) {
                if (rev_visited.find(next) == rev_visited.end()) {
                    rev_visited.insert(next);
                    q.push(next);
                }
            }
        }

        std::sort(component.begin(), component.end());
        sccs.push_back(std::move(component));
    }

    return sccs;
}

bool Graph::isStronglyConnected() const {
    if (adjacency_.empty()) {
        return true;
    }
    return stronglyConnectedComponents().size() == 1;
}

std::vector<Graph::Vertex> Graph::topologicalOrder() const {
    std::unordered_map<Vertex, std::size_t> in_deg;
    for (const auto& [v, _] : adjacency_) {
        in_deg[v] = 0;
    }
    for (const auto& [_, adj] : adjacency_) {
        for (const auto& [to, _] : adj) {
            ++in_deg[to];
        }
    }

    std::queue<Vertex> q;
    for (const auto& [v, deg] : in_deg) {
        if (deg == 0) {
            q.push(v);
        }
    }

    std::vector<Vertex> order;
    order.reserve(adjacency_.size());

    while (!q.empty()) {
        const Vertex current = q.front();
        q.pop();
        order.push_back(current);

        for (const auto& [next, _] : adjacency_.at(current)) {
            if (--in_deg[next] == 0) {
                q.push(next);
            }
        }
    }

    if (order.size() != adjacency_.size()) {
        throw std::logic_error("Graph contains a cycle; topological order does not exist");
    }

    return order;
}