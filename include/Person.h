#ifndef PERSON_H
#define PERSON_H
#include <string>

// Abstraction + inheritance: common fields and a virtual interface.
class Person {
protected:
    int id{};
    std::string name;
    int age{};
public:
    Person() = default;
    Person(int id, std::string name, int age);
    virtual ~Person() = default;
    int getId() const;
    std::string getName() const;
    int getAge() const;
    virtual std::string role() const = 0;
    virtual std::string toCSV() const = 0;
};
#endif
