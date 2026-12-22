#ifndef DOCTOR_H
#define DOCTOR_H
#include "Person.h"
class Doctor : public Person {
    std::string specialization;
public:
    Doctor() = default;
    Doctor(int id, std::string name, int age, std::string specialization);
    std::string getSpecialization() const;
    std::string role() const override;
    std::string toCSV() const override;
    static Doctor fromCSV(const std::string& line);
};
#endif
