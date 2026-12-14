#pragma once
// ============================================================================
//  Graph.h  -  Manually implemented undirected graph (ADJACENCY MATRIX)
//
//  Implementation : fixed-size adjacency matrix (MAX_VERTICES = 10),
//                   integer vertex IDs mapped to matrix indices.
//  BFS            : uses the manually implemented ds::Queue.
//  Complexity     : addVertex O(V) (duplicate check), addEdge O(V),
//                   isConnected O(V), BFS O(V^2) with an adjacency matrix
//  Used by        : GameManager (physical room map), Visualizer (Graph tab)
// ============================================================================

#include <ostream>
#include <string>

#include "LinkedList.h"
#include "Queue.h"

namespace ds {

class Graph {
public:
    static constexpr int MAX_VERTICES = 10;

    Graph() { clear(); }

    // Adds a vertex. Fails if the ID exists or the graph is full.
    bool addVertex(int id, const std::string& label = std::string()) {
        if (vertexCountValue >= MAX_VERTICES || indexOf(id) != -1) return false;
        ids[vertexCountValue] = id;
        labels[vertexCountValue] = label.empty() ? std::to_string(id) : label;
        ++vertexCountValue;
        return true;
    }

    // Adds an UNDIRECTED edge a <-> b. Self-loops and duplicates are rejected.
    bool addEdge(int a, int b) {
        const int i = indexOf(a);
        const int j = indexOf(b);
        if (i == -1 || j == -1 || i == j || adj[i][j]) return false;
        adj[i][j] = adj[j][i] = true;
        return true;
    }

    bool removeEdge(int a, int b) {
        const int i = indexOf(a);
        const int j = indexOf(b);
        if (i == -1 || j == -1 || !adj[i][j]) return false;
        adj[i][j] = adj[j][i] = false;
        return true;
    }

    bool hasVertex(int id) const { return indexOf(id) != -1; }

    // True when there is a DIRECT edge between a and b.
    bool isConnected(int a, int b) const {
        const int i = indexOf(a);
        const int j = indexOf(b);
        return i != -1 && j != -1 && adj[i][j];
    }

    // True when b can be reached from a through any path (uses BFS).
    bool isReachable(int a, int b) const {
        if (!hasVertex(a) || !hasVertex(b)) return false;
        LinkedList<int> order;
        BFS(a, order);
        return order.contains(b);
    }

    std::string label(int id) const {
        const int i = indexOf(id);
        return i == -1 ? std::string() : labels[i];
    }

    int vertexCount() const noexcept { return vertexCountValue; }
    int size() const noexcept { return vertexCountValue; }
    bool isEmpty() const noexcept { return vertexCountValue == 0; }

    int edgeCount() const {
        int edges = 0;
        for (int i = 0; i < vertexCountValue; ++i)
            for (int j = i + 1; j < vertexCountValue; ++j)
                if (adj[i][j]) ++edges;
        return edges;
    }

    // Prints the adjacency matrix.
    void display(std::ostream& out) const {
        out << "     ";
        for (int j = 0; j < vertexCountValue; ++j) out << pad(ids[j]);
        out << "\n";
        for (int i = 0; i < vertexCountValue; ++i) {
            out << pad(ids[i]);
            for (int j = 0; j < vertexCountValue; ++j) out << pad(adj[i][j] ? 1 : 0);
            out << "\n";
        }
    }

    // Breadth-First Search from `start`. Fills `order` with the visit order.
    // Uses ds::Queue. O(V^2) because every dequeued vertex scans its matrix row.
    void BFS(int start, LinkedList<int>& order) const {
        int parent[MAX_VERTICES];
        bfsCore(start, order, parent);
    }

    // Shortest path (fewest edges) from start to goal, reconstructed from the
    // BFS parent array. Returns false if goal is unreachable.
    bool shortestPath(int start, int goal, LinkedList<int>& path) const {
        const int s = indexOf(start);
        const int g = indexOf(goal);
        if (s == -1 || g == -1) return false;
        LinkedList<int> order;
        int parent[MAX_VERTICES];
        bfsCore(start, order, parent);
        if (s != g && parent[g] == -1) return false;
        // Walk back from the goal and insert at the beginning -> start..goal
        for (int v = g; v != -1; v = parent[v]) {
            path.insertAtBeginning(ids[v]);
            if (v == s) break;
        }
        return true;
    }

    void clear() noexcept {
        vertexCountValue = 0;
        for (int i = 0; i < MAX_VERTICES; ++i) {
            ids[i] = 0;
            labels[i].clear();
            for (int j = 0; j < MAX_VERTICES; ++j) adj[i][j] = false;
        }
    }

    template <typename Func>
    void forEachVertex(Func visit) const {          // visit(id, label)
        for (int i = 0; i < vertexCountValue; ++i) visit(ids[i], labels[i]);
    }

    template <typename Func>
    void forEachEdge(Func visit) const {            // visit(idA, idB)
        for (int i = 0; i < vertexCountValue; ++i)
            for (int j = i + 1; j < vertexCountValue; ++j)
                if (adj[i][j]) visit(ids[i], ids[j]);
    }

    template <typename Func>
    void forEachNeighbor(int id, Func visit) const { // visit(neighborId)
        const int i = indexOf(id);
        if (i == -1) return;
        for (int j = 0; j < vertexCountValue; ++j)
            if (adj[i][j]) visit(ids[j]);
    }

private:
    int indexOf(int id) const {
        for (int i = 0; i < vertexCountValue; ++i)
            if (ids[i] == id) return i;
        return -1;
    }

    void bfsCore(int start, LinkedList<int>& order, int (&parent)[MAX_VERTICES]) const {
        for (int i = 0; i < MAX_VERTICES; ++i) parent[i] = -1;
        const int s = indexOf(start);
        if (s == -1) return;

        bool visited[MAX_VERTICES] = {false};
        Queue<int> queue;                 // our own Queue, not std::queue
        visited[s] = true;
        queue.enqueue(s);

        while (!queue.isEmpty()) {
            const int u = queue.dequeue();
            order.insertAtEnd(ids[u]);
            for (int v = 0; v < vertexCountValue; ++v) {
                if (adj[u][v] && !visited[v]) {
                    visited[v] = true;
                    parent[v] = u;
                    queue.enqueue(v);
                }
            }
        }
    }

    static std::string pad(int value) {
        std::string s = std::to_string(value);
        while (s.size() < 5) s = " " + s;
        return s;
    }

    int ids[MAX_VERTICES];
    std::string labels[MAX_VERTICES];
    bool adj[MAX_VERTICES][MAX_VERTICES];
    int vertexCountValue = 0;
};

} // namespace ds
