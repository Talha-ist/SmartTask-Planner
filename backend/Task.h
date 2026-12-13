#pragma once
#include <string>
// Local calendar date (YYYY-MM-DD).
std::string currentLocalDate();
bool isValidDate(const std::string& date);
bool isValidTime(const std::string& time);

enum class Priority { Urgent, High, Medium, Low };
enum class TaskStatus { Pending, InProgress, Completed, Overdue };
class Task {
private:
    int id;
    std::string title, description, category;
    Priority priority;
    TaskStatus status;
    std::string creationDate;
    std::string scheduledDate;
    std::string dueTime = "23:59";
    std::string completionDate; // Empty for unfinished or legacy unknown date
    int recurringSourceId; // 0 means an ordinary/original task
public:
    Task(int id, const std::string& title, const std::string& description,
         const std::string& category, Priority priority,
         const std::string& scheduledDate = "",
         int recurringSourceId = 0, const std::string& dueTime = "23:59",
         const std::string& originalCreationDate = "",
         TaskStatus storedStatus = TaskStatus::Pending,
         const std::string& originalCompletionDate = "");
    int getId() const;
    std::string getTitle() const;
    std::string getDescription() const;
    std::string getCategory() const;
    Priority getPriority() const;
    TaskStatus getStatus() const;
    std::string getCreationDate() const;
    std::string getScheduledDate() const;
    int getRecurringSourceId() const;
    std::string getDueTime() const;
    std::string getDeadline() const;
    bool setDeadline(const std::string& date, const std::string& time);
    TaskStatus statusAt(const std::string& localMinute) const;
    std::string getCompletionDate() const;
    bool setStatus(TaskStatus value);
    void markCompleted();
    void updateDetails(const std::string& newTitle,
                       const std::string& newDescription,
                       const std::string& newCategory,
                       Priority newPriority);
};
std::string priorityToString(Priority priority);
std::string statusToString(TaskStatus status);
