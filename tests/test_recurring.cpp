#include "CircularLinkedList.h"
#include <cassert>
#include <iostream>
#include <string>

int main()
{
    SinglyLinkedList tasks;
    DoublyLinkedList nav;
    CircularLinkedList rules;
    const std::string day1 = "2026-11-29", day2 = "2026-11-30";
    const std::string day3 = "2026-12-01", day4 = "2026-12-02";
    assert(isValidDate("2024-02-29") && !isValidDate("2026-02-29"));
    assert(!isValidDate("2026-13-01") && !isValidDate("2026-11-31"));
    assert(!isValidDate("2026-1-01") && isValidDate(currentLocalDate()));
    std::cout << "PASS date validation\n";
    assert(rules.isEmpty() && rules.size() == 0);
    assert(!rules.remove(1) && !rules.setPaused(1, true));
    assert(rules.generateDue(tasks, nav, day1) == 0);
    assert(!rules.enable(999, tasks, day1));
    std::cout << "PASS empty and missing source\n";
    int a = tasks.addTask("Daily revision", "DSA", "Study", Priority::High, day1);
    int b = tasks.addTask("Read notes", "CN", "University", Priority::Medium, day1);
    int c = tasks.addTask("Review quiz", "Calculus", "Study", Priority::Low, day1);
    assert(a == 1 && b == 2 && c == 3);
    assert(nav.append(a) && nav.append(b) && nav.append(c));
    assert(rules.enable(a, tasks, day1) && rules.enable(b, tasks, day1) && rules.enable(c, tasks, day1));
    assert(!rules.enable(a, tasks, day1));
    int visited = 0;
    rules.forEach([&](const CircularLinkedList::Schedule& s) { assert(s.taskId == ++visited); });
    assert(visited == 3);
    std::cout << "PASS circular insertion, duplicate protection and traversal\n";
    assert(tasks.completeTask(a));
    assert(rules.generateDue(tasks, nav, day1) == 0);
    assert(rules.generateDue(tasks, nav, day2) == 3);
    assert(tasks.size() == 6 && nav.size() == 6);
    assert(tasks.find(4)->getRecurringSourceId() == a);
    assert(tasks.find(4)->getScheduledDate() == day2);
    assert(tasks.find(4)->getStatus() == TaskStatus::Pending);
    assert(tasks.find(a)->getStatus() == TaskStatus::Completed);
    assert(!rules.enable(4, tasks, day2));
    assert(rules.generateDue(tasks, nav, day2) == 0);
    assert(rules.generateDue(tasks, nav, day1) == 0);
    assert(rules.generateDue(tasks, nav, "invalid") == 0);
    std::cout << "PASS next day, fresh IDs, independent status, no duplicates, invalid date\n";
    assert(rules.setPaused(b, true));
    assert(rules.generateDue(tasks, nav, day3) == 2);
    assert(tasks.size() == 8 && nav.size() == 8);
    assert(rules.setPaused(b, false));
    assert(rules.generateDue(tasks, nav, day3) == 1);
    assert(tasks.find(9)->getRecurringSourceId() == b);
    assert(rules.generateDue(tasks, nav, day3) == 0);
    std::cout << "PASS pause, resume and same-day suppression\n";
    assert(tasks.updateTask(a, "New revision title", "New description", "Study", Priority::Urgent));
    assert(rules.remove(b)); // middle
    assert(rules.remove(c)); // tail
    assert(rules.size() == 1 && rules.contains(a));
    assert(rules.generateDue(tasks, nav, day4) == 1);
    assert(tasks.find(10)->getTitle() == "New revision title");
    assert(tasks.find(10)->getPriority() == Priority::Urgent);
    assert(nav.select(10));
    assert(rules.remove(a)); // only remaining node
    assert(rules.isEmpty());
    assert(rules.enable(a, tasks, day4));
    assert(rules.generateDue(tasks, nav, day4) == 0);
    std::cout << "PASS deletion, re-enable and updated source details\n";
    assert(rules.enable(b, tasks, day4) && rules.enable(c, tasks, day4));
    assert(rules.remove(a)); // head
    assert(tasks.removeTask(a) && nav.remove(a));
    assert(!rules.contains(a));
    assert(tasks.find(4) != nullptr); // older occurrences retained
    assert(rules.generateDue(tasks, nav, "2026-12-06") == 2); // skip missed dates
    assert(tasks.size() == nav.size());
    std::cout << "PASS source deletion, retained occurrences, and no missed-day backfill\n";
    std::cout << "All 7 recurring test groups passed.\n";
}
