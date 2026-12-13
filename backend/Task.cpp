#include "Task.h"
#include <ctime>
#include <stdexcept>

std::string currentLocalDate()
{
    const std::time_t now = std::time(nullptr);
#ifdef _WIN32
    std::tm localStorage{};
    const std::tm* local = localtime_s(&localStorage, &now) == 0
        ? &localStorage : nullptr;
#else
    const std::tm* local = std::localtime(&now);
#endif
    char buffer[16]{};
    if (!local || !std::strftime(buffer, sizeof(buffer), "%Y-%m-%d", local))
        throw std::runtime_error("Could not read local date");
    return buffer;
}

bool isValidDate(const std::string& date)
{
    if (date.size() != 10 || date[4] != '-' || date[7] != '-') return false;
    for (int i = 0; i < 10; ++i)
        if (i != 4 && i != 7 && (date[i] < '0' || date[i] > '9')) return false;
    int year = std::stoi(date.substr(0, 4));
    int month = std::stoi(date.substr(5, 2));
    int day = std::stoi(date.substr(8, 2));
    if (year < 1 || month < 1 || month > 12 || day < 1) return false;
    const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
    return day <= days[month - 1] + (month == 2 && leap ? 1 : 0);
}
bool isValidTime(const std::string& time)
{
    if (time.size() != 5 || time[2] != ':') return false;
    for (int i : {0, 1, 3, 4})
        if (time[i] < '0' || time[i] > '9') return false;
    return std::stoi(time.substr(0, 2)) < 24 &&
           std::stoi(time.substr(3, 2)) < 60;
}
Task::Task(int id, const std::string& title, const std::string& description,
           const std::string& category, Priority priority,
           const std::string& scheduledDate, int recurringSourceId,
           const std::string& dueTime, const std::string& originalCreationDate,
           TaskStatus storedStatus, const std::string& originalCompletionDate)
    : id(id), title(title), description(description), category(category),
      priority(priority), status(storedStatus),
      creationDate(originalCreationDate.empty() ? currentLocalDate() : originalCreationDate),
      scheduledDate(scheduledDate.empty() ? creationDate : scheduledDate),
      dueTime(dueTime), completionDate(originalCompletionDate), recurringSourceId(recurringSourceId)
{
    if (!isValidDate(creationDate) || !isValidDate(this->scheduledDate) ||
        !isValidTime(dueTime) || recurringSourceId < 0 ||
        (!completionDate.empty() && (storedStatus != TaskStatus::Completed || !isValidDate(completionDate))) ||
        (storedStatus != TaskStatus::Pending && storedStatus != TaskStatus::InProgress &&
         storedStatus != TaskStatus::Completed))
        throw std::invalid_argument("Invalid task date or recurrence source");
}
int Task::getId() const { return id; }
std::string Task::getTitle() const { return title; }
std::string Task::getDescription() const { return description; }
std::string Task::getCategory() const { return category; }
Priority Task::getPriority() const { return priority; }
TaskStatus Task::getStatus() const { return status; }
std::string Task::getCreationDate() const { return creationDate; }
std::string Task::getScheduledDate() const { return scheduledDate; }
int Task::getRecurringSourceId() const { return recurringSourceId; }
std::string Task::getDueTime() const { return dueTime; }
std::string Task::getDeadline() const { return scheduledDate + " " + dueTime; }
bool Task::setDeadline(const std::string& date, const std::string& time)
{
    if (!isValidDate(date) || !isValidTime(time)) return false;
    if (scheduledDate == date && dueTime == time) return false;
    scheduledDate = date;
    dueTime = time;
    return true;
}
// Compare local timestamps with minute precision; never store Overdue.
TaskStatus Task::statusAt(const std::string& localMinute) const
{
    if (status != TaskStatus::Completed && localMinute.size() == 16 &&
        localMinute[10] == ' ' && isValidDate(localMinute.substr(0, 10)) &&
        isValidTime(localMinute.substr(11)) && localMinute > getDeadline())
        return TaskStatus::Overdue;
    return status;
}
std::string Task::getCompletionDate() const { return completionDate; }
bool Task::setStatus(TaskStatus value)
{
    if (value == status || (value != TaskStatus::Pending &&
        value != TaskStatus::InProgress && value != TaskStatus::Completed)) return false;
    if (value == TaskStatus::Completed) completionDate = currentLocalDate();
    else completionDate.clear();
    status = value;
    return true;
}
void Task::markCompleted() { setStatus(TaskStatus::Completed); }
void Task::updateDetails(const std::string& newTitle,
                         const std::string& newDescription,
                         const std::string& newCategory,
                         Priority newPriority)
{
    title = newTitle;
    description = newDescription;
    category = newCategory;
    priority = newPriority;
}
std::string priorityToString(Priority priority) {
    switch (priority) {
    case Priority::Urgent: return "Urgent";
    case Priority::High: return "High";
    case Priority::Medium: return "Medium";
    case Priority::Low: return "Low";
    }
    return "Unknown";
}
std::string statusToString(TaskStatus status) {
    switch (status) {
    case TaskStatus::Pending: return "Pending";
    case TaskStatus::InProgress: return "In Progress";
    case TaskStatus::Completed: return "Completed";
    case TaskStatus::Overdue: return "Overdue";
    }
    return "Unknown";
}
