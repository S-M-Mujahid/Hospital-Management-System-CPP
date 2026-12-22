#include "Appointment.h"
#include <sstream>
Appointment::Appointment(int i,int p,int d,std::string dt,std::string r):id(i),patientId(p),doctorId(d),date(std::move(dt)),reason(std::move(r)){}
int Appointment::getId() const { return id; }
std::string Appointment::toCSV() const { std::ostringstream o; o<<id<<','<<patientId<<','<<doctorId<<','<<date<<','<<reason; return o.str(); }
Appointment Appointment::fromCSV(const std::string& line) {
    std::stringstream s(line); std::string x[5]; for(auto& v:x) if(!std::getline(s,v,',')) return {};
    try { return Appointment(std::stoi(x[0]),std::stoi(x[1]),std::stoi(x[2]),x[3],x[4]); } catch(...) { return {}; }
}
