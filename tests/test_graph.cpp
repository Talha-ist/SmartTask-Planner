#include "History.h"
#include <cassert>
#include <iostream>
#include <set>
#include <utility>
using R = Graph::Result;
int main()
{
    Graph g;
    assert(!g.removeVertex(1) && g.addDependency(1,2)==R::Missing);
    for (int i=1;i<=5;++i) assert(g.addVertex(i));
    assert(!g.addVertex(1) && !g.addVertex(0));
    assert(g.addDependency(2,1)==R::Added && g.addDependency(3,2)==R::Added);
    assert(g.addDependency(4,1)==R::Added && g.addDependency(3,4)==R::Added);
    assert(g.addDependency(1,3)==R::Cycle && g.addDependency(2,1)==R::Duplicate);
    assert(g.addDependency(1,1)==R::Self && g.addDependency(5,99)==R::Missing);
    assert(g.vertexCount()==5 && g.edgeCount()==4);
    std::cout << "PASS vertices, duplicate/self/missing rejection, multi-path cycle detection\n";
    std::set<int> prerequisites, dependents;
    g.forEachPrerequisite(3,[&](int id){prerequisites.insert(id);});
    g.forEachDependent(1,[&](int id){dependents.insert(id);});
    assert((prerequisites==std::set<int>{2,4}) && (dependents==std::set<int>{2,4}));
    std::set<std::pair<int,int>> edges;
    g.forEachEdge([&](int p,int d){edges.emplace(p,d);});
    assert((edges==std::set<std::pair<int,int>>{{1,2},{2,3},{1,4},{4,3}}));
    Graph copy(g); assert(copy.removeVertex(2) && copy.edgeCount()==2 && g.edgeCount()==4);
    assert(copy.removeDependency(3,4) && !copy.removeDependency(3,4));
    assert(g.removeVertex(1) && g.edgeCount()==2 && !g.contains(1));
    g.swap(copy); assert(g.vertexCount()==4 && g.edgeCount()==1);
    std::cout << "PASS traversal, edge orientation, deletion cleanup, deep copy and swap\n";
    AppState s; History h;
    auto make=[&](const char* title,Priority p){return s.createTask(title,"","Study",p,"2026-12-01");};
    int a=make("Blocked first",Priority::Urgent), b=make("Prerequisite",Priority::Low), c=make("Other requirement",Priority::Medium);
    assert(s.dependencies.vertexCount()==3);
    assert(h.perform(s,"Add dependency",[&]{return s.addDependency(a,b)==R::Added;}));
    assert(h.perform(s,"Add dependency",[&]{return s.addDependency(a,c)==R::Added;}));
    assert(!s.canComplete(a) && !s.completeTask(a) && !s.processNext() && !s.processPriority());
    assert(s.pending.peek()==a && s.buildPriorityQueue().peek()==a && s.pending.size()==3);
    assert(s.completeTask(b) && !s.canComplete(a));
    assert(s.completeTask(c) && s.canComplete(a));
    assert(s.reminders.add(a,10,0,1000,s.tasks));
    assert(h.perform(s,"Process priority",[&]{return s.processPriority();}));
    assert(s.tasks.find(a)->getStatus()==TaskStatus::Completed && !s.pending.contains(a) && !s.reminders.entries().contains(a));
    assert(h.undo(s) && s.pending.peek()==a && s.reminders.entries().contains(a) && s.canComplete(a));
    assert(h.redo(s) && !s.pending.contains(a));
    std::cout << "PASS completion restrictions for manual/FIFO/priority, multiple prerequisites and history\n";
    int d=make("New pending",Priority::High);
    assert(s.addDependency(a,d)==R::CompletedConflict);
    assert(s.addDependency(a,b)==R::Duplicate);
    assert(s.addDependency(d,b)==R::Added);
    assert(h.perform(s,"Delete prerequisite",[&]{return s.deleteTask(b);}));
    assert(!s.dependencies.contains(b) && s.dependencies.edgeCount()==1);
    assert(h.undo(s) && s.dependencies.contains(b) && s.dependencies.edgeCount()==3);
    assert(h.redo(s) && s.dependencies.edgeCount()==1);
    assert(h.perform(s,"Remove dependency",[&]{return s.dependencies.removeDependency(a,c);}));
    assert(s.dependencies.edgeCount()==0 && h.undo(s) && s.dependencies.edgeCount()==1);
    assert(h.redo(s) && s.dependencies.edgeCount()==0);
    std::cout << "PASS completed-task guard, prerequisite deletion, edge undo/redo\n";
    assert(s.recurring.enable(d,s.tasks,"2026-12-01"));
    assert(s.generateRecurring("2026-12-02")==1);
    int occurrence=0;
    s.tasks.forEach([&](const Task& t){if(t.getRecurringSourceId()==d) occurrence=t.getId();});
    assert(occurrence && s.dependencies.contains(occurrence) && s.canComplete(occurrence));
    assert(s.generateRecurring("2026-12-02")==0 && s.dependencies.vertexCount()==static_cast<std::size_t>(s.tasks.size()));
    std::cout << "PASS recurring vertex synchronization and duplicate prevention\n";
    // Long chain: iterative DFS safely rejects a cycle.
    Graph chain;
    for(int i=1;i<=300;++i) assert(chain.addVertex(i));
    for(int i=2;i<=300;++i) assert(chain.addDependency(i,i-1)==R::Added);
    assert(chain.addDependency(1,300)==R::Cycle && chain.edgeCount()==299);
    assert(chain.removeVertex(150) && chain.edgeCount()==297);
    assert(chain.addDependency(1,300)==R::Added);
    std::cout << "PASS 300-vertex DFS chain and removal\nAll 6 graph test groups passed.\n";
}
