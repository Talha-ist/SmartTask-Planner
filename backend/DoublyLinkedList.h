#pragma once

class DoublyLinkedList
{
private:
    struct Node
    {
        int taskId;
        Node* prev;
        Node* next;

        explicit Node(int id)
            : taskId(id), prev(nullptr), next(nullptr) {}
    };

    Node* head = nullptr;
    Node* tail = nullptr;
    Node* current = nullptr;
    int count = 0;

    Node* findNode(int id) const;

public:
    DoublyLinkedList() = default;
    ~DoublyLinkedList();

    DoublyLinkedList(const DoublyLinkedList& other);
    void swap(DoublyLinkedList& other) noexcept;
    DoublyLinkedList& operator=(const DoublyLinkedList&) = delete;

    bool isEmpty() const;
    int size() const;
    bool append(int id);
    bool remove(int id);

    int currentId() const;
    bool moveNext();
    bool movePrevious();
    bool moveFirst();
    bool moveLast();
    bool select(int id);
};
