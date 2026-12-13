#include "CircularQueue.h"

bool CircularQueue::enqueue(const Reminder& reminder)
{
    if (isFull() || reminder.taskId <= 0 || reminder.dueAt < 0 ||
        reminder.repeatMinutes < 0) return false;
    items[rear] = reminder;
    rear = (rear + 1) % CAPACITY;
    ++count;
    return true;
}

bool CircularQueue::dequeue(Reminder& out)
{
    if (isEmpty()) return false;
    out = items[front];
    items[front] = Reminder{};
    front = (front + 1) % CAPACITY;
    --count;
    return true;
}

bool CircularQueue::peek(Reminder& out) const
{
    if (isEmpty()) return false;
    out = items[front];
    return true;
}

bool CircularQueue::contains(int id) const
{
    for (int i = 0; i < count; ++i)
        if (items[(front + i) % CAPACITY].taskId == id) return true;
    return false;
}

bool CircularQueue::remove(int id)
{
    if (!contains(id)) return false;
    const int originalCount = count;
    for (int i = 0; i < originalCount; ++i)
    {
        Reminder item;
        dequeue(item);
        if (item.taskId != id) enqueue(item);
    }
    return true;
}

void CircularQueue::forEach(const std::function<void(const Reminder&)>& visit) const
{
    for (int i = 0; i < count; ++i)
        visit(items[(front + i) % CAPACITY]);
}
