#include "SearchingAlgorithms.h"
#include <stdexcept>

SearchingAlgorithms::SearchingAlgorithms(const SinglyLinkedList& tasks)
    : count(static_cast<std::size_t>(tasks.size())),
      sorted(std::make_unique<const Task*[]>(count))
{
    // The repository appends monotonically increasing IDs. Deletion and
    // history restoration preserve that order, even if there are gaps.
    std::size_t i = 0;
    tasks.forEach([&](const Task& task)
    {
        if (i >= count || (i && sorted[i - 1]->getId() >= task.getId()))
            throw std::logic_error("Task ID order invariant violated");
        sorted[i++] = &task;
    });
    if (i != count) throw std::logic_error("Task count mismatch");
}

const Task* SearchingAlgorithms::binarySearch(int id,
    std::size_t* comparisons, const BinaryTrace& trace) const
{
    if (comparisons) *comparisons = 0;
    std::size_t low = 0, high = count;
    while (low < high)
    {
        const std::size_t mid = low + (high - low) / 2;
        const int current = sorted[mid]->getId();
        if (comparisons) ++*comparisons;
        if (trace) trace(low, high, mid, current);
        if (id == current) return sorted[mid];
        if (id < current) high = mid;
        else low = mid + 1;
    }
    return nullptr;
}

std::string SearchingAlgorithms::normalize(const std::string& text)
{
    const auto first = text.find_first_not_of(" \t\r\n\f\v");
    if (first == std::string::npos) return {};
    const auto last = text.find_last_not_of(" \t\r\n\f\v");
    std::string result = text.substr(first, last - first + 1);
    // ASCII case folding is deterministic; non-ASCII bytes stay unchanged.
    for (char& ch : result)
        if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
    return result;
}

std::size_t SearchingAlgorithms::searchTitle(const SinglyLinkedList& tasks,
    const std::string& query, TitleMode mode,
    const std::function<void(const Task&)>& visit, std::size_t* comparisons)
{
    if (comparisons) *comparisons = 0;
    const std::string needle = normalize(query);
    if (needle.empty()) return 0;
    std::size_t matches = 0;
    tasks.forEach([&](const Task& task)
    {
        if (comparisons) ++*comparisons;
        const std::string title = normalize(task.getTitle());
        const bool match = mode == TitleMode::Exact ? title == needle
                         : title.find(needle) != std::string::npos;
        if (match)
        {
            ++matches;
            if (visit) visit(task);
        }
    });
    return matches;
}
