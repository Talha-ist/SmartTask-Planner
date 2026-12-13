#pragma once
#include <utility>
#include <cstddef>

// Manual linked stack. T can be a number, a string or an application snapshot.
template <typename T>
class Stack
{
private:
    struct Node
    {
        T value;
        Node* next;
        Node(T item, Node* link)
            : value(std::move(item)), next(link) {}
    };

    Node* head = nullptr;
    std::size_t count = 0;

public:
    Stack() = default;
    ~Stack() { clear(); }
    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;

    bool isEmpty() const { return head == nullptr; }
    std::size_t size() const { return count; }

    void push(T item)
    {
        head = new Node(std::move(item), head);
        ++count;
    }

    T* top() { return head ? &head->value : nullptr; }
    const T* top() const { return head ? &head->value : nullptr; }

    bool pop()
    {
        if (!head) return false;
        Node* old = head;
        head = head->next;
        delete old;
        --count;
        return true;
    }

    void clear()
    {
        while (pop()) {}
    }

    // Move the existing node between stacks without allocating memory.
    bool transferTopTo(Stack& destination) noexcept
    {
        if (!head || this == &destination) return false;
        Node* node = head;
        head = node->next;
        --count;
        node->next = destination.head;
        destination.head = node;
        ++destination.count;
        return true;
    }

    // Retain only the newest limit entries.
    void trimTo(std::size_t limit)
    {
        if (count <= limit) return;
        if (limit == 0) { clear(); return; }
        Node* last = head;
        for (std::size_t i = 1; i < limit; ++i) last = last->next;
        Node* old = last->next;
        last->next = nullptr;
        while (old)
        {
            Node* next = old->next;
            delete old;
            old = next;
        }
        count = limit;
    }
};
