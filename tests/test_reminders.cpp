#include "History.h"
#include <cassert>
#include <iostream>
#include <vector>

int main()
{
    Reminder out;
    CircularQueue q;
    assert(!q.dequeue(out) && !q.peek(out) && !q.remove(1));
    assert(!q.enqueue({0,100,0}));
    for(int i=1;i<=64;++i) assert(q.enqueue({i,100,0}));
    assert(q.isFull() && q.frontIndex()==q.rearIndex() && !q.enqueue({65,100,0}));
    for(int i=1;i<=10;++i) { assert(q.dequeue(out)); assert(out.taskId==i); }
    for(int i=65;i<=74;++i) assert(q.enqueue({i,100,0}));
    assert(q.isFull() && q.frontIndex()==10 && q.rearIndex()==10);
    assert(q.peek(out) && out.taskId==11);
    for(int i=11;i<=74;++i) { assert(q.dequeue(out)); assert(out.taskId==i); }
    assert(q.isEmpty());
    std::cout << "PASS underflow, overflow, FIFO and physical wraparound\n";
    for(int i=1;i<=4;++i) assert(q.enqueue({i,100,0}));
    assert(q.remove(2) && q.remove(4) && !q.remove(99));
    CircularQueue copy=q;
    assert(q.dequeue(out) && out.taskId==1 && q.dequeue(out) && out.taskId==3);
    assert(copy.size()==2 && copy.peek(out) && out.taskId==1);
    std::cout << "PASS removal preserves order and value copy independence\n";
    AppState s; History h;
    int a=s.createTask("A","","Study",Priority::High), b=s.createTask("B","","Study",Priority::Low), c=s.createTask("C","","Study",Priority::Medium);
    assert(a && b && c);
    auto& r=s.reminders;
    constexpr std::int64_t now=100000;
    assert(!r.add(999,0,0,now,s.tasks) && !r.add(a,-1,0,now,s.tasks));
    assert(r.add(a,10,0,now,s.tasks) && r.add(b,0,2,now,s.tasks));
    assert(!r.add(b,0,0,now,s.tasks));
    std::vector<int> fired;
    auto notify=[&](int id){fired.push_back(id);};
    assert(r.check(now,s.tasks,notify)==1 && (fired==std::vector<int>{b}));
    assert(r.check(now,s.tasks,notify)==0 && r.check(now+119,s.tasks,notify)==0);
    assert(r.check(now+120,s.tasks,notify)==1 && (fired==std::vector<int>{b,b}));
    assert(r.check(now+600,s.tasks,notify)==2 && (fired==std::vector<int>{b,b,a,b}));
    assert(!r.entries().contains(a) && r.entries().contains(b));
    assert(r.check(now+600,s.tasks,notify)==0);
    std::cout << "PASS duplicate rejection, due item behind future item, one-time and repeating notifications\n";
    assert(h.perform(s,"Add",[&]{return r.add(c,10,0,now,s.tasks);}));
    assert(h.undo(s) && !r.entries().contains(c));
    assert(h.redo(s) && r.entries().contains(c));
    assert(h.perform(s,"Complete",[&]{return s.completeTask(c);}));
    assert(!r.entries().contains(c) && h.undo(s) && r.entries().contains(c));
    assert(h.redo(s) && !r.entries().contains(c));
    assert(!r.add(c,0,0,now,s.tasks));
    assert(h.perform(s,"Delete",[&]{return s.deleteTask(b);}));
    assert(!r.entries().contains(b) && h.undo(s) && r.entries().contains(b));
    assert(h.redo(s) && !r.entries().contains(b));
    std::cout << "PASS history, completion, deletion and completed-task rejection\n";
    assert(r.add(a,10,0,now,s.tasks));
    assert(h.perform(s,"Process",[&]{return s.processNext();}));
    assert(!r.entries().contains(a) && h.undo(s) && r.entries().contains(a));
    assert(h.perform(s,"Remove",[&]{return r.remove(a);}));
    assert(!r.entries().contains(a) && h.undo(s) && r.entries().contains(a));
    std::cout << "PASS FIFO completion and reminder removal undo\n";
    AppState full;
    for(int i=1;i<=65;++i) {
        int id=full.createTask("Task","","Study",Priority::Low);
        assert(id==i);
        assert(full.reminders.add(id,0,1,now,full.tasks)==(i<=64));
    }
    int n=0;
    assert(full.reminders.check(now,full.tasks,[&](int){++n;})==64 && n==64);
    assert(full.reminders.entries().isFull());
    assert(full.reminders.check(now,full.tasks,[&](int){++n;})==0 && n==64);
    std::cout << "PASS full reminder queue rotation and no same-time duplicates\n";
    std::cout << "All 6 reminder test groups passed.\n";
}
