#pragma once
#include "Task.h"
#include "BinarySearchTree.h"
#include "HashTable.h"
#include <functional>

class SinglyLinkedList
{
private:
    struct Node
    {
        Task task;
        Node* next;
        explicit Node(const Task& value)
            : task(value), next(nullptr) {}
    };

    Node* head = nullptr;
    Node* tail = nullptr;
    int count = 0;
    long long nextId = 1;
    BinarySearchTree index;
    HashTable hashIndex;

    Node* findNode(int id) const;

public:
    SinglyLinkedList() = default;
    ~SinglyLinkedList();

    // Deep copy for snapshots; assignment remains disabled.
    SinglyLinkedList(const SinglyLinkedList& other);
    void swap(SinglyLinkedList& other) noexcept;
    void preserveIdCounter(const SinglyLinkedList& previous) noexcept;
    SinglyLinkedList& operator=(const SinglyLinkedList&) = delete;

    int size() const;
    bool isEmpty() const;
    int addTask(const std::string& title,
                const std::string& description,
                const std::string& category, Priority priority,
                const std::string& scheduledDate = "",
                int recurringSourceId = 0, const std::string& dueTime = "23:59");
    // Persistence: append an original record in increasing ID order.
    bool appendRestored(const Task& task);
    long long nextTaskId() const { return nextId; }
    bool restoreNextId(long long value) noexcept;
    const Task* find(int id) const;
    const Task* findLinear(int id, std::size_t* comparisons = nullptr,
        const std::function<void(int)>& trace = {}) const;
    const BinarySearchTree& tree() const { return index; }
    const HashTable& hashTable() const { return hashIndex; }
    void rebalanceTree();
    bool removeTask(int id);
    bool updateTask(int id, const std::string& title,
                    const std::string& description,
                    const std::string& category, Priority priority);
    bool completeTask(int id);
    bool setStatus(int id, TaskStatus status);
    bool setDeadline(int id, const std::string& date, const std::string& time);
    bool usesCategory(const std::string& category) const;
    void forEach(const std::function<void(const Task&)>& visitor) const;
};
