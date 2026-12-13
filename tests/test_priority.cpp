#include "History.h"
#include <cassert>
#include <iostream>
#include <vector>
#include <algorithm>
#include <random>

static std::vector<int> order(const AppState& state)
{
    auto q = state.buildPriorityQueue();
    std::vector<int> result; // test helper only
    while (!q.isEmpty()) result.push_back(q.extract());
    return result;
}
int main()
{
    assert(isValidTime("00:00") && isValidTime("23:59"));
    assert(!isValidTime("24:00") && !isValidTime("12:60") && !isValidTime("1:00"));
    Task t(1,"A","","Study",Priority::High,"2026-12-01",0,"10:00");
    assert(t.statusAt("2026-12-01 10:00") == TaskStatus::Pending);
    assert(t.statusAt("2026-12-01 10:01") == TaskStatus::Overdue);
    assert(t.getStatus() == TaskStatus::Pending);
    assert(!t.setDeadline("2026-02-30","10:00"));
    t.markCompleted(); assert(t.statusAt("2027-01-01 00:00") == TaskStatus::Completed);
    std::cout << "PASS date/time validation, derived overdue, completed status\n";
    PriorityQueue empty(0); assert(empty.isEmpty() && empty.isFull() && empty.extract()==0 && empty.peek()==0 && !empty.at(0) && !empty.enqueue(t));
    PriorityQueue q(2);
    Task a(1,"A","","Study",Priority::Low,"2026-12-01"), b(2,"B","","Study",Priority::Urgent,"2026-12-02"), c(3,"C","","Study",Priority::High,"2026-12-01");
    assert(!q.enqueue(t)); assert(q.enqueue(a) && q.enqueue(b) && !q.enqueue(c));
    assert(q.at(0)->taskId==2 && q.peek()==2 && q.size()==2 && q.extract()==2 && q.extract()==1 && q.extract()==0);
    assert(q.enqueue(c) && q.extract()==3);
    std::cout << "PASS heap capacity, underflow, peek, extraction, reuse\n";
    // Compare against independent STL sort in the test only.
    std::mt19937 random(42);
    for (int n=0;n<120;++n) {
        PriorityQueue h(n);
        std::vector<Task> expected;
        for(int i=1;i<=n;++i) {
            auto p=static_cast<Priority>(random()%4);
            auto day=1+random()%9;
            std::string date="2026-12-0"+std::to_string(day);
            expected.emplace_back(i,"Task","","Study",p,date,0,random()%2?"08:00":"18:00");
            assert(h.enqueue(expected.back()));
        }
        std::sort(expected.begin(),expected.end(),[](const Task& x,const Task& y){
            if(x.getPriority()!=y.getPriority())return x.getPriority()<y.getPriority();
            if(x.getDeadline()!=y.getDeadline())return x.getDeadline()<y.getDeadline();
            return x.getId()<y.getId();
        });
        for(const auto& task: expected) assert(h.extract()==task.getId());
        assert(h.isEmpty());
    }
    std::cout << "PASS 120 heap sizes against reference ordering (priority/date/time/ID)\n";
    AppState state; History history;
    assert(!state.processPriority());
    int first=state.createTask("First","","Study",Priority::Low,"2026-12-01");
    int second=state.createTask("Second","","Study",Priority::Urgent,"2026-12-02");
    int third=state.createTask("Third","","Study",Priority::Urgent,"2026-12-01");
    int fourth=state.createTask("Fourth","","Study",Priority::Urgent,"2026-12-01");
    assert((order(state)==std::vector<int>{third,fourth,second,first}));
    assert(history.perform(state,"Set deadline",[&]{return state.tasks.setDeadline(fourth,"2026-12-01","08:00");}));
    assert((order(state)==std::vector<int>{fourth,third,second,first}));
    assert(history.undo(state) && order(state).front()==third);
    assert(history.redo(state) && order(state).front()==fourth);
    assert(!history.perform(state,"Invalid deadline",[&]{return state.tasks.setDeadline(first,"2026-12-01","99:00");}));
    assert(history.perform(state,"Edit",[&]{return state.tasks.updateTask(first,"First","","Study",Priority::Urgent);}));
    assert((order(state)==std::vector<int>{fourth,first,third,second}));
    std::cout << "PASS actual task order, deadline editing, priority editing, undo/redo\n";
    assert(state.reminders.add(fourth,10,0,1000,state.tasks));
    assert(history.perform(state,"Process priority task",[&]{return state.processPriority();}));
    assert(state.tasks.find(fourth)->getStatus()==TaskStatus::Completed && !state.pending.contains(fourth) && !state.reminders.entries().contains(fourth));
    assert(state.pending.peek()==first);
    assert(history.undo(state) && state.pending.contains(fourth) && state.reminders.entries().contains(fourth) && order(state).front()==fourth);
    assert(history.redo(state) && !state.pending.contains(fourth));
    assert(state.deleteTask(second)); assert((order(state)==std::vector<int>{first,third}));
    assert(state.processNext()); assert((order(state)==std::vector<int>{third}));
    std::cout << "PASS priority completion, FIFO and reminders synchronization, deletion and undo/redo\n";
    assert(state.tasks.setDeadline(third,"2026-12-01","07:30"));
    assert(state.recurring.enable(third,state.tasks,"2026-12-01"));
    assert(state.generateRecurring("2026-12-02")==1);
    int generated=state.pending.size()==2?order(state).back():0;
    assert(generated>fourth && state.tasks.find(generated)->getDeadline()=="2026-12-02 07:30");
    assert(state.generateRecurring("2026-12-02")==0);
    std::cout << "PASS recurring occurrence inherits due time and enters heap once\n";
    std::cout << "All 6 priority test groups passed.\n";
}
