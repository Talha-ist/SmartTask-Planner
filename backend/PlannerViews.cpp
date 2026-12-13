#include "PlannerViews.h"
#include <sstream>
#include <iomanip>
#include <stdexcept>

namespace {
std::string monthPrefix(int year, int month) {
    if (year < 1 || year > 9999 || month < 1 || month > 12)
        throw std::invalid_argument("Invalid calendar month");
    std::ostringstream out;
    out << std::setfill('0') << std::setw(4) << year << '-' << std::setw(2) << month;
    return out.str();
}
}
double PlannerViews::Summary::completionPercent() const {
    return total ? 100.0 * completed / total : 0.0;
}
PlannerViews::Summary PlannerViews::summarize(const AppState& state, const std::string& localMinute) {
    Summary s;
    state.tasks.forEach([&](const Task& t) {
        ++s.total;
        switch (t.statusAt(localMinute)) {
        case TaskStatus::Pending: ++s.pending; break;
        case TaskStatus::InProgress: ++s.inProgress; break;
        case TaskStatus::Completed: ++s.completed; break;
        case TaskStatus::Overdue: ++s.overdue; break;
        }
        if (t.getStatus() != TaskStatus::Completed) {
            if (!state.canComplete(t.getId())) ++s.blocked;
            if (t.getScheduledDate() == localMinute.substr(0,10)) ++s.dueToday;
        }
    });
    return s;
}
int PlannerViews::filter(const SinglyLinkedList& tasks, const Filter& f,
                         const std::string& localMinute,
                         const std::function<void(const Task&)>& visit) {
    if ((!f.fromDate.empty() && !isValidDate(f.fromDate)) ||
        (!f.toDate.empty() && !isValidDate(f.toDate)) ||
        (!f.fromDate.empty() && !f.toDate.empty() && f.fromDate > f.toDate))
        throw std::invalid_argument("Invalid date range");
    int count = 0;
    tasks.forEach([&](const Task& t) {
        if (f.useStatus && t.statusAt(localMinute) != f.status) return;
        if (f.usePriority && t.getPriority() != f.priority) return;
        if (!f.category.empty() && t.getCategory() != f.category) return;
        const auto date = t.getScheduledDate();
        if ((!f.fromDate.empty() && date < f.fromDate) || (!f.toDate.empty() && date > f.toDate)) return;
        ++count;
        if (visit) visit(t);
    });
    return count;
}
PlannerViews::Month PlannerViews::calendar(const SinglyLinkedList& tasks, int year, int month) {
    const auto prefix = monthPrefix(year, month);
    Month result;
    const int lengths[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    result.days = lengths[month-1] + (month == 2 && year%4 == 0 && (year%100 != 0 || year%400 == 0));
    // Gregorian weekday: Sakamoto's formula.
    const int offsets[] = {0,3,2,5,0,3,5,1,4,6,2,4};
    int y = year - (month < 3);
    result.firstWeekday = (y + y/4 - y/100 + y/400 + offsets[month-1] + 1)%7;
    tasks.forEach([&](const Task& t) {
        const auto date = t.getScheduledDate();
        if (date.compare(0,7,prefix) != 0) return;
        const int index = std::stoi(date.substr(8,2))-1;
        ++result.due[index];
        if (t.getStatus() != TaskStatus::Completed) ++result.unfinished[index];
    });
    return result;
}
