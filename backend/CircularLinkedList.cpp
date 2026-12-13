#include "CircularLinkedList.h"
#include "Queue.h"
#include "Graph.h"
#include <utility>

CircularLinkedList::~CircularLinkedList()
{
    if (!tail) return;
    // Break the cycle, then delete like an ordinary linked list.
    Node* current = tail->next;
    tail->next = nullptr;
    while (current)
    {
        Node* old = current;
        current = current->next;
        delete old;
    }
    tail = nullptr;
    count = 0;
}

bool CircularLinkedList::isEmpty() const { return tail == nullptr; }
int CircularLinkedList::size() const { return count; }

CircularLinkedList::Node* CircularLinkedList::findNode(int id) const
{
    if (!tail) return nullptr;
    Node* head = tail->next;
    Node* current = head;
    do
    {
        if (current->schedule.taskId == id) return current;
        current = current->next;
    } while (current != head);
    return nullptr;
}

bool CircularLinkedList::contains(int id) const { return findNode(id) != nullptr; }

bool CircularLinkedList::enable(int id, const SinglyLinkedList& tasks,
                                const std::string& today)
{
    const Task* task = tasks.find(id);
    if (!task || task->getRecurringSourceId() != 0 ||
        !isValidDate(today) || contains(id)) return false;

    // Enabling starts the schedule today; next occurrence is tomorrow.
    Node* node = new Node(id, today);
    if (!tail)
        node->next = node;
    else
    {
        node->next = tail->next;
        tail->next = node;
    }
    tail = node;
    ++count;
    return true;
}

bool CircularLinkedList::remove(int id)
{
    if (!tail) return false;
    Node* head = tail->next;
    Node* previous = tail;
    Node* current = head;
    do
    {
        if (current->schedule.taskId == id)
        {
            if (current == previous) // Only node.
                tail = nullptr;
            else
            {
                previous->next = current->next;
                if (current == tail) tail = previous;
            }
            delete current;
            --count;
            return true;
        }
        previous = current;
        current = current->next;
    } while (current != head);
    return false;
}

bool CircularLinkedList::setPaused(int id, bool paused)
{
    Node* node = findNode(id);
    if (!node) return false;
    node->schedule.paused = paused;
    return true;
}

void CircularLinkedList::forEach(
    const std::function<void(const Schedule&)>& visitor) const
{
    if (!tail) return;
    const Node* head = tail->next;
    const Node* current = head;
    do
    {
        visitor(current->schedule);
        current = current->next;
    } while (current != head);
}

int CircularLinkedList::generateDue(SinglyLinkedList& tasks,
                                     DoublyLinkedList& navigation,
                                     const std::string& today, Queue* pending, Graph* graph)
{
    if (!tail || !isValidDate(today)) return 0;
    int generated = 0;
    Node* head = tail->next;
    Node* current = head;
    do
    {
        Schedule& rule = current->schedule;
        const Task* source = tasks.find(rule.taskId);
        if (!rule.paused && source && today > rule.lastGeneratedDate &&
            (!pending || !pending->isFull()))
        {
            // ISO dates compare chronologically as strings.
            std::string processedDate = today;
            int newId = tasks.addTask(source->getTitle(),
                source->getDescription(), source->getCategory(),
                source->getPriority(), today, rule.taskId, source->getDueTime());
            if (newId != 0)
            {
                bool inserted = false;
                try
                {
                    inserted = navigation.append(newId);
                    if (inserted && pending) inserted = pending->enqueue(newId);
                    if (inserted && graph) inserted = graph->addVertex(newId);
                }
                catch (...)
                {
                    navigation.remove(newId);
                    if (pending) pending->remove(newId);
                    if (graph) graph->removeVertex(newId);
                    tasks.removeTask(newId);
                    throw;
                }
                if (inserted)
                {
                    // Advance date only after all indexes are synchronized.
                    rule.lastGeneratedDate.swap(processedDate);
                    ++generated;
                }
                else
                {
                    navigation.remove(newId);
                    if (pending) pending->remove(newId);
                    if (graph) graph->removeVertex(newId);
                    tasks.removeTask(newId);
                }
            }
        }
        current = current->next;
    } while (current != head);
    return generated;
}

CircularLinkedList::CircularLinkedList(const CircularLinkedList& other)
{
    CircularLinkedList copy;
    other.forEach([&](const Schedule& rule)
    {
        Node* node = new Node(rule.taskId, rule.lastGeneratedDate);
        node->schedule.paused = rule.paused;
        if (!copy.tail) node->next = node;
        else
        {
            node->next = copy.tail->next;
            copy.tail->next = node;
        }
        copy.tail = node;
        ++copy.count;
    });
    swap(copy);
}

void CircularLinkedList::swap(CircularLinkedList& other) noexcept
{
    using std::swap;
    swap(tail, other.tail);
    swap(count, other.count);
}
