#include "SinglyLinkedList.h"
#include <utility>
#include <limits>
#include <memory>
#include <stdexcept>

SinglyLinkedList::~SinglyLinkedList()
{
    hashIndex.clear();
    index.clear();
    while (head != nullptr)
    {
        Node* old = head;
        head = head->next;
        delete old;
    }
    tail = nullptr;
    count = 0;
}

int SinglyLinkedList::size() const { return count; }
bool SinglyLinkedList::isEmpty() const { return head == nullptr; }

int SinglyLinkedList::addTask(const std::string& title,
                             const std::string& description,
                             const std::string& category, Priority priority,
                             const std::string& scheduledDate, int recurringSourceId,
                             const std::string& dueTime)
{
    if (nextId > std::numeric_limits<int>::max() ||
        title.find_first_not_of(" \t") == std::string::npos ||
        category.empty() ||
        (!scheduledDate.empty() && !isValidDate(scheduledDate)) ||
        recurringSourceId < 0 || !isValidTime(dueTime))
        return 0;

    int id = static_cast<int>(nextId);
    return appendRestored(Task(id, title, description, category, priority,
                               scheduledDate, recurringSourceId, dueTime)) ? id : 0;
}

bool SinglyLinkedList::appendRestored(const Task& task)
{
    const int id = task.getId();
    if (id < nextId || count == std::numeric_limits<int>::max()) return false;
    auto owned = std::make_unique<Node>(task);
    // Update index before committing the new node. Allocation failure leaves list unchanged.
    if (!index.insert(owned->task)) return 0;
    try
    {
        if (!hashIndex.insert(owned->task))
        {
            index.remove(id);
            return 0;
        }
    }
    catch (...)
    {
        index.remove(id);
        throw;
    }
    Node* node = owned.release();

    if (head == nullptr)
        head = tail = node;
    else
    {
        tail->next = node;
        tail = node;
    }
    ++count;
    nextId = static_cast<long long>(id) + 1;
    return true;
}

SinglyLinkedList::Node* SinglyLinkedList::findNode(int id) const
{
    Node* current = head;
    while (current != nullptr)
    {
        if (current->task.getId() == id)
            return current;
        current = current->next;
    }
    return nullptr;
}

const Task* SinglyLinkedList::find(int id) const
{
    return hashIndex.find(id);
}

const Task* SinglyLinkedList::findLinear(int id, std::size_t* comparisons,
    const std::function<void(int)>& trace) const
{
    if (comparisons) *comparisons = 0;
    for (const Node* node = head; node; node = node->next)
    {
        if (comparisons) ++*comparisons;
        if (trace) trace(node->task.getId());
        if (node->task.getId() == id) return &node->task;
    }
    return nullptr;
}

void SinglyLinkedList::rebalanceTree()
{
    const auto n = static_cast<std::size_t>(count);
    auto items = std::make_unique<const Task*[]>(n);
    std::size_t i = 0;
    // IDs are issued in increasing order and nodes are appended in that order.
    forEach([&](const Task& task) { items[i++] = &task; });
    if (!index.rebuildSorted(items.get(), n))
        throw std::logic_error("Task IDs are not strictly increasing");
}

bool SinglyLinkedList::removeTask(int id)
{
    Node* previous = nullptr;
    Node* current = head;
    while (current && current->task.getId() != id)
    {
        previous = current;
        current = current->next;
    }
    if (!current) return false;

    // Both indexes must reference the live node before it is destroyed.
    if (index.find(id) != &current->task || hashIndex.find(id) != &current->task)
        throw std::logic_error("Task index mismatch");
    index.remove(id);
    hashIndex.remove(id);

    if (!previous)
        head = current->next;
    else
        previous->next = current->next;

    if (current == tail)
        tail = previous;

    delete current;
    --count;
    return true;
}

bool SinglyLinkedList::updateTask(int id, const std::string& title,
                                  const std::string& description,
                                  const std::string& category, Priority priority)
{
    Node* node = findNode(id);
    if (!node || title.find_first_not_of(" \t") == std::string::npos ||
        category.empty()) return false;
    node->task.updateDetails(title, description, category, priority);
    return true;
}

bool SinglyLinkedList::setDeadline(int id, const std::string& date, const std::string& time)
{
    Node* node = findNode(id);
    return node && node->task.setDeadline(date, time);
}

bool SinglyLinkedList::completeTask(int id)
{
    Node* node = findNode(id);
    if (!node) return false;
    node->task.markCompleted();
    return true;
}

bool SinglyLinkedList::setStatus(int id, TaskStatus status)
{
    Node* node = findNode(id);
    return node && node->task.setStatus(status);
}

bool SinglyLinkedList::usesCategory(const std::string& category) const
{
    const Node* current = head;
    while (current)
    {
        if (current->task.getCategory() == category) return true;
        current = current->next;
    }
    return false;
}

void SinglyLinkedList::forEach(
    const std::function<void(const Task&)>& visitor) const
{
    const Node* current = head;
    while (current)
    {
        visitor(current->task);
        current = current->next;
    }
}

// Deep copy for history snapshots. No shared owning pointers.
SinglyLinkedList::SinglyLinkedList(const SinglyLinkedList& other)
{
    SinglyLinkedList copy;
    for (const Node* n = other.head; n; n = n->next)
    {
        Node* node = new Node(n->task);
        if (copy.tail) copy.tail->next = node;
        else copy.head = node;
        copy.tail = node;
        ++copy.count;
        if (!copy.hashIndex.insert(node->task))
            throw std::logic_error("Duplicate task ID in snapshot");
    }
    copy.nextId = other.nextId;
    // Rebind the tree to the new independent Task objects.
    copy.rebalanceTree();
    swap(copy);
}

void SinglyLinkedList::swap(SinglyLinkedList& other) noexcept
{
    using std::swap;
    swap(head, other.head);
    swap(tail, other.tail);
    swap(count, other.count);
    swap(nextId, other.nextId);
    index.swap(other.index);
    hashIndex.swap(other.hashIndex);
}

// Never reuse IDs issued before undo, even after a new branch.
void SinglyLinkedList::preserveIdCounter(const SinglyLinkedList& previous) noexcept
{
    if (nextId < previous.nextId) nextId = previous.nextId;
}

bool SinglyLinkedList::restoreNextId(long long value) noexcept
{
    if (value < nextId || value > static_cast<long long>(std::numeric_limits<int>::max()) + 1)
        return false;
    nextId = value;
    return true;
}
