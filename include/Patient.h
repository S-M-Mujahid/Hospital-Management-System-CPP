#ifndef PATIENT_H
#define PATIENT_H
#include "Person.h"
class Patient : public Person {
    std::string disease;
    std::string phone;
public:
    Patient() = default;
    Patient(int id, std::string name, int age, std::string disease, std::string phone);
    std::string getDisease() const;
    std::string getPhone() const;
    std::string role() const override;
    std::string toCSV() const override;
    static Patient fromCSV(const std::string& line);
};
#endif
