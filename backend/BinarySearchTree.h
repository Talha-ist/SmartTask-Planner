#pragma once
#include "Task.h"
#include <cstddef>
#include <functional>

// Non-owning index: the linked list owns every Task object.
class BinarySearchTree
{
private:
    struct Node
    {
        const Task* task;
        Node* left = nullptr;
        Node* right = nullptr;
        explicit Node(const Task& value) : task(&value) {}
    };
    Node* root = nullptr;
    std::size_t count = 0;

    static Node* buildBalanced(const Task* const* items,
                               std::size_t first, std::size_t last);
    static void destroy(Node* node) noexcept;
    static std::size_t nodeHeight(const Node* node);

public:
    enum class Order { Inorder, Preorder, Postorder };
    BinarySearchTree() = default;
    ~BinarySearchTree();
    BinarySearchTree(const BinarySearchTree&) = delete;
    BinarySearchTree& operator=(const BinarySearchTree&) = delete;

    bool insert(const Task& task);
    bool remove(int id);
    const Task* find(int id, std::size_t* comparisons = nullptr,
        const std::function<void(int)>& trace = {}) const;
    bool isEmpty() const { return root == nullptr; }
    std::size_t size() const { return count; }
    std::size_t height() const { return nodeHeight(root); }
    void clear() noexcept;
    void swap(BinarySearchTree& other) noexcept;

    // Sorted unique references, all owned by the caller.
    bool rebuildSorted(const Task* const* items, std::size_t n);
    void forEach(Order order, const std::function<void(int)>& visit) const;
    // Sideways display: right subtree, root, left subtree.
    void forEachBranch(const std::function<void(int, std::size_t, char)>& visit) const;
};
