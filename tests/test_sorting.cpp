#include "SortingAlgorithms.h"
#include "History.h"
#include <algorithm>
#include <cassert>
#include <iostream>
#include <random>
#include <vector>
#include <tuple>
using S=SortingAlgorithms;
std::string lower(std::string s){for(char& c:s)if(c>='A'&&c<='Z')c+=32;return s;}
int main(){
    std::mt19937 rng(17);
    int runs=0;
    for(int n:{0,1,2,3,4,8,17,32,63,100,200}) {
        SinglyLinkedList list;
        for(int i=0;i<n;++i){
            const std::string names[]={"zeta","Alpha","alpha","Beta","delta"};
            auto date="2027-01-0"+std::to_string(i%9+1);
            assert(list.addTask(names[rng()%5],"desc","General",static_cast<Priority>(rng()%4),date,0,"12:00")>0);
        }
        if(n>3)assert(list.removeTask(2));
        std::vector<const Task*> original;list.forEach([&](const Task& t){original.push_back(&t);});
        for(int k=0;k<5;++k)for(bool desc:{false,true}) {
            auto expected=original;
            std::sort(expected.begin(),expected.end(),[&](const Task* a,const Task* b){
                int c=0;auto cmp=[&](const auto& x,const auto& y){return x<y?-1:y<x?1:0;};
                switch(k){case 0:c=cmp(a->getId(),b->getId());break;case 1:c=cmp(lower(a->getTitle()),lower(b->getTitle()));break;case 2:c=cmp(a->getPriority(),b->getPriority());break;case 3:c=cmp(a->getDeadline(),b->getDeadline());break;case 4:c=cmp(a->getCreationDate(),b->getCreationDate());break;}
                return c==0?a->getId()<b->getId():desc?c>0:c<0;
            });
            for(int m=0;m<5;++m){
                S view(list);std::size_t comp=0,writes=0,aux=0;
                auto replay=original; auto temp=original;
                auto stats=view.sort(static_cast<S::Method>(m),static_cast<S::Key>(k),desc,[&](const char* kind,std::size_t a,std::size_t b){
                    std::string event(kind);
                    if(event=="compare"){++comp;assert(list.find(static_cast<int>(a))&&list.find(static_cast<int>(b)));}
                    else if(event=="write"||event=="aux"){assert(a<original.size());auto p=list.find(static_cast<int>(b));assert(p);if(event=="write"){++writes;replay[a]=p;}else{++aux;temp[a]=p;}}
                    else{assert(event=="swap"&&a<original.size()&&b<original.size());}
                });
                assert(stats.comparisons==comp&&stats.writes==writes&&stats.auxiliaryWrites==aux);
                assert(view.size()==expected.size()&&view.at(view.size())==nullptr&&replay==expected);
                for(std::size_t j=0;j<expected.size();++j)assert(view.at(j)==expected[j]);
                ++runs;
            }
        }
        std::vector<const Task*> after;list.forEach([&](const Task& t){after.push_back(&t);});assert(after==original);
        for(auto p:original)assert(list.find(p->getId())==p&&list.tree().find(p->getId())==p);
    }
    std::cout<<runs<<" sort combinations matched reference order; trace replay, counters, pointer identity, empty and singleton cases verified.\n";
    SinglyLinkedList demo;
    for(auto p:{Priority::Low,Priority::Urgent,Priority::Medium,Priority::High})assert(demo.addTask("Task","desc","General",p)>0);
    S v(demo);auto st=v.sort(S::Method::Bubble,S::Key::Priority);
    assert(st.comparisons==6&&st.writes==8&&st.auxiliaryWrites==0);
    assert(v.at(0)->getId()==2&&v.at(1)->getId()==4&&v.at(2)->getId()==3&&v.at(3)->getId()==1);
    std::cout<<"Four-task Bubble Sort counters and ordering verified.\n";
}
