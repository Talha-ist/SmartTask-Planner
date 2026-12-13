#include "History.h"
#include <cassert>
#include <iostream>
#include <stdexcept>
#include <vector>

static std::vector<int> ids(const Queue& q)
{
    std::vector<int> result; // Test helper only; core queue is manually linked.
    q.forEach([&](int id){ result.push_back(id); });
    return result;
}
static void expect(const AppState& state, std::vector<int> expected)
{
    assert(ids(state.pending) == expected);
    assert(state.pending.size() == expected.size());
    std::vector<int> actual;
    state.tasks.forEach([&](const Task& t){
        if(t.getStatus() == TaskStatus::Pending) actual.push_back(t.getId());
    });
    assert(actual == expected);
    assert(state.tasks.size() == state.navigation.size());
}
static int create(AppState& s, History& h, const char* title, Priority p = Priority::Medium)
{
    int id = 0;
    assert(h.perform(s,"Create task",[&]{ id = s.createTask(title,"notes","Study",p,"2026-11-29"); return id != 0; }));
    return id;
}
int main()
{
    {
        Queue q(3);
        assert(q.isEmpty() && !q.dequeue() && q.peek() == 0 && !q.remove(1));
        assert(!q.enqueue(0));
        assert(q.enqueue(1) && q.enqueue(2) && q.enqueue(3));
        assert(q.isFull() && !q.enqueue(4) && q.peek() == 1);
        assert(q.dequeue() && q.peek() == 2 && q.enqueue(4));
        assert((ids(q) == std::vector<int>{2,3,4}));
        assert(q.dequeue() && q.dequeue() && q.dequeue() && q.isEmpty());
        assert(q.enqueue(5) && q.peek() == 5);
        std::cout << "PASS FIFO, peek, empty, bounded overflow, reinsertion\n";
    }
    {
        Queue q;
        for(int id=1;id<=4;++id) assert(q.enqueue(id));
        assert(q.remove(2) && q.remove(4) && q.remove(1));
        assert((ids(q) == std::vector<int>{3}));
        Queue copy(q);
        assert(q.remove(3) && q.isEmpty() && q.enqueue(6));
        assert(copy.peek()==3 && q.peek()==6);
        q.swap(copy);
        assert(q.peek()==3 && copy.peek()==6);
        q.clear(); assert(q.isEmpty());
        std::cout << "PASS head/middle/tail/only deletion, deep copy, swap, clear\n";
    }
    AppState s; History h;
    assert(!s.processNext());
    int a=create(s,h,"First",Priority::Low), b=create(s,h,"Second",Priority::Urgent), c=create(s,h,"Third");
    expect(s,{a,b,c});
    assert(h.perform(s,"Process pending task",[&]{return s.processNext();}));
    expect(s,{b,c}); assert(s.tasks.find(a)->getStatus()==TaskStatus::Completed);
    assert(h.undo(s)); expect(s,{a,b,c});
    assert(h.redo(s)); expect(s,{b,c});
    std::cout << "PASS FIFO ignores priority, completes task, undo/redo restores order\n";
    assert(h.perform(s,"Complete task",[&]{return s.completeTask(c);}));
    expect(s,{b}); assert(h.undo(s)); expect(s,{b,c});
    assert(h.perform(s,"Delete task",[&]{return s.deleteTask(c);}));
    expect(s,{b}); assert(h.undo(s)); expect(s,{b,c});
    assert(h.redo(s)); expect(s,{b});
    assert(h.perform(s,"Delete completed",[&]{return s.deleteTask(a);})); expect(s,{b});
    assert(h.undo(s)); expect(s,{b});
    std::cout << "PASS direct completion/deletion and undo/redo consistency\n";
    assert(h.perform(s,"Edit",[&]{return s.tasks.updateTask(b,"Renamed","notes","Study",Priority::Low);}));
    expect(s,{b}); assert(h.undo(s)); expect(s,{b}); assert(h.redo(s)); expect(s,{b});
    assert(h.perform(s,"Enable",[&]{return s.recurring.enable(b,s.tasks,"2026-11-29");}));
    assert(s.generateRecurring("2026-11-30")==1);
    int d=0;
    s.tasks.forEach([&](const Task& t){if(t.getRecurringSourceId()==b)d=t.getId();});
    assert(d>c); expect(s,{b,d});
    assert(s.generateRecurring("2026-11-30")==0); expect(s,{b,d});
    std::cout << "PASS editing preserves order, recurring occurrence enqueued once\n";
    h.clear();
    int e=create(s,h,"New task"); expect(s,{b,d,e});
    assert(h.undo(s)); expect(s,{b,d});
    int f=create(s,h,"New branch"); assert(f>e && !h.redo(s)); expect(s,{b,d,f});
    assert(!h.perform(s,"Rejected",[&]{return s.completeTask(999);})); expect(s,{b,d,f});
    try { h.perform(s,"Throw",[&]() -> bool {s.processNext(); throw std::runtime_error("test");}); assert(false); }
    catch(const std::runtime_error&) {}
    expect(s,{b,d,f});
    std::cout << "PASS new branch, no ID reuse, rejected operation, snapshot rollback\n";
    {
        AppState limited;
        Queue one(1); limited.pending.swap(one);
        assert(limited.createTask("A","","Study",Priority::Low,"2026-11-29")==1);
        assert(limited.createTask("B","","Study",Priority::Low,"2026-11-29")==0);
        assert(limited.recurring.enable(1,limited.tasks,"2026-11-29"));
        assert(limited.generateRecurring("2026-11-30")==0); expect(limited,{1});
        assert(limited.processNext());
        assert(limited.generateRecurring("2026-11-30")==1); expect(limited,{2});
    }
    std::cout << "PASS bounded full queue rejects task and retries recurrence\n";
    std::cout << "All 7 queue test groups passed.\n";
}
