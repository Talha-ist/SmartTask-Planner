#pragma once
#include "History.h"
#include <functional>

// Read-only reports, independent of console and GUI.
class PlannerViews
{
public:
    struct Summary {
        int total = 0, pending = 0, inProgress = 0, completed = 0, overdue = 0;
        int blocked = 0, dueToday = 0;
        double completionPercent() const;
    };
    struct Filter {
        bool useStatus = false;
        TaskStatus status = TaskStatus::Pending;
        bool usePriority = false;
        Priority priority = Priority::Medium;
        std::string category, fromDate, toDate;
    };
    struct Month {
        int days = 0, firstWeekday = 0; // Sunday = 0
        int due[31]{};
        int unfinished[31]{};
    };
    static Summary summarize(const AppState& state, const std::string& localMinute);
    static int filter(const SinglyLinkedList& tasks, const Filter& criteria,
                      const std::string& localMinute,
                      const std::function<void(const Task&)>& visit);
    static Month calendar(const SinglyLinkedList& tasks, int year, int month);
};
