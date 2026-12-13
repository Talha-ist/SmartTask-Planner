#include "FileManager.h"
#include <cassert>
#include <iostream>
#include <fstream>
#include <filesystem>
#include <sstream>
namespace fs = std::filesystem;
static std::string read(const fs::path& p){std::ifstream in(p,std::ios::binary);std::ostringstream out;out<<in.rdbuf();return out.str();}
static void write(const fs::path& p,const std::string& text){std::ofstream out(p,std::ios::binary);out<<text;assert(out);}
int main(int argc,char** argv){
    assert(argc==2);const fs::path dir=argv[1], path=dir/"save.json";fs::create_directories(dir);fs::remove(path);
    std::string err; AppState s;
    assert(FileManager::load(path,s,err)==FileManager::LoadResult::Missing);
    assert(FileManager::save(path,s,err));AppState empty;assert(FileManager::load(path,empty,err)==FileManager::LoadResult::Loaded&&empty.tasks.isEmpty());
    std::cout<<"PASS missing file and empty state\n";
    assert(s.categories.removeCategory(3));assert(s.categories.addCategory("Lab"));
    int a=s.createTask("A \"quoted\" \\ title", "line1\nline2\t\xF0\x9F\x93\x9A", "Lab",Priority::High,"2026-12-10");
    int b=s.createTask("B", "notes", "General",Priority::Urgent);
    int c=s.createTask("C", "", "Lab",Priority::Low);
    int d=s.createTask("D", "", "Lab",Priority::Medium);
    assert(a==1&&b==2&&c==3&&d==4);
    assert(s.completeTask(b));assert(s.deleteTask(c));assert(s.addDependency(d,a)==Graph::Result::Added);
    assert(s.tasks.setDeadline(a,"2026-12-10","08:30"));
    assert(s.recurring.enable(a,s.tasks,"2026-11-30"));assert(s.recurring.setPaused(a,true));
    assert(s.reminders.restore({d,2000000123,15},s.tasks));assert(s.navigation.select(d));
    History h;assert(h.perform(s,"create",[&]{return s.createTask("E","","General",Priority::High)!=0;}));assert(h.undo(s));assert(s.tasks.nextTaskId()==6);
    assert(FileManager::save(path,s,err));auto good=read(path);AppState out;assert(FileManager::load(path,out,err)==FileManager::LoadResult::Loaded);
    assert(out.tasks.size()==3&&out.tasks.nextTaskId()==6&&out.navigation.currentId()==d);
    auto t=out.tasks.find(a);assert(t&&t->getTitle()==s.tasks.find(a)->getTitle()&&t->getDescription()==s.tasks.find(a)->getDescription()&&t->getCreationDate()==s.tasks.find(a)->getCreationDate()&&t->getDeadline()=="2026-12-10 08:30");
    assert(t==out.tasks.tree().find(a)&&t==out.tasks.findLinear(a)&&t!=s.tasks.find(a));
    assert(out.tasks.find(b)->getStatus()==TaskStatus::Completed&&!out.tasks.find(c));
    assert(out.categories.findCategory("Work")==-1&&out.categories.findCategory("Lab")>=0);
    assert(out.pending.size()==2&&out.pending.peek()==a&&out.pending.contains(d));assert(!out.canComplete(d));
    int rules=0;out.recurring.forEach([&](const CircularLinkedList::Schedule& r){assert(r.taskId==a&&r.paused&&r.lastGeneratedDate=="2026-11-30");++rules;});assert(rules==1);
    Reminder rem;assert(out.reminders.entries().peek(rem)&&rem.taskId==d&&rem.dueAt==2000000123&&rem.repeatMinutes==15);
    assert(out.createTask("next","","General",Priority::Low)==6);
    std::cout<<"PASS round-trip fields, escaped/UTF-8 text, gaps, counter, queue, graph, reminder, recurring schedule and independent indexes\n";
    // A deleted recurrence source may be referenced by a historical occurrence.
    AppState recurring;int source=recurring.createTask("daily","","General",Priority::Low);
    assert(recurring.recurring.enable(source,recurring.tasks,"2026-11-29"));assert(recurring.generateRecurring("2026-11-30")==1);assert(recurring.deleteTask(source));
    assert(FileManager::save(path,recurring,err));assert(FileManager::load(path,out,err)==FileManager::LoadResult::Loaded);assert(out.tasks.find(2)->getRecurringSourceId()==1&&!out.tasks.find(1));
    std::cout<<"PASS historical occurrence with deleted source\n";
    auto reject=[&](const std::string& data){write(path,data);assert(FileManager::load(path,out,err)==FileManager::LoadResult::Failed);assert(!err.empty()&&out.tasks.size()==1&&out.tasks.find(2));assert(read(path)==data);};
    reject(good.substr(0,good.size()/2));reject(good+"garbage");
    auto changed=[&](const std::string& from,const std::string& to){auto data=good;auto i=data.find(from);assert(i!=std::string::npos);data.replace(i,from.size(),to);reject(data);};
    changed("\"version\": 2","\"version\": 99");changed("\"nextId\": 6","\"nextId\": 2");changed("\"pending\": [1, 4]","\"pending\": [1, 1]");changed("\"pending\": [1, 4]","\"pending\": [1]");changed("\"dependent\": 4}","\"dependent\": 4}, {\"prerequisite\": 4, \"dependent\": 1}");changed("\"dueTime\": \"08:30\"","\"dueTime\": \"25:30\"");
    std::cout<<"PASS 8 malformed or inconsistent files rejected without mutating state or file\n";
    write(path,good);assert(!FileManager::save(dir/"missing"/"save.json",s,err));assert(read(path)==good);
    AppState invalid;invalid.createTask(std::string("bad\xff"),"","General",Priority::Low);assert(!FileManager::save(path,invalid,err));assert(read(path)==good);
    std::cout<<"PASS save errors preserve existing file\n";
    assert(FileManager::save(path,s,err));assert(!fs::exists(path.string()+".tmp"));std::cout<<"PASS repeated replacement and temporary file cleanup\n";
}
