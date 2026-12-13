#include "CategoryArray.h"
static std::string trim(const std::string& text) {
    const auto first = text.find_first_not_of(" \t");
    if (first == std::string::npos) return "";
    const auto last = text.find_last_not_of(" \t");
    return text.substr(first, last - first + 1);
}
CategoryArray::CategoryArray() : count(0) {
    addCategory("General"); addCategory("University"); addCategory("Personal");
    addCategory("Work"); addCategory("Study"); addCategory("Other");
}
int CategoryArray::size() const { return count; }
bool CategoryArray::isFull() const { return count == CAPACITY; }
std::string CategoryArray::getCategory(int index) const {
    if (index < 0 || index >= count) return "";
    return categories[index];
}
int CategoryArray::findCategory(const std::string& name) const {
    const auto target = trim(name);
    for (int i = 0; i < count; ++i) if (categories[i] == target) return i;
    return -1;
}
bool CategoryArray::addCategory(const std::string& name) {
    const auto clean = trim(name);
    if (clean.empty() || isFull() || findCategory(clean) != -1) return false;
    categories[count++] = clean;
    return true;
}
bool CategoryArray::removeCategory(int index) {
    if (index <= 0 || index >= count) return false;
    for (int i = index; i < count - 1; ++i) categories[i] = categories[i + 1];
    categories[--count].clear();
    return true;
}
