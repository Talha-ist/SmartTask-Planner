#include "History.h"
#include <cassert>
#include <iostream>
#include <vector>
#include <set>
#include <random>

using Order = BinarySearchTree::Order;
static std::vector<int> traversal(const BinarySearchTree& t, Order order = Order::Inorder)
{
    std::vector<int> out; // standard containers only in independent test oracle
    t.forEach(order, [&](int id){out.push_back(id);});
    return out;
}
static void verify(const SinglyLinkedList& tasks)
{
    std::vector<int> ids;
    tasks.forEach([&](const Task& t){
        ids.push_back(t.getId());
        assert(tasks.find(t.getId()) == &t);
        assert(tasks.findLinear(t.getId()) == &t);
    });
    assert(tasks.tree().size() == ids.size());
    assert(traversal(tasks.tree()) == ids);
}
int main()
{
    BinarySearchTree t;
    std::size_t comparisons=42;
    assert(t.isEmpty() && t.size()==0 && t.height()==0);
    assert(!t.find(1,&comparisons) && comparisons==0 && !t.remove(1));
    Task nodes[] = {{4,"4","","Study",Priority::Low},{2,"2","","Study",Priority::Low},
        {6,"6","","Study",Priority::Low},{1,"1","","Study",Priority::Low},
        {3,"3","","Study",Priority::Low},{5,"5","","Study",Priority::Low},
        {7,"7","","Study",Priority::Low}};
    for (auto& item:nodes) assert(t.insert(item));
    assert(!t.insert(nodes[0]) && t.size()==7 && t.height()==3);
    assert(t.find(4,&comparisons)==&nodes[0] && comparisons==1);
    assert(t.find(7,&comparisons)==&nodes[6] && comparisons==3);
    assert(!t.find(8,&comparisons) && comparisons==3);
    std::cout << "PASS empty tree, duplicate prevention, insertion, search and comparison counts\n";
    assert((traversal(t)==std::vector<int>{1,2,3,4,5,6,7}));
    assert((traversal(t,Order::Preorder)==std::vector<int>{4,2,1,3,6,5,7}));
    assert((traversal(t,Order::Postorder)==std::vector<int>{1,3,2,5,7,6,4}));
    std::size_t branches=0;
    t.forEachBranch([&](int id,std::size_t depth,char side){
        if(id==4) assert(depth==0 && side=='*');
        if(id==7) assert(depth==2 && side=='R');
        ++branches;
    });
    assert(branches==7);
    std::cout << "PASS inorder, preorder, postorder, height and actual branch display\n";
    assert(t.remove(1)); // leaf
    assert(t.remove(2)); // one child
    assert(t.remove(4)); // root with two children
    assert(!t.find(4) && t.find(5)==&nodes[5]);
    assert((traversal(t)==std::vector<int>{3,5,6,7}));
    for(int id:{3,5,6,7}) assert(t.remove(id));
    assert(t.isEmpty() && t.height()==0 && !t.remove(7));
    std::cout << "PASS leaf, one-child, two-child, root and final-node deletion\n";
    const Task* sorted[]={&nodes[3],&nodes[1],&nodes[4],&nodes[0],&nodes[5],&nodes[2],&nodes[6]};
    assert(t.rebuildSorted(sorted,7) && t.height()==3);
    const Task* invalid[]={&nodes[0],&nodes[0]};
    assert(!t.rebuildSorted(invalid,2) && t.size()==7);
    assert(t.rebuildSorted(nullptr,0) && t.isEmpty());
    SinglyLinkedList list;
    for(int i=0;i<31;++i) assert(list.addTask("Task","","Study",Priority::High)==i+1);
    assert(list.tree().height()==31);
    std::size_t linear=0, bst=0;
    assert(list.findLinear(31,&linear)==list.tree().find(31,&bst) && linear==31 && bst==31);
    list.rebalanceTree(); verify(list);
    assert(list.tree().height()==5 && list.tree().find(31,&bst) && bst==5);
    assert(list.findLinear(31,&linear) && linear==31);
    std::cout << "PASS sorted rebuild, validation and 31-node height 31 -> 5; comparisons 31 -> 5\n";
    {
        SinglyLinkedList copy(list);
        verify(copy); assert(copy.find(16)!=list.find(16));
        assert(copy.updateTask(16,"Changed","","Study",Priority::Urgent));
        assert(copy.find(16)->getTitle()=="Changed" && list.find(16)->getTitle()=="Task");
        assert(copy.removeTask(16)); verify(copy); verify(list);
        assert(list.find(16));
        SinglyLinkedList empty;
        copy.swap(empty); verify(copy); verify(empty);
    }
    verify(list);
    std::cout << "PASS deep copy, independent task pointers, live update, removal and swap\n";
    AppState s; History history;
    auto create=[&](const char* title){int id=0;assert(history.perform(s,"Create",[&]{id=s.createTask(title,"","Study",Priority::High,"2026-12-01");return id!=0;}));return id;};
    const int a=create("A"),b=create("B"); verify(s.tasks);
    assert(history.perform(s,"Delete",[&]{return s.deleteTask(a);})); verify(s.tasks); assert(!s.tasks.find(a));
    assert(history.undo(s)); verify(s.tasks); assert(s.tasks.find(a));
    assert(history.redo(s)); verify(s.tasks); assert(!s.tasks.find(a));
    assert(history.undo(s)); verify(s.tasks);
    assert(history.perform(s,"Complete",[&]{return s.completeTask(b);})); verify(s.tasks);
    assert(s.tasks.find(b)->getStatus()==TaskStatus::Completed);
    assert(history.undo(s)); verify(s.tasks); assert(s.tasks.find(b)->getStatus()==TaskStatus::Pending);
    assert(s.recurring.enable(a,s.tasks,"2026-12-01"));
    assert(s.generateRecurring("2026-12-02")==1); verify(s.tasks);
    assert(s.tasks.find(3) && s.tasks.find(3)->getRecurringSourceId()==a);
    assert(s.generateRecurring("2026-12-02")==0); verify(s.tasks);
    std::cout << "PASS application create/delete/complete, undo/redo and recurring generation\n";
    // Randomized deletion order against a set oracle, with stable task pointers.
    std::mt19937 rng(1313);
    SinglyLinkedList randomList; std::set<int> expected;
    for(int i=1;i<=200;++i){assert(randomList.addTask("R","","Study",Priority::Low)==i);expected.insert(i);}
    randomList.rebalanceTree();
    for(int i=0;i<400;++i){int id=1+rng()%200;bool existed=expected.erase(id)!=0;assert(randomList.removeTask(id)==existed);verify(randomList);assert(randomList.tree().size()==expected.size());}
    std::cout << "PASS 400 randomized deletions against independent reference set\n";
    std::cout << "All 7 BST test groups passed.\n";
}
