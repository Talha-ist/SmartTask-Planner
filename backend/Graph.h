#pragma once
#include <cstddef>
#include <functional>

// Directed graph: an edge prerequisite -> dependent.
// Each vertex stores its incoming adjacency list (prerequisites).
class Graph
{
    struct Vertex;
    struct Edge
    {
        Vertex* prerequisite;
        Edge* next;
    };
    struct Vertex
    {
        int id;
        Edge* requirements = nullptr;
        Vertex* next = nullptr;
        bool visited = false; // scratch space for DFS
        explicit Vertex(int value) : id(value) {}
    };
    Vertex* head = nullptr;
    std::size_t vertices = 0, edges = 0;
    Vertex* find(int id) const;
    bool reachable(Vertex* start, Vertex* target);
    void clear() noexcept;
public:
    enum class Result { Added, Missing, Self, Duplicate, Cycle, CompletedConflict };
    Graph() = default;
    ~Graph();
    Graph(const Graph& other);
    Graph& operator=(const Graph&) = delete;
    void swap(Graph& other) noexcept;
    bool addVertex(int id);
    bool removeVertex(int id);
    bool contains(int id) const { return find(id) != nullptr; }
    std::size_t vertexCount() const { return vertices; }
    std::size_t edgeCount() const { return edges; }
    Result addDependency(int dependent, int prerequisite);
    bool removeDependency(int dependent, int prerequisite);
    void forEachVertex(const std::function<void(int)>& visit) const;
    void forEachEdge(const std::function<void(int,int)>& visit) const;
    void forEachPrerequisite(int id, const std::function<void(int)>& visit) const;
    void forEachDependent(int id, const std::function<void(int)>& visit) const;
};
