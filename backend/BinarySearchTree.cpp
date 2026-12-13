#include "BinarySearchTree.h"
#include <utility>

BinarySearchTree::~BinarySearchTree() { clear(); }

// Iterative cleanup by rotating left children upward: no recursion on skewed trees.
void BinarySearchTree::destroy(Node* node) noexcept
{
    while (node)
    {
        if (node->left)
        {
            Node* left = node->left;
            node->left = left->right;
            left->right = node;
            node = left;
        }
        else
        {
            Node* next = node->right;
            delete node;
            node = next;
        }
    }
}

void BinarySearchTree::clear() noexcept
{
    destroy(root);
    root = nullptr;
    count = 0;
}

void BinarySearchTree::swap(BinarySearchTree& other) noexcept
{
    using std::swap;
    swap(root, other.root);
    swap(count, other.count);
}

bool BinarySearchTree::insert(const Task& task)
{
    int id = task.getId();
    if (id <= 0) return false;
    Node** link = &root;
    while (*link)
    {
        int current = (*link)->task->getId();
        if (id == current) return false;
        link = id < current ? &(*link)->left : &(*link)->right;
    }
    *link = new Node(task);
    ++count;
    return true;
}

const Task* BinarySearchTree::find(int id, std::size_t* comparisons,
    const std::function<void(int)>& trace) const
{
    if (comparisons) *comparisons = 0;
    const Node* node = root;
    while (node)
    {
        if (comparisons) ++*comparisons;
        if (trace) trace(node->task->getId());
        int current = node->task->getId();
        if (id == current) return node->task;
        node = id < current ? node->left : node->right;
    }
    return nullptr;
}

bool BinarySearchTree::remove(int id)
{
    Node** link = &root;
    while (*link && (*link)->task->getId() != id)
    {
        link = id < (*link)->task->getId() ? &(*link)->left : &(*link)->right;
    }
    if (!*link) return false;
    Node* node = *link;
    if (!node->left || !node->right)
    {
        // Zero or one child: promote the child (or nullptr).
        *link = node->left ? node->left : node->right;
        delete node;
    }
    else
    {
        // Two children: locate the smallest node of the right subtree.
        Node** successorLink = &node->right;
        while ((*successorLink)->left)
            successorLink = &(*successorLink)->left;
        Node* successor = *successorLink;
        node->task = successor->task; // Only replace the non-owning reference.
        *successorLink = successor->right;
        delete successor;
    }
    --count;
    return true;
}

std::size_t BinarySearchTree::nodeHeight(const Node* node)
{
    if (!node) return 0;
    const auto left = nodeHeight(node->left);
    const auto right = nodeHeight(node->right);
    return 1 + (left > right ? left : right);
}

BinarySearchTree::Node* BinarySearchTree::buildBalanced(
    const Task* const* items, std::size_t first, std::size_t last)
{
    if (first == last) return nullptr;
    const auto mid = first + (last - first) / 2;
    Node* node = new Node(*items[mid]);
    try
    {
        node->left = buildBalanced(items, first, mid);
        node->right = buildBalanced(items, mid + 1, last);
    }
    catch (...)
    {
        destroy(node);
        throw;
    }
    return node;
}

bool BinarySearchTree::rebuildSorted(const Task* const* items, std::size_t n)
{
    if (n && !items) return false;
    for (std::size_t i = 0; i < n; ++i)
    {
        if (!items[i] || items[i]->getId() <= 0 ||
            (i && items[i-1]->getId() >= items[i]->getId())) return false;
    }
    BinarySearchTree replacement;
    replacement.root = buildBalanced(items, 0, n);
    replacement.count = n;
    swap(replacement);
    return true;
}

void BinarySearchTree::forEach(Order order, const std::function<void(int)>& visit) const
{
    std::function<void(const Node*)> walk = [&](const Node* node)
    {
        if (!node) return;
        if (order == Order::Preorder) visit(node->task->getId());
        walk(node->left);
        if (order == Order::Inorder) visit(node->task->getId());
        walk(node->right);
        if (order == Order::Postorder) visit(node->task->getId());
    };
    walk(root);
}

void BinarySearchTree::forEachBranch(
    const std::function<void(int, std::size_t, char)>& visit) const
{
    std::function<void(const Node*, std::size_t, char)> walk =
        [&](const Node* node, std::size_t depth, char side)
    {
        if (!node) return;
        walk(node->right, depth + 1, 'R');
        visit(node->task->getId(), depth, side);
        walk(node->left, depth + 1, 'L');
    };
    walk(root, 0, '*');
}
