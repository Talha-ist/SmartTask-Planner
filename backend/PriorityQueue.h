#pragma once
#include "Task.h"
#include <memory>
#include <cstddef>
#include <string>

// A task ID plus its ordering keys, not an independent Task record.
struct PriorityEntry
{
    int taskId = 0;
    Priority priority = Priority::Medium;
    std::string deadline;
};

class PriorityQueue
{
private:
    std::unique_ptr<PriorityEntry[]> heap;
    std::size_t capacity;
    std::size_t count = 0;
    static bool higher(const PriorityEntry& a, const PriorityEntry& b);
    void siftUp(std::size_t i);
    void siftDown(std::size_t i);
public:
    explicit PriorityQueue(std::size_t limit);
    PriorityQueue(const PriorityQueue&) = delete;
    PriorityQueue& operator=(const PriorityQueue&) = delete;
    PriorityQueue(PriorityQueue&& other) noexcept;
    PriorityQueue& operator=(PriorityQueue&&) = delete;
    bool isEmpty() const { return count == 0; }
    bool isFull() const { return count == capacity; }
    std::size_t size() const { return count; }
    bool enqueue(const Task& task);
    int peek() const;
    int extract();
    // Read actual heap array for the future DSA Lab.
    const PriorityEntry* at(std::size_t i) const;
};
