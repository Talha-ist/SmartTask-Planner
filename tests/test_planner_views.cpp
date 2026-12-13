#include "PlannerViews.h"
#include "FileManager.h"
#include <cassert>
#include <filesystem>
#include <iostream>
#include <stdexcept>

int main(int argc, char** argv) {
    using R = AppState::StatusResult;
    using S = TaskStatus;
    AppState state;
    History h;
    int a=state.createTask("Research","","University",Priority::High,"2026-12-10");
    int b=state.createTask("Submit","","University",Priority::Urgent,"2026-12-12");
    int c=state.createTask("Old","","General",Priority::Low,"2026-11-30");
    assert(state.addDependency(b,a)==Graph::Result::Added);
    assert(state.changeStatus(b,S::InProgress)==R::Blocked);
    assert(state.changeStatus(b,S::Completed)==R::Blocked);
    assert(state.changeStatus(a,S::Overdue)==R::Invalid);
    assert(state.changeStatus(999,S::Pending)==R::Missing);
    assert(state.changeStatus(a,S::Pending)==R::Unchanged);
    assert(state.reminders.add(a,5,0,100,state.tasks));
    assert(h.perform(state,"start",[&]{return state.changeStatus(a,S::InProgress)==R::Changed;}));
    assert(!state.pending.contains(a)&&state.pending.peek()==b&&state.buildPriorityQueue().size()==2);
    assert(state.reminders.entries().contains(a));
    assert(h.undo(state)&&state.pending.peek()==a&&state.tasks.find(a)->getStatus()==S::Pending);
    assert(h.redo(state)&&state.tasks.find(a)->getStatus()==S::InProgress);
    assert(h.perform(state,"complete",[&]{return state.changeStatus(a,S::Completed)==R::Changed;}));
    assert(state.tasks.find(a)->getCompletionDate()==currentLocalDate()&&!state.reminders.entries().contains(a));
    assert(h.undo(state)&&state.tasks.find(a)->getCompletionDate().empty()&&state.reminders.entries().contains(a));
    assert(h.redo(state)&&state.tasks.find(a)->getCompletionDate()==currentLocalDate());
    assert(state.changeStatus(b,S::Completed)==R::Changed);
    assert(state.changeStatus(a,S::Pending)==R::CompletedDependent);
    assert(state.changeStatus(b,S::Pending)==R::Changed);
    assert(state.changeStatus(a,S::Pending)==R::Changed);
    assert(state.pending.peek()==c&&state.pending.size()==3&&state.tasks.find(a)->getCompletionDate().empty());
    assert(!state.reminders.entries().contains(a));
    std::cout<<"PASS status transitions, dependency restrictions, FIFO, heap, reminders, undo/redo and completion dates\n";
    assert(state.changeStatus(a,S::Completed)==R::Changed);
    assert(state.changeStatus(b,S::InProgress)==R::Changed);
    const std::string now="2026-12-12 12:00";
    const auto d=PlannerViews::summarize(state,now);
    assert(d.total==3&&d.completed==1&&d.inProgress==1&&d.overdue==1&&d.pending==0&&d.dueToday==1&&d.blocked==0);
    assert(d.completionPercent()>33&&d.completionPercent()<34);
    AppState empty;assert(PlannerViews::summarize(empty,now).completionPercent()==0);
    assert(PlannerViews::summarize(state,"2026-12-13 00:00").overdue==2);
    std::cout<<"PASS dashboard exclusive status counts and empty state\n";
    PlannerViews::Filter f; f.category="University"; f.useStatus=true;f.status=S::InProgress;
    assert(PlannerViews::filter(state.tasks,f,now,[&](const Task& t){assert(t.getId()==b);})==1);
    f.usePriority=true;f.priority=Priority::Low;assert(PlannerViews::filter(state.tasks,f,now,{})==0);
    f={};f.fromDate="2026-12-10";f.toDate="2026-12-12";assert(PlannerViews::filter(state.tasks,f,now,{})==2);
    f.fromDate="2026-02-30";try{PlannerViews::filter(state.tasks,f,now,{});assert(false);}catch(const std::invalid_argument&){}
    std::cout<<"PASS combined filters, inclusive date range and invalid dates\n";
    auto m=PlannerViews::calendar(state.tasks,2026,12);
    assert(m.days==31&&m.firstWeekday==2&&m.due[9]==1&&m.unfinished[9]==0&&m.due[11]==1&&m.unfinished[11]==1);
    assert(PlannerViews::calendar(state.tasks,2024,2).days==29);
    assert(PlannerViews::calendar(state.tasks,1900,2).days==28);
    assert(PlannerViews::calendar(state.tasks,2000,2).days==29);
    assert(PlannerViews::calendar(state.tasks,1,1).firstWeekday==1);
    try{PlannerViews::calendar(state.tasks,2026,13);assert(false);}catch(const std::invalid_argument&){}
    std::cout<<"PASS monthly calendar, day counts, leap years and invalid months\n";
    assert(argc==3);auto path=std::filesystem::path(argv[1])/"views.json";std::filesystem::create_directories(path.parent_path());
    std::string err;assert(FileManager::save(path,state,err));AppState restored;
    assert(FileManager::load(path,restored,err)==FileManager::LoadResult::Loaded);
    assert(restored.tasks.find(a)->getCompletionDate()==currentLocalDate()&&restored.tasks.find(b)->getStatus()==S::InProgress);
    assert(restored.pending.size()==1&&restored.pending.peek()==c);
    assert(FileManager::load(argv[2],restored,err)==FileManager::LoadResult::Loaded);
    assert(restored.tasks.find(2)->getStatus()==S::Completed&&restored.tasks.find(2)->getCompletionDate().empty());
    assert(FileManager::save(path,restored,err));assert(FileManager::load(path,restored,err)==FileManager::LoadResult::Loaded);
    assert(restored.tasks.find(2)->getCompletionDate().empty());
    std::cout<<"PASS version 2 round-trip, version 1 migration and unknown legacy completion date\n";
}
