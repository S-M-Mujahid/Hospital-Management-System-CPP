#include "Patient.h"
#include <sstream>
#include <cctype>
Patient::Patient(int value, std::string n, int a, std::string d, std::string p)
    : Person(value, std::move(n), a), disease(std::move(d)), phone(std::move(p)) {}
std::string Patient::getDisease() const { return disease; }
std::string Patient::getPhone() const { return phone; }
std::string Patient::role() const { return "Patient"; }
std::string Patient::toCSV() const { std::ostringstream o; o<<id<<','<<name<<','<<age<<','<<disease<<','<<phone; return o.str(); }
Patient Patient::fromCSV(const std::string& line) {
    std::string clean=line;if(!clean.empty()&&clean.back()=='\r')clean.pop_back();std::stringstream s(clean); std::string x[5],extra;
    for (auto& v:x) {
        if(!std::getline(s,v,',')) return {};
    }
    if(std::getline(s,extra,','))return {};
    try { std::size_t used0=0,used2=0;for(char c:x[0])if(!std::isdigit(static_cast<unsigned char>(c)))return {};for(char c:x[2])if(!std::isdigit(static_cast<unsigned char>(c)))return {};int id=std::stoi(x[0],&used0),age=std::stoi(x[2],&used2);if(used0!=x[0].size()||used2!=x[2].size()||id<=0||age<0||age>130||x[1].empty()||x[1].size()>120||x[3].empty()||x[3].size()>120||x[4].empty()||x[4].size()>120)return {};for(const auto& field:x)if(field.find_first_of("\r\n")!=std::string::npos)return {};return Patient(id,x[1],age,x[3],x[4]); } catch(...) { return {}; }
}
