#include "PriorityQueue.h"
#include <utility>

PriorityQueue::PriorityQueue(std::size_t limit)
    : heap(limit ? std::make_unique<PriorityEntry[]>(limit) : nullptr),
      capacity(limit) {}

PriorityQueue::PriorityQueue(PriorityQueue&& other) noexcept
    : heap(std::move(other.heap)), capacity(other.capacity), count(other.count)
{
    other.capacity = other.count = 0;
}

bool PriorityQueue::higher(const PriorityEntry& a, const PriorityEntry& b)
{
    if (a.priority != b.priority)
        return static_cast<int>(a.priority) < static_cast<int>(b.priority);
    if (a.deadline != b.deadline)
        return a.deadline < b.deadline;
    return a.taskId < b.taskId;
}

void PriorityQueue::siftUp(std::size_t i)
{
    while (i > 0)
    {
        std::size_t parent = (i - 1) / 2;
        if (!higher(heap[i], heap[parent])) break;
        std::swap(heap[i], heap[parent]);
        i = parent;
    }
}

void PriorityQueue::siftDown(std::size_t i)
{
    while (i < count / 2)
    {
        std::size_t best = 2 * i + 1;
        std::size_t right = best + 1;
        if (right < count && higher(heap[right], heap[best])) best = right;
        if (!higher(heap[best], heap[i])) break;
        std::swap(heap[i], heap[best]);
        i = best;
    }
}

bool PriorityQueue::enqueue(const Task& task)
{
    if (isFull() || task.getId() <= 0 || task.getStatus() != TaskStatus::Pending)
        return false;
    // Caller supplies distinct task IDs from the authoritative list.
    heap[count] = {task.getId(), task.getPriority(), task.getDeadline()};
    ++count;
    siftUp(count - 1);
    return true;
}

int PriorityQueue::peek() const
{
    return isEmpty() ? 0 : heap[0].taskId;
}

int PriorityQueue::extract()
{
    if (isEmpty()) return 0;
    int id = heap[0].taskId;
    --count;
    if (count > 0)
    {
        heap[0] = std::move(heap[count]);
        siftDown(0);
    }
    heap[count] = PriorityEntry{};
    return id;
}

const PriorityEntry* PriorityQueue::at(std::size_t i) const
{
    return i < count ? &heap[i] : nullptr;
}
