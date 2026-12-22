#include "Doctor.h"
#include <sstream>
Doctor::Doctor(int value,std::string n,int a,std::string s):Person(value,std::move(n),a),specialization(std::move(s)){}
std::string Doctor::getSpecialization() const { return specialization; }
std::string Doctor::role() const { return "Doctor"; }
std::string Doctor::toCSV() const { std::ostringstream o; o<<id<<','<<name<<','<<age<<','<<specialization; return o.str(); }
Doctor Doctor::fromCSV(const std::string& line) {
    std::stringstream s(line); std::string x[4]; for(auto& v:x) if(!std::getline(s,v,',')) return {};
    try { return Doctor(std::stoi(x[0]),x[1],std::stoi(x[2]),x[3]); } catch(...) { return {}; }
}
