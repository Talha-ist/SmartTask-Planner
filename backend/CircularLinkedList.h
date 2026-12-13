#pragma once
#include <string>
#include <functional>
#include "SinglyLinkedList.h"
#include "DoublyLinkedList.h"

class Queue;
class Graph;

class CircularLinkedList
{
public:
    struct Schedule
    {
        int taskId;
        std::string lastGeneratedDate;
        bool paused;
    };

private:
    struct Node
    {
        Schedule schedule;
        Node* next = nullptr;
        Node(int id, const std::string& date)
            : schedule{id, date, false} {}
    };

    Node* tail = nullptr;
    int count = 0;
    Node* findNode(int id) const;

public:
    CircularLinkedList() = default;
    ~CircularLinkedList();
    CircularLinkedList(const CircularLinkedList& other);
    void swap(CircularLinkedList& other) noexcept;
    CircularLinkedList& operator=(const CircularLinkedList&) = delete;

    bool isEmpty() const;
    int size() const;
    bool contains(int id) const;
    bool enable(int id, const SinglyLinkedList& tasks,
                const std::string& today);
    bool remove(int id);
    bool setPaused(int id, bool paused);
    void forEach(const std::function<void(const Schedule&)>& visitor) const;

    // Process at most one occurrence per active schedule per local date.
    int generateDue(SinglyLinkedList& tasks, DoublyLinkedList& navigation,
                    const std::string& today, Queue* pending = nullptr, Graph* graph = nullptr);
};
