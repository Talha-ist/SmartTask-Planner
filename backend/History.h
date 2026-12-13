#pragma once
#include "Stack.h"
#include "Graph.h"
#include "Queue.h"
#include "PriorityQueue.h"
#include "ReminderManager.h"
#include "CategoryArray.h"
#include "SinglyLinkedList.h"
#include "DoublyLinkedList.h"
#include "CircularLinkedList.h"
#include <memory>
#include <string>

// Non-UI application state. All active records live in tasks.
struct AppState
{
    SinglyLinkedList tasks;
    CategoryArray categories;
    DoublyLinkedList navigation;
    CircularLinkedList recurring;
    Queue pending;
    ReminderManager reminders;
    Graph dependencies;

    Graph::Result addDependency(int dependent, int prerequisite);
    bool canComplete(int id) const;

    // Shared application operations; usable by console and future GUI.
    int createTask(const std::string& title, const std::string& description,
                   const std::string& category, Priority priority,
                   const std::string& scheduledDate = "");
    bool deleteTask(int id);
    bool completeTask(int id);
    enum class StatusResult { Changed, Missing, Unchanged, Blocked, CompletedDependent, QueueFull, Invalid };
    StatusResult changeStatus(int id, TaskStatus status);
    bool processNext();
    PriorityQueue buildPriorityQueue() const;
    bool processPriority();
    int generateRecurring(const std::string& today);

    void swap(AppState& other) noexcept;
};

class History
{
private:
    struct Entry
    {
        std::string action;
        std::unique_ptr<AppState> snapshot;
    };
    static constexpr std::size_t LIMIT = 50;
    Stack<Entry> undoStack;
    Stack<Entry> redoStack;

    bool restore(AppState& state, Stack<Entry>& from, Stack<Entry>& to);

public:
    // The operation must return true only if it changed the state.
    // A false return must leave the state unchanged (or roll itself back).
    template <typename Operation>
    bool perform(AppState& state, const std::string& action, Operation operation)
    {
        // Snapshot and allocate history node before changing live data.
        undoStack.push(Entry{action, std::make_unique<AppState>(state)});
        bool changed;
        try { changed = operation(); }
        catch (...)
        {
            state.swap(*undoStack.top()->snapshot);
            state.tasks.preserveIdCounter(undoStack.top()->snapshot->tasks);
            undoStack.pop();
            throw;
        }
        if (!changed)
        {
            undoStack.pop();
            return false;
        }
        redoStack.clear();
        undoStack.trimTo(LIMIT);
        return true;
    }

    bool undo(AppState& state);
    bool redo(AppState& state);
    std::size_t undoCount() const;
    std::size_t redoCount() const;
    std::string nextUndo() const;
    std::string nextRedo() const;
    void clear();
};
