#pragma once
#include <functional>
#include <cstddef>
#include <cstdint>

struct Reminder
{
    int taskId = 0;
    std::int64_t dueAt = 0; // Unix seconds
    int repeatMinutes = 0; // zero = one-time
};

class CircularQueue
{
public:
    static constexpr int CAPACITY = 64;
private:
    Reminder items[CAPACITY]{};
    int front = 0;
    int rear = 0; // next insertion position
    int count = 0;
public:
    bool isEmpty() const { return count == 0; }
    bool isFull() const { return count == CAPACITY; }
    int size() const { return count; }
    int frontIndex() const { return front; }
    int rearIndex() const { return rear; }
    bool enqueue(const Reminder& reminder);
    bool dequeue(Reminder& out);
    bool peek(Reminder& out) const;
    bool contains(int id) const;
    bool remove(int id);
    void forEach(const std::function<void(const Reminder&)>& visit) const;
};
