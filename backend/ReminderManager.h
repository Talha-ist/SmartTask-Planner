#pragma once
#include "CircularQueue.h"
#include "SinglyLinkedList.h"
#include <string>

std::int64_t currentEpochSeconds();
std::string formatReminderTime(std::int64_t seconds);

class ReminderManager
{
private:
    CircularQueue queue;
public:
    // Delays and repeat intervals are in minutes. Zero delay means now.
    bool add(int id, int delayMinutes, int repeatMinutes,
             std::int64_t now, const SinglyLinkedList& tasks);
    // Restore absolute time rather than rounding to a relative delay.
    bool restore(const Reminder& item, const SinglyLinkedList& tasks);
    bool remove(int id) { return queue.remove(id); }
    const CircularQueue& entries() const { return queue; }
    // Returns number of changes; notifications contain task IDs.
    int check(std::int64_t now, const SinglyLinkedList& tasks,
              const std::function<void(int)>& notify);
};
