#include "History.h"
#include <cassert>
#include <iostream>
#include <memory>
#include <vector>
#include <random>
void verify(const SinglyLinkedList& tasks) {
 const auto& hash=tasks.hashTable(); assert(hash.size()==static_cast<std::size_t>(tasks.size())); std::size_t entries=0;
 for(std::size_t i=0;i<hash.bucketCount();++i) hash.forEachBucket(i,[&](int id){assert(hash.bucketIndex(id)==i);assert(hash.find(id)==tasks.findLinear(id));++entries;});
 assert(entries==hash.size()); tasks.forEach([&](const Task& t){assert(hash.find(t.getId())==&t);assert(tasks.tree().find(t.getId())==&t);assert(tasks.find(t.getId())==&t);});
}
int main(){
 Task a(1,"A","","General",Priority::High),b(8,"B","","General",Priority::High),c(15,"C","","General",Priority::High);
 HashTable hash; std::size_t comparisons=99;
 assert(hash.isEmpty()&&!hash.find(1,&comparisons)&&comparisons==0&&!hash.remove(1)); assert(!hash.find(0)&&!hash.remove(-1));
 assert(hash.insert(a)&&hash.insert(b)&&hash.insert(c)&&!hash.insert(a)); assert(hash.collisions()==2&&hash.bucketIndex(15)==1);
 assert(hash.find(1,&comparisons)==&a&&comparisons==3); assert(hash.find(15,&comparisons)==&c&&comparisons==1); assert(!hash.find(22,&comparisons)&&comparisons==3);
 assert(hash.remove(8)&&hash.find(1)==&a&&hash.find(15)==&c); assert(hash.remove(15)&&hash.remove(1)&&hash.isEmpty());
 std::cout<<"PASS: empty, invalid lookup, collisions, duplicate rejection, chain deletion and comparisons\n";
 std::vector<std::unique_ptr<Task>> records;
 for(int i=1;i<=500;++i){records.push_back(std::make_unique<Task>(i*7,"Task","","General",Priority::Medium));assert(hash.insert(*records.back()));}
 assert(hash.bucketCount()>7&&hash.loadFactor()<=1.5);
 for(auto& t:records) assert(hash.find(t->getId())==t.get());
 for(int i=0;i<500;i+=2) assert(hash.remove(records[i]->getId()));
 for(int i=0;i<500;++i) assert(hash.find(records[i]->getId())==(i%2?records[i].get():nullptr));
 hash.clear();assert(hash.isEmpty()&&hash.collisions()==0); std::cout<<"PASS: 500 entries, automatic rehash, deletion and clear\n";
 SinglyLinkedList list; for(int i=0;i<80;++i) assert(list.addTask("Task","","General",Priority::Low)==i+1);verify(list);
 assert(list.updateTask(8,"Updated","","General",Priority::High));assert(list.find(8)->getTitle()=="Updated");
 SinglyLinkedList copy(list);verify(copy);assert(copy.find(8)!=list.find(8));assert(copy.removeTask(8));verify(copy);assert(list.find(8));list.swap(copy);verify(list);verify(copy);assert(!list.find(8)&&copy.find(8));
 std::mt19937 rng(42);for(int i=0;i<200;++i){int id=1+rng()%80;bool exists=list.findLinear(id)!=nullptr;assert(list.removeTask(id)==exists);verify(list);}
 std::cout<<"PASS: linked list index sync, deep copy, swap, 200 deletion attempts\n";
 AppState state;History history;
 assert(history.perform(state,"Create",[&]{return state.createTask("A","","General",Priority::High)>0;}));
 assert(history.perform(state,"Create",[&]{return state.createTask("B","","General",Priority::High)>0;}));
 assert(state.addDependency(2,1)==Graph::Result::Added);
 assert(history.perform(state,"Delete",[&]{return state.deleteTask(1);}));verify(state.tasks);
 assert(history.undo(state));verify(state.tasks);assert(state.tasks.find(1)&&state.dependencies.edgeCount()==1);
 assert(history.redo(state));verify(state.tasks);assert(!state.tasks.find(1));assert(history.undo(state));verify(state.tasks);
 assert(state.recurring.enable(1,state.tasks,"2026-01-01"));assert(state.generateRecurring("2026-01-02")==1);verify(state.tasks);
 assert(state.tasks.find(3)->getRecurringSourceId()==1&&state.dependencies.contains(3));
 std::cout<<"PASS: undo/redo, dependency restoration, recurring task indexing\nAll 4 hash test groups passed.\n";
}
