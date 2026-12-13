#include "History.h"
#include <utility>

void AppState::swap(AppState& other) noexcept
{
    tasks.swap(other.tasks);
    using std::swap;
    swap(categories, other.categories);
    navigation.swap(other.navigation);
    recurring.swap(other.recurring);
    pending.swap(other.pending);
    swap(reminders, other.reminders);
    dependencies.swap(other.dependencies);
}

bool History::restore(AppState& state, Stack<Entry>& from, Stack<Entry>& to)
{
    Entry* entry = from.top();
    if (!entry) return false;
    // Exchange the live state with the saved state. The same history node
    // now holds the former live state for the reverse operation.
    state.swap(*entry->snapshot);
    state.tasks.preserveIdCounter(entry->snapshot->tasks);
    from.transferTopTo(to);
    return true;
}

bool History::undo(AppState& state) { return restore(state, undoStack, redoStack); }
bool History::redo(AppState& state) { return restore(state, redoStack, undoStack); }
std::size_t History::undoCount() const { return undoStack.size(); }
std::size_t History::redoCount() const { return redoStack.size(); }
std::string History::nextUndo() const { return undoStack.top() ? undoStack.top()->action : "None"; }
std::string History::nextRedo() const { return redoStack.top() ? redoStack.top()->action : "None"; }
void History::clear() { undoStack.clear(); redoStack.clear(); }

int AppState::createTask(const std::string& title, const std::string& description,
                         const std::string& category, Priority priority,
                         const std::string& scheduledDate)
{
    if (pending.isFull()) return 0;
    int id = tasks.addTask(title, description, category, priority, scheduledDate);
    if (!id) return 0;
    try
    {
        if (navigation.append(id) && pending.enqueue(id) && dependencies.addVertex(id)) return id;
    }
    catch (...)
    {
        navigation.remove(id);
        pending.remove(id);
        dependencies.removeVertex(id);
        tasks.removeTask(id);
        throw;
    }
    navigation.remove(id);
    pending.remove(id);
    dependencies.removeVertex(id);
    tasks.removeTask(id);
    return 0;
}

bool AppState::deleteTask(int id)
{
    if (!tasks.removeTask(id)) return false;
    dependencies.removeVertex(id);
    navigation.remove(id);
    recurring.remove(id);
    pending.remove(id);
    reminders.remove(id);
    return true;
}

bool AppState::completeTask(int id)
{
    const Task* task = tasks.find(id);
    if (!task || task->getStatus() == TaskStatus::Completed || !canComplete(id)) return false;
    if (!tasks.completeTask(id)) return false;
    pending.remove(id);
    reminders.remove(id);
    return true;
}

// Pending tasks alone occupy FIFO and the derived priority heap.
// Reopening a prerequisite must not invalidate a completed dependent.
AppState::StatusResult AppState::changeStatus(int id, TaskStatus status)
{
    const Task* task = tasks.find(id);
    if (!task) return StatusResult::Missing;
    if (status != TaskStatus::Pending && status != TaskStatus::InProgress &&
        status != TaskStatus::Completed) return StatusResult::Invalid;
    const auto old = task->getStatus();
    if (old == status) return StatusResult::Unchanged;
    if (status == TaskStatus::Completed)
        return completeTask(id) ? StatusResult::Changed : StatusResult::Blocked;
    if (old == TaskStatus::Completed)
    {
        bool conflict = false;
        dependencies.forEachDependent(id, [&](int d) {
            const Task* dependent = tasks.find(d);
            if (dependent && dependent->getStatus() == TaskStatus::Completed) conflict = true;
        });
        if (conflict) return StatusResult::CompletedDependent;
    }
    if (status == TaskStatus::InProgress && !canComplete(id)) return StatusResult::Blocked;
    if (status == TaskStatus::Pending)
    {
        if (!pending.enqueue(id)) return StatusResult::QueueFull;
        if (!tasks.setStatus(id, status)) { pending.remove(id); return StatusResult::Invalid; }
    }
    else
    {
        if (!tasks.setStatus(id, status)) return StatusResult::Invalid;
        pending.remove(id);
    }
    return StatusResult::Changed;
}

bool AppState::processNext()
{
    int id = pending.peek();
    const Task* task = tasks.find(id);
    if (!task || task->getStatus() != TaskStatus::Pending) return false;
    return completeTask(id);
}

int AppState::generateRecurring(const std::string& today)
{
    return recurring.generateDue(tasks, navigation, today, &pending, &dependencies);
}

// Rebuild a derived heap from authoritative pending Task records.
// No stale priority entries can survive edits, deletions, recurrence or undo.
PriorityQueue AppState::buildPriorityQueue() const
{
    PriorityQueue queue(static_cast<std::size_t>(tasks.size()));
    tasks.forEach([&](const Task& task)
    {
        if (task.getStatus() == TaskStatus::Pending)
            queue.enqueue(task);
    });
    return queue;
}

bool AppState::processPriority()
{
    auto queue = buildPriorityQueue();
    int id = queue.extract();
    return id != 0 && completeTask(id);
}

Graph::Result AppState::addDependency(int dependent, int prerequisite)
{
    const Task* d = tasks.find(dependent);
    const Task* p = tasks.find(prerequisite);
    if (!d || !p) return Graph::Result::Missing;
    if (dependent == prerequisite) return Graph::Result::Self;
    if (d->getStatus() == TaskStatus::Completed && p->getStatus() != TaskStatus::Completed)
        return Graph::Result::CompletedConflict;
    return dependencies.addDependency(dependent, prerequisite);
}

bool AppState::canComplete(int id) const
{
    if (!tasks.find(id) || !dependencies.contains(id)) return false;
    bool ready = true;
    dependencies.forEachPrerequisite(id, [&](int prerequisite)
    {
        const Task* p = tasks.find(prerequisite);
        if (!p || p->getStatus() != TaskStatus::Completed) ready = false;
    });
    return ready;
}
