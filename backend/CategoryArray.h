#pragma once
#include <string>
class CategoryArray {
private:
    static constexpr int CAPACITY = 20;
    std::string categories[CAPACITY];
    int count;
public:
    CategoryArray();
    int size() const;
    bool isFull() const;
    std::string getCategory(int index) const;
    int findCategory(const std::string& name) const;
    bool addCategory(const std::string& name);
    bool removeCategory(int index);
};
