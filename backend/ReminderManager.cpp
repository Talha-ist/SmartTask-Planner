#include "ReminderManager.h"
#include <ctime>
#include <chrono>
#include <limits>

std::int64_t currentEpochSeconds()
{
    return std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

std::string formatReminderTime(std::int64_t seconds)
{
    const std::time_t value = static_cast<std::time_t>(seconds);
    std::tm local{};
#ifdef _WIN32
    if (localtime_s(&local, &value) != 0) return "Invalid time";
#else
    if (!localtime_r(&value, &local)) return "Invalid time";
#endif
    char buffer[32];
    if (!std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &local))
        return "Invalid time";
    return buffer;
}

bool ReminderManager::add(int id, int delayMinutes, int repeatMinutes,
                          std::int64_t now, const SinglyLinkedList& tasks)
{
    const Task* task = tasks.find(id);
    constexpr int MAX_MINUTES = 525600;
    if (!task || task->getStatus() == TaskStatus::Completed || queue.contains(id) ||
        delayMinutes < 0 || delayMinutes > MAX_MINUTES ||
        repeatMinutes < 0 || repeatMinutes > MAX_MINUTES || now < 0 ||
        now > std::numeric_limits<std::int64_t>::max() - 60LL * MAX_MINUTES)
        return false;
    return queue.enqueue({id, now + 60LL * delayMinutes, repeatMinutes});
}

int ReminderManager::check(std::int64_t now, const SinglyLinkedList& tasks,
                           const std::function<void(int)>& notify)
{
    if (now < 0) return 0;
    bool needsCheck = false;
    queue.forEach([&](const Reminder& item)
    {
        const Task* task = tasks.find(item.taskId);
        if (!task || task->getStatus() == TaskStatus::Completed || item.dueAt <= now)
            needsCheck = true;
    });
    if (!needsCheck) return 0;
    int changes = 0;
    const int originalCount = queue.size();
    // Examine each original reminder exactly once, including when rear wraps.
    for (int i = 0; i < originalCount; ++i)
    {
        Reminder item;
        queue.dequeue(item);
        const Task* task = tasks.find(item.taskId);
        if (!task || task->getStatus() == TaskStatus::Completed)
        {
            ++changes;
            continue;
        }
        if (item.dueAt > now)
        {
            queue.enqueue(item);
            continue;
        }
        // Notify once, skip missed repetitions, and schedule strictly after now.
        if (item.repeatMinutes > 0 &&
            now <= std::numeric_limits<std::int64_t>::max() - 60LL * item.repeatMinutes)
        {
            item.dueAt = now + 60LL * item.repeatMinutes;
            queue.enqueue(item);
        }
        ++changes;
        notify(item.taskId);
    }
    return changes;
}

bool ReminderManager::restore(const Reminder& item, const SinglyLinkedList& tasks)
{
    const Task* task = tasks.find(item.taskId);
    return task && task->getStatus() != TaskStatus::Completed &&
        !queue.contains(item.taskId) && item.repeatMinutes <= 525600 &&
        queue.enqueue(item);
}
