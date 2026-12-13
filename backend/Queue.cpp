#include "Queue.h"
#include <utility>

Queue::~Queue() { clear(); }

bool Queue::isEmpty() const { return front == nullptr; }
bool Queue::isFull() const { return count == capacity; }
std::size_t Queue::size() const { return count; }

bool Queue::enqueue(int id)
{
    if (id <= 0 || isFull()) return false;
    Node* node = new Node(id);
    if (rear)
        rear->next = node;
    else
        front = node;
    rear = node;
    ++count;
    return true;
}

bool Queue::dequeue()
{
    if (!front) return false;
    Node* old = front;
    front = front->next;
    if (!front) rear = nullptr;
    delete old;
    --count;
    return true;
}

int Queue::peek() const { return front ? front->taskId : 0; }

bool Queue::remove(int id)
{
    Node* previous = nullptr;
    Node* current = front;
    while (current && current->taskId != id)
    {
        previous = current;
        current = current->next;
    }
    if (!current) return false;
    if (!previous) return dequeue();
    previous->next = current->next;
    if (current == rear) rear = previous;
    delete current;
    --count;
    return true;
}

bool Queue::contains(int id) const
{
    for (const Node* node = front; node; node = node->next)
        if (node->taskId == id) return true;
    return false;
}

void Queue::forEach(const std::function<void(int)>& visitor) const
{
    for (const Node* node = front; node; node = node->next)
        visitor(node->taskId);
}

void Queue::clear() noexcept
{
    while (dequeue()) {}
}

Queue::Queue(const Queue& other) : capacity(other.capacity)
{
    Queue copy(other.capacity);
    other.forEach([&](int id) { copy.enqueue(id); });
    swap(copy);
}

void Queue::swap(Queue& other) noexcept
{
    using std::swap;
    swap(front, other.front);
    swap(rear, other.rear);
    swap(count, other.count);
    swap(capacity, other.capacity);
}
