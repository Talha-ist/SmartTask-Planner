#pragma once
#include "SinglyLinkedList.h"
#include <memory>
#include <functional>
#include <cstddef>
class SortingAlgorithms {
public:
    enum class Method { Bubble, Selection, Insertion, Merge, Quick };
    enum class Key { Id, Title, Priority, Deadline, CreationDate };
    struct Stats { std::size_t comparisons=0, writes=0, auxiliaryWrites=0; };
    // compare: IDs; swap: indices; write/aux: index and ID.
    using Trace = std::function<void(const char*,std::size_t,std::size_t)>;
    explicit SortingAlgorithms(const SinglyLinkedList& tasks);
    Stats sort(Method method, Key key, bool descending=false, const Trace& trace={});
    std::size_t size() const { return count; }
    const Task* at(std::size_t i) const { return i<count ? items[i] : nullptr; }
    static const char* name(Method method);
private:
    using Ptr=const Task*;
    std::size_t count;
    std::unique_ptr<Ptr[]> items;
    Stats stats;
    Key key=Key::Id;
    bool descending=false;
    const Trace* trace=nullptr;
    bool before(Ptr a,Ptr b);
    void emit(const char* event,std::size_t a,std::size_t b) const;
    void write(std::size_t i,Ptr value);
    void exchange(std::size_t i,std::size_t j);
    void bubble();
    void selection();
    void insertion();
    void mergeSort(std::size_t lo,std::size_t hi,Ptr* temp);
    void quickSort(std::size_t lo,std::size_t hi);
};
