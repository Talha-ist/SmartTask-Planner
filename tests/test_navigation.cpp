#include "DoublyLinkedList.h"
#include "SinglyLinkedList.h"
#include <cassert>
#include <iostream>
int main()
{
    DoublyLinkedList nav;
    assert(nav.isEmpty() && nav.size()==0 && nav.currentId()==0);
    assert(!nav.moveNext() && !nav.movePrevious() && !nav.moveFirst() && !nav.moveLast());
    assert(!nav.remove(1) && !nav.select(1) && !nav.append(0));
    assert(nav.append(1) && nav.append(2) && nav.append(3));
    assert(!nav.append(2) && nav.size()==3 && nav.currentId()==1);
    assert(!nav.movePrevious() && nav.moveNext() && nav.currentId()==2);
    assert(nav.moveNext() && nav.currentId()==3 && !nav.moveNext());
    assert(nav.movePrevious() && nav.currentId()==2);
    assert(nav.moveFirst() && nav.currentId()==1);
    assert(nav.moveLast() && nav.currentId()==3);
    assert(nav.select(2) && !nav.select(9) && nav.currentId()==2);
    assert(nav.remove(2) && nav.currentId()==3 && nav.size()==2);
    assert(nav.movePrevious() && nav.currentId()==1);
    assert(nav.moveNext() && nav.currentId()==3);
    assert(nav.remove(3) && nav.currentId()==1 && !nav.moveNext());
    assert(nav.remove(1) && nav.isEmpty() && nav.currentId()==0);
    assert(nav.append(4) && nav.currentId()==4);
    assert(nav.append(5) && nav.remove(4) && nav.currentId()==5 && !nav.movePrevious());
    assert(nav.append(6) && nav.remove(6) && nav.currentId()==5 && !nav.moveNext());
    assert(nav.remove(5) && nav.isEmpty());
    SinglyLinkedList tasks;
    int id=tasks.addTask("Test","Details","General",Priority::High);
    assert(nav.append(id));
    assert(tasks.updateTask(id,"Updated","Details","General",Priority::Low));
    assert(tasks.find(nav.currentId())->getTitle()=="Updated");
    assert(tasks.completeTask(id));
    assert(tasks.find(nav.currentId())->getStatus()==TaskStatus::Completed);
    assert(tasks.removeTask(id) && nav.remove(id) && nav.isEmpty() && tasks.isEmpty());
    std::cout << "All navigation and repository assertions passed.\n";
}
