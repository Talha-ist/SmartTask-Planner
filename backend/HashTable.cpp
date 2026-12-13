#include "HashTable.h"
#include <limits>
#include <stdexcept>
#include <utility>

HashTable::HashTable(std::size_t bucketCount)
    : bucketCount_(bucketCount ? bucketCount : 7),
      buckets(std::make_unique<Node*[]>(bucketCount_)) {}

HashTable::~HashTable() { clear(); }

// Only positive task IDs are supported. Invalid keys return a sentinel.
std::size_t HashTable::bucketIndex(int id) const
{
    return id > 0 ? static_cast<std::size_t>(id) % bucketCount_ : bucketCount_;
}

double HashTable::loadFactor() const
{
    return static_cast<double>(count) / bucketCount_;
}

// Number of entries beyond the first entry in each occupied bucket.
std::size_t HashTable::collisions() const
{
    std::size_t occupied = 0;
    for (std::size_t i = 0; i < bucketCount_; ++i)
        if (buckets[i]) ++occupied;
    return count - occupied;
}

const Task* HashTable::find(int id, std::size_t* comparisons,
    const std::function<void(int)>& trace) const
{
    if (comparisons) *comparisons = 0;
    if (id <= 0) return nullptr;
    for (const Node* node = buckets[bucketIndex(id)]; node; node = node->next)
    {
        if (comparisons) ++*comparisons;
        if (trace) trace(node->task->getId());
        if (node->task->getId() == id) return node->task;
    }
    return nullptr;
}

// Rehash by relinking existing nodes, without duplicating any Task object.
void HashTable::grow()
{
    if (bucketCount_ > (std::numeric_limits<std::size_t>::max() - 1) / 2)
        throw std::length_error("Hash table capacity exhausted");
    const auto newCount = bucketCount_ * 2 + 1;
    auto replacement = std::make_unique<Node*[]>(newCount);
    for (std::size_t i = 0; i < bucketCount_; ++i)
    {
        Node* node = buckets[i];
        while (node)
        {
            Node* next = node->next;
            auto index = static_cast<std::size_t>(node->task->getId()) % newCount;
            node->next = replacement[index];
            replacement[index] = node;
            node = next;
        }
    }
    buckets.swap(replacement);
    bucketCount_ = newCount;
}

bool HashTable::insert(const Task& task)
{
    const int id = task.getId();
    if (id <= 0 || find(id)) return false;
    auto node = std::make_unique<Node>(Node{&task, nullptr});
    // Keep load factor at or below 1.5; grow before inserting.
    if (count >= bucketCount_ && count - bucketCount_ >= bucketCount_ / 2)
        grow();
    const auto index = bucketIndex(id);
    node->next = buckets[index];
    buckets[index] = node.release();
    ++count;
    return true;
}

bool HashTable::remove(int id)
{
    if (id <= 0) return false;
    Node** link = &buckets[bucketIndex(id)];
    while (*link && (*link)->task->getId() != id)
        link = &(*link)->next;
    if (!*link) return false;
    Node* old = *link;
    *link = old->next;
    delete old;
    --count;
    return true;
}

void HashTable::clear() noexcept
{
    for (std::size_t i = 0; i < bucketCount_; ++i)
    {
        while (buckets[i])
        {
            Node* old = buckets[i];
            buckets[i] = old->next;
            delete old;
        }
    }
    count = 0;
}

void HashTable::swap(HashTable& other) noexcept
{
    using std::swap;
    swap(bucketCount_, other.bucketCount_);
    buckets.swap(other.buckets);
    swap(count, other.count);
}

void HashTable::forEachBucket(std::size_t index,
                              const std::function<void(int)>& visit) const
{
    if (index >= bucketCount_) return;
    for (const Node* node = buckets[index]; node; node = node->next)
        visit(node->task->getId());
}
