#include "SortingAlgorithms.h"
#include <stdexcept>
namespace {
template<class T> int compare(const T& a,const T& b) { return a<b?-1:b<a?1:0; }
std::string folded(std::string s) {
    for(char& c:s) if(c>='A'&&c<='Z') c=static_cast<char>(c-'A'+'a');
    return s;
}
}
SortingAlgorithms::SortingAlgorithms(const SinglyLinkedList& tasks)
    :count(static_cast<std::size_t>(tasks.size())),items(std::make_unique<Ptr[]>(count)) {
    std::size_t i=0;
    tasks.forEach([&](const Task& task){
        if(i>=count) throw std::logic_error("Task count mismatch");
        items[i++]=&task;
    });
    if(i!=count) throw std::logic_error("Task count mismatch");
}
const char* SortingAlgorithms::name(Method m) {
    switch(m) {
    case Method::Bubble:return "Bubble Sort";
    case Method::Selection:return "Selection Sort";
    case Method::Insertion:return "Insertion Sort";
    case Method::Merge:return "Merge Sort";
    case Method::Quick:return "Quick Sort";
    }
    return "Unknown";
}
void SortingAlgorithms::emit(const char* event,std::size_t a,std::size_t b) const {
    if(trace&&*trace) (*trace)(event,a,b);
}
bool SortingAlgorithms::before(Ptr a,Ptr b) {
    ++stats.comparisons;
    emit("compare",a->getId(),b->getId());
    int cmp=0;
    switch(key) {
    case Key::Id:cmp=compare(a->getId(),b->getId());break;
    case Key::Title:cmp=compare(folded(a->getTitle()),folded(b->getTitle()));break;
    case Key::Priority:cmp=compare(a->getPriority(),b->getPriority());break;
    case Key::Deadline:cmp=compare(a->getDeadline(),b->getDeadline());break;
    case Key::CreationDate:cmp=compare(a->getCreationDate(),b->getCreationDate());break;
    }
    // Smaller ID wins ties, independent of direction.
    if(cmp==0) return a->getId()<b->getId();
    return descending?cmp>0:cmp<0;
}
void SortingAlgorithms::write(std::size_t i,Ptr value) {
    items[i]=value; ++stats.writes; emit("write",i,value->getId());
}
void SortingAlgorithms::exchange(std::size_t i,std::size_t j) {
    if(i==j)return;
    Ptr value=items[i]; emit("swap",i,j); write(i,items[j]); write(j,value);
}
void SortingAlgorithms::bubble() {
    for(std::size_t end=count;end>1;--end) {
        bool changed=false;
        for(std::size_t i=1;i<end;++i)
            if(before(items[i],items[i-1])) {exchange(i,i-1);changed=true;}
        if(!changed)break;
    }
}
void SortingAlgorithms::selection() {
    for(std::size_t i=0;i<count;++i) {
        std::size_t best=i;
        for(std::size_t j=i+1;j<count;++j)if(before(items[j],items[best]))best=j;
        exchange(i,best);
    }
}
void SortingAlgorithms::insertion() {
    for(std::size_t i=1;i<count;++i) {
        Ptr value=items[i];std::size_t j=i;
        while(j&&before(value,items[j-1])) {write(j,items[j-1]);--j;}
        if(j!=i)write(j,value);
    }
}
void SortingAlgorithms::mergeSort(std::size_t lo,std::size_t hi,Ptr* temp) {
    if(hi-lo<2)return;
    const auto mid=lo+(hi-lo)/2;
    mergeSort(lo,mid,temp);mergeSort(mid,hi,temp);
    std::size_t i=lo,j=mid;
    for(std::size_t k=lo;k<hi;++k) {
        temp[k]=i<mid&&(j==hi||!before(items[j],items[i]))?items[i++]:items[j++];
        ++stats.auxiliaryWrites;emit("aux",k,temp[k]->getId());
    }
    for(std::size_t k=lo;k<hi;++k)write(k,temp[k]);
}
void SortingAlgorithms::quickSort(std::size_t lo,std::size_t hi) {
    // Recurse on smaller partition to bound stack usage.
    while(hi-lo>1) {
        exchange(lo+(hi-lo)/2,hi-1);
        Ptr pivot=items[hi-1];std::size_t p=lo;
        for(std::size_t j=lo;j<hi-1;++j)
            if(before(items[j],pivot)){exchange(p,j);++p;}
        exchange(p,hi-1);
        if(p-lo<hi-(p+1)){quickSort(lo,p);lo=p+1;}
        else{quickSort(p+1,hi);hi=p;}
    }
}
SortingAlgorithms::Stats SortingAlgorithms::sort(Method method,Key field,bool reverse,const Trace& callback) {
    stats={};key=field;descending=reverse;trace=&callback;
    try {
        switch(method) {
        case Method::Bubble:bubble();break;
        case Method::Selection:selection();break;
        case Method::Insertion:insertion();break;
        case Method::Merge:{auto temp=std::make_unique<Ptr[]>(count);mergeSort(0,count,temp.get());break;}
        case Method::Quick:quickSort(0,count);break;
        default:throw std::invalid_argument("Unknown sorting method");
        }
    }catch(...){trace=nullptr;throw;}
    trace=nullptr;return stats;
}
