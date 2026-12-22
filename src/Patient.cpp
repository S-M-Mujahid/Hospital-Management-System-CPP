#include "Patient.h"
#include <sstream>
Patient::Patient(int value, std::string n, int a, std::string d, std::string p)
    : Person(value, std::move(n), a), disease(std::move(d)), phone(std::move(p)) {}
std::string Patient::getDisease() const { return disease; }
std::string Patient::role() const { return "Patient"; }
std::string Patient::toCSV() const { std::ostringstream o; o<<id<<','<<name<<','<<age<<','<<disease<<','<<phone; return o.str(); }
Patient Patient::fromCSV(const std::string& line) {
    std::stringstream s(line); std::string x[5];
    for (auto& v:x) if(!std::getline(s,v,',')) return {};
    try { return Patient(std::stoi(x[0]),x[1],std::stoi(x[2]),x[3],x[4]); } catch(...) { return {}; }
}
