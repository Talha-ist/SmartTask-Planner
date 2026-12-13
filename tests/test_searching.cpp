#include "SearchingAlgorithms.h"
#include <cassert>
#include <iostream>
#include <vector> // reference test data only
int main() {
 SinglyLinkedList tasks; std::size_t count=99;
 { SearchingAlgorithms s(tasks); assert(s.size()==0 && !s.binarySearch(1,&count) && count==0); }
 std::cout<<"PASS empty view\n";
 for(int i=1;i<=8;++i) assert(tasks.addTask(i==1?"DSA Assignment":i==2?"dsa Lab":i==3?" DSA Assignment ":"Task "+std::to_string(i),"","General",Priority::High)==i);
 { SearchingAlgorithms s(tasks); std::vector<int> path;
 assert(s.binarySearch(7,&count,[&](auto low,auto high,auto mid,int id){assert(low<=mid && mid<high);path.push_back(id);})==tasks.find(7));
 assert(count==2 && (path==std::vector<int>{5,7}));
 for(int id=-2;id<=12;++id) {auto a=tasks.findLinear(id),b=s.binarySearch(id),c=tasks.tree().find(id),d=tasks.hashTable().find(id);assert(a==b&&b==c&&c==d);}
 path.clear(); tasks.findLinear(8,&count,[&](int id){path.push_back(id);}); assert(count==8&&path.size()==8&&path.front()==1&&path.back()==8);
 path.clear(); tasks.tree().find(8,&count,[&](int id){path.push_back(id);}); assert(count==8&&path.size()==8&&path.back()==8);
 path.clear(); tasks.hashTable().find(1,&count,[&](int id){path.push_back(id);}); assert(count==2&&(path==std::vector<int>{8,1})); }
 std::cout<<"PASS four-way equality and exact traces\n";
 std::vector<int> matches; auto visit=[&](const Task& t){matches.push_back(t.getId());}; using Mode=SearchingAlgorithms::TitleMode;
 assert(SearchingAlgorithms::searchTitle(tasks,"  dSa  ",Mode::Partial,visit,&count)==3);assert(count==8&&(matches==std::vector<int>{1,2,3}));matches.clear();
 assert(SearchingAlgorithms::searchTitle(tasks,"DSA ASSIGNMENT",Mode::Exact,visit)==2);assert((matches==std::vector<int>{1,3}));
 assert(SearchingAlgorithms::searchTitle(tasks," \t\n",Mode::Partial,{},&count)==0&&count==0);assert(SearchingAlgorithms::searchTitle(tasks,"absent",Mode::Partial,{})==0);
 std::cout<<"PASS title exact/partial/case/whitespace/missing\n";
 assert(tasks.removeTask(4));assert(tasks.removeTask(1));
 {SearchingAlgorithms s(tasks);assert(!s.binarySearch(4)&&s.binarySearch(8));}
 SinglyLinkedList copied(tasks);{SearchingAlgorithms s(copied);assert(s.binarySearch(8)==copied.find(8)&&s.binarySearch(8)!=tasks.find(8));}
 std::cout<<"PASS gaps and copied repository\n";
 SinglyLinkedList many;for(int i=1;i<=513;++i)assert(many.addTask("Task","","General",Priority::Low)==i);for(int i=3;i<=513;i+=3)assert(many.removeTask(i));
 {SearchingAlgorithms s(many);for(int id=0;id<=515;++id){assert(s.binarySearch(id,&count)==many.find(id));assert(count<=9);}}
 std::cout<<"PASS 516 queries with gaps and logarithmic comparison bound\n";
}
