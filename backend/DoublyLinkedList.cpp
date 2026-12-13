#include "DoublyLinkedList.h"
#include <utility>

DoublyLinkedList::~DoublyLinkedList()
{
    while (head)
    {
        Node* old = head;
        head = head->next;
        delete old;
    }
    tail = current = nullptr;
    count = 0;
}

bool DoublyLinkedList::isEmpty() const
{
    return head == nullptr;
}

int DoublyLinkedList::size() const
{
    return count;
}

DoublyLinkedList::Node* DoublyLinkedList::findNode(int id) const
{
    Node* node = head;
    while (node)
    {
        if (node->taskId == id)
            return node;
        node = node->next;
    }
    return nullptr;
}

bool DoublyLinkedList::append(int id)
{
    if (id <= 0 || findNode(id))
        return false;

    Node* node = new Node(id);
    node->prev = tail;

    if (tail)
        tail->next = node;
    else
        head = current = node;

    tail = node;
    ++count;
    return true;
}

bool DoublyLinkedList::remove(int id)
{
    Node* node = findNode(id);
    if (!node)
        return false;

    if (node->prev)
        node->prev->next = node->next;
    else
        head = node->next;

    if (node->next)
        node->next->prev = node->prev;
    else
        tail = node->prev;

    // If the selected task is removed, prefer its successor.
    if (current == node)
        current = node->next ? node->next : node->prev;

    delete node;
    --count;
    return true;
}

int DoublyLinkedList::currentId() const
{
    return current ? current->taskId : 0;
}

bool DoublyLinkedList::moveNext()
{
    if (!current || !current->next)
        return false;
    current = current->next;
    return true;
}

bool DoublyLinkedList::movePrevious()
{
    if (!current || !current->prev)
        return false;
    current = current->prev;
    return true;
}

bool DoublyLinkedList::moveFirst()
{
    if (!head)
        return false;
    current = head;
    return true;
}

bool DoublyLinkedList::moveLast()
{
    if (!tail)
        return false;
    current = tail;
    return true;
}

bool DoublyLinkedList::select(int id)
{
    Node* node = findNode(id);
    if (!node)
        return false;
    current = node;
    return true;
}

DoublyLinkedList::DoublyLinkedList(const DoublyLinkedList& other)
{
    DoublyLinkedList copy;
    for (const Node* n = other.head; n; n = n->next)
    {
        Node* node = new Node(n->taskId);
        node->prev = copy.tail;
        if (copy.tail) copy.tail->next = node;
        else copy.head = node;
        copy.tail = node;
        if (n == other.current) copy.current = node;
        ++copy.count;
    }
    swap(copy);
}

void DoublyLinkedList::swap(DoublyLinkedList& other) noexcept
{
    using std::swap;
    swap(head, other.head);
    swap(tail, other.tail);
    swap(current, other.current);
    swap(count, other.count);
}
