#include "Graph.h"
#include <memory>
#include <utility>

Graph::Vertex* Graph::find(int id) const
{
    for (Vertex* v = head; v; v = v->next)
        if (v->id == id) return v;
    return nullptr;
}

bool Graph::addVertex(int id)
{
    if (id <= 0 || find(id)) return false;
    Vertex* v = new Vertex(id);
    v->next = head;
    head = v;
    ++vertices;
    return true;
}

// Follow prerequisite links using an explicit DFS stack.
bool Graph::reachable(Vertex* start, Vertex* target)
{
    auto stack = std::make_unique<Vertex*[]>(vertices);
    for (Vertex* v = head; v; v = v->next) v->visited = false;
    std::size_t top = 0;
    start->visited = true;
    stack[top++] = start;
    while (top != 0)
    {
        Vertex* v = stack[--top];
        if (v == target) return true;
        for (Edge* e = v->requirements; e; e = e->next)
        {
            Vertex* p = e->prerequisite;
            if (!p->visited)
            {
                p->visited = true;
                stack[top++] = p;
            }
        }
    }
    return false;
}

Graph::Result Graph::addDependency(int dependent, int prerequisite)
{
    Vertex* d = find(dependent);
    Vertex* p = find(prerequisite);
    if (!d || !p) return Result::Missing;
    if (d == p) return Result::Self;
    for (Edge* e = d->requirements; e; e = e->next)
        if (e->prerequisite == p) return Result::Duplicate;
    // Adding d's requirement p would form a cycle if p already requires d.
    if (reachable(p, d)) return Result::Cycle;
    d->requirements = new Edge{p, d->requirements};
    ++edges;
    return Result::Added;
}

bool Graph::removeDependency(int dependent, int prerequisite)
{
    Vertex* d = find(dependent);
    if (!d) return false;
    Edge** link = &d->requirements;
    while (*link)
    {
        Edge* e = *link;
        if (e->prerequisite->id == prerequisite)
        {
            *link = e->next;
            delete e;
            --edges;
            return true;
        }
        link = &e->next;
    }
    return false;
}

bool Graph::removeVertex(int id)
{
    Vertex** link = &head;
    while (*link && (*link)->id != id) link = &(*link)->next;
    if (!*link) return false;
    Vertex* victim = *link;
    // Remove all references to victim before freeing it.
    for (Vertex* v = head; v; v = v->next)
    {
        if (v == victim) continue;
        Edge** edge = &v->requirements;
        while (*edge)
        {
            if ((*edge)->prerequisite == victim)
            {
                Edge* old = *edge;
                *edge = old->next;
                delete old;
                --edges;
            }
            else edge = &(*edge)->next;
        }
    }
    while (victim->requirements)
    {
        Edge* e = victim->requirements;
        victim->requirements = e->next;
        delete e;
        --edges;
    }
    *link = victim->next;
    delete victim;
    --vertices;
    return true;
}

void Graph::forEachVertex(const std::function<void(int)>& visit) const
{
    for (const Vertex* v = head; v; v = v->next) visit(v->id);
}
void Graph::forEachEdge(const std::function<void(int,int)>& visit) const
{
    for (const Vertex* v = head; v; v = v->next)
        for (const Edge* e = v->requirements; e; e = e->next)
            visit(e->prerequisite->id, v->id);
}
void Graph::forEachPrerequisite(int id, const std::function<void(int)>& visit) const
{
    const Vertex* v = find(id);
    if (v) for (const Edge* e = v->requirements; e; e = e->next)
        visit(e->prerequisite->id);
}
void Graph::forEachDependent(int id, const std::function<void(int)>& visit) const
{
    forEachEdge([&](int p, int d) { if (p == id) visit(d); });
}

void Graph::clear() noexcept
{
    while (head)
    {
        Vertex* v = head;
        head = v->next;
        while (v->requirements)
        {
            Edge* e = v->requirements;
            v->requirements = e->next;
            delete e;
        }
        delete v;
    }
    vertices = edges = 0;
}
Graph::~Graph() { clear(); }
void Graph::swap(Graph& other) noexcept
{
    using std::swap;
    swap(head, other.head);
    swap(vertices, other.vertices);
    swap(edges, other.edges);
}
Graph::Graph(const Graph& other)
{
    Graph copy;
    // Copy vertices first, then rebuild edges using the new vertex addresses.
    Vertex** tail = &copy.head;
    for (const Vertex* v = other.head; v; v = v->next)
    {
        *tail = new Vertex(v->id);
        tail = &(*tail)->next;
        ++copy.vertices;
    }
    Vertex* dest = copy.head;
    for (const Vertex* v = other.head; v; v = v->next, dest = dest->next)
    {
        Edge** edgeTail = &dest->requirements;
        for (const Edge* e = v->requirements; e; e = e->next)
        {
            *edgeTail = new Edge{copy.find(e->prerequisite->id), nullptr};
            edgeTail = &(*edgeTail)->next;
            ++copy.edges;
        }
    }
    swap(copy);
}
