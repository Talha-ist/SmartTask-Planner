#pragma once
#include "SinglyLinkedList.h"
#include <memory>
#include <functional>
#include <cstddef>
#include <string>

// Non-owning sorted view. Construct and use only while the repository
// is unchanged; destroy before any modification or history restore.
class SearchingAlgorithms
{
public:
    enum class TitleMode { Partial, Exact };
    using BinaryTrace = std::function<void(std::size_t, std::size_t,
                                           std::size_t, int)>;

    explicit SearchingAlgorithms(const SinglyLinkedList& tasks);
    const Task* binarySearch(int id, std::size_t* comparisons = nullptr,
                             const BinaryTrace& trace = {}) const;
    std::size_t size() const { return count; }

    // Returns number of matches. Empty/whitespace-only queries return zero.
    static std::size_t searchTitle(const SinglyLinkedList& tasks,
        const std::string& query, TitleMode mode,
        const std::function<void(const Task&)>& visit,
        std::size_t* comparisons = nullptr);

private:
    std::size_t count;
    std::unique_ptr<const Task*[]> sorted;
    static std::string normalize(const std::string& text);
};
