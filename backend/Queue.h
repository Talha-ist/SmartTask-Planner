#pragma once
#include <cstddef>
#include <functional>
#include <limits>

// Linked FIFO queue of task IDs. The default has no practical fixed limit.
class Queue
{
private:
    struct Node
    {
        int taskId;
        Node* next = nullptr;
        explicit Node(int id) : taskId(id) {}
    };
    Node* front = nullptr;
    Node* rear = nullptr;
    std::size_t count = 0;
    std::size_t capacity;

public:
    explicit Queue(std::size_t limit = std::numeric_limits<std::size_t>::max())
        : capacity(limit) {}
    ~Queue();
    Queue(const Queue& other);
    Queue& operator=(const Queue&) = delete;
    void swap(Queue& other) noexcept;

    bool isEmpty() const;
    bool isFull() const;
    std::size_t size() const;
    bool enqueue(int id);
    bool dequeue();
    int peek() const; // 0 means empty; valid task IDs are positive.
    bool remove(int id);
    bool contains(int id) const;
    void clear() noexcept;
    void forEach(const std::function<void(int)>& visitor) const;
};
