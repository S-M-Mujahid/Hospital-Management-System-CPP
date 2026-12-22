#include "Person.h"
#include <utility>
Person::Person(int value, std::string n, int a) : id(value), name(std::move(n)), age(a) {}
int Person::getId() const { return id; }
std::string Person::getName() const { return name; }
int Person::getAge() const { return age; }
