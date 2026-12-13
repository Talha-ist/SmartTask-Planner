#pragma once
#include "Task.h"
#include <cstddef>
#include <functional>
#include <memory>

// Non-owning index; the singly linked list owns Task objects.
class HashTable
{
private:
    struct Node
    {
        const Task* task;
        Node* next;
    };
    std::size_t bucketCount_;
    std::unique_ptr<Node*[]> buckets;
    std::size_t count = 0;

    void grow();

public:
    explicit HashTable(std::size_t bucketCount = 7);
    ~HashTable();
    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    std::size_t bucketCount() const { return bucketCount_; }
    std::size_t size() const { return count; }
    bool isEmpty() const { return count == 0; }
    std::size_t bucketIndex(int id) const;
    double loadFactor() const;
    std::size_t collisions() const;
    bool insert(const Task& task);
    const Task* find(int id, std::size_t* comparisons = nullptr,
        const std::function<void(int)>& trace = {}) const;
    bool remove(int id);
    void clear() noexcept;
    void swap(HashTable& other) noexcept;
    void forEachBucket(std::size_t index,
                       const std::function<void(int)>& visit) const;
};
