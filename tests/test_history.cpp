#include "History.h"
#include <cassert>
#include <iostream>
#include <stdexcept>

static int create(AppState& state, History& history, const std::string& title)
{
    int id = 0;
    bool ok = history.perform(state, "Create task", [&]
    {
        id = state.createTask(title, "notes", "Study", Priority::High, "2026-11-29");
        return id != 0;
    });
    assert(ok);
    return id;
}

int main()
{
    {
        Stack<int> a, b;
        assert(a.isEmpty() && !a.pop() && !a.top() && !a.transferTopTo(b));
        a.push(1); a.push(2); a.push(3);
        assert(*a.top() == 3 && a.size() == 3);
        assert(a.transferTopTo(b) && *b.top() == 3 && *a.top() == 2);
        assert(!a.transferTopTo(a));
        a.trimTo(1); assert(a.size() == 1 && *a.top() == 2);
        assert(a.pop() && a.isEmpty()); b.clear(); assert(b.isEmpty());
        std::cout << "PASS manual stack LIFO, transfer, trim, underflow\n";
    }
    AppState s; History h;
    assert(!h.undo(s) && !h.redo(s));
    int a = create(s,h,"Revision"), b = create(s,h,"Quiz"), c = create(s,h,"Lab");
    assert(a==1 && b==2 && c==3 && h.undoCount()==3);
    assert(h.undo(s) && !s.tasks.find(c) && s.navigation.size()==2);
    assert(h.redo(s) && s.tasks.find(c) && s.navigation.size()==3);
    std::cout << "PASS creation undo and redo, original IDs, navigation\n";
    const std::string created = s.tasks.find(b)->getCreationDate();
    assert(h.perform(s,"Edit",[&]{return s.tasks.updateTask(b,"New quiz","new","University",Priority::Urgent);}));
    assert(h.undo(s) && s.tasks.find(b)->getTitle()=="Quiz");
    assert(h.redo(s) && s.tasks.find(b)->getTitle()=="New quiz" && s.tasks.find(b)->getPriority()==Priority::Urgent);
    assert(s.tasks.find(b)->getCreationDate()==created);
    assert(h.perform(s,"Complete",[&]{return s.completeTask(b);}));
    assert(h.undo(s) && s.tasks.find(b)->getStatus()==TaskStatus::Pending);
    assert(h.redo(s) && s.tasks.find(b)->getStatus()==TaskStatus::Completed);
    std::cout << "PASS edit and completion undo/redo, preserved metadata\n";
    assert(h.perform(s,"Enable",[&]{return s.recurring.enable(b,s.tasks,"2026-11-29");}));
    assert(h.perform(s,"Pause",[&]{return s.recurring.setPaused(b,true);}));
    assert(s.navigation.select(b));
    assert(h.perform(s,"Delete",[&]{return s.deleteTask(b);}));
    assert(!s.tasks.find(b) && !s.recurring.contains(b) && s.navigation.currentId()==c);
    assert(h.undo(s) && s.tasks.find(b) && s.navigation.currentId()==b && s.recurring.contains(b));
    assert(s.tasks.find(b)->getStatus()==TaskStatus::Completed);
    assert(s.tasks.find(b)->getCreationDate()==created);
    s.recurring.forEach([&](const CircularLinkedList::Schedule& r){assert(r.paused && r.lastGeneratedDate=="2026-11-29");});
    assert(s.navigation.movePrevious() && s.navigation.currentId()==a);
    assert(s.navigation.moveNext() && s.navigation.currentId()==b);
    int position=0;
    s.tasks.forEach([&](const Task& t){assert(t.getId()==++position);});
    assert(position==3);
    assert(h.redo(s) && !s.tasks.find(b) && !s.recurring.contains(b) && s.navigation.size()==2);
    std::cout << "PASS deletion restores order, current selection, recurring schedule and completed state\n";
    assert(h.undo(s));
    assert(!h.perform(s,"Invalid",[&]{return s.tasks.removeTask(999);}));
    assert(h.redoCount()==1);
    int d=create(s,h,"New branch"); assert(d==4 && h.redoCount()==0 && !h.redo(s));
    assert(h.undo(s) && !s.tasks.find(d));
    int e=create(s,h,"Another branch"); assert(e==5 && !h.redo(s));
    std::cout << "PASS redo invalidation, rejected action preserves redo, IDs not reused\n";
    assert(h.perform(s,"Add category",[&]{return s.categories.addCategory("Research");}));
    assert(h.undo(s) && s.categories.findCategory("Research")==-1);
    assert(h.redo(s) && s.categories.findCategory("Research")>=0);
    assert(h.perform(s,"Resume",[&]{return s.recurring.setPaused(b,false);}));
    assert(h.undo(s));
    s.recurring.forEach([](const CircularLinkedList::Schedule& r){assert(r.paused);});
    assert(h.redo(s));
    s.recurring.forEach([](const CircularLinkedList::Schedule& r){assert(!r.paused);});
    std::cout << "PASS category and recurrence history\n";
    auto before=h.undoCount();
    try { h.perform(s,"Throw",[&]() -> bool { s.tasks.removeTask(a); throw std::runtime_error("test"); }); assert(false); }
    catch(const std::runtime_error&) {}
    assert(s.tasks.find(a) && h.undoCount()==before);
    std::cout << "PASS snapshot rollback on exception\n";
    {
        AppState many; History cap;
        for(int i=0;i<55;++i) create(many,cap,"Task");
        assert(cap.undoCount()==50);
        for(int i=0;i<50;++i) assert(cap.undo(many));
        assert(!cap.undo(many) && many.tasks.size()==5 && cap.redoCount()==50);
        for(int i=0;i<50;++i) assert(cap.redo(many));
        assert(many.tasks.size()==55 && !cap.redo(many));
        cap.clear(); assert(!cap.undo(many) && !cap.redo(many));
    }
    std::cout << "PASS 50-entry history limit and cleanup\n";
    assert(s.generateRecurring("2026-11-30")==1);
    h.clear(); // scheduler history boundary
    assert(!h.undo(s) && !h.redo(s));
    assert(s.generateRecurring("2026-11-30")==0);
    std::cout << "PASS daily generation and history boundary behavior\n";
    std::cout << "All 9 history test groups passed.\n";
}
