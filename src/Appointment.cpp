#include "Appointment.h"
#include <sstream>
#include <limits>
#include <cctype>
Appointment::Appointment(int i,int p,int d,std::string dt,std::string r):id(i),patientId(p),doctorId(d),date(std::move(dt)),reason(std::move(r)){}
int Appointment::getId() const { return id; }
int Appointment::getPatientId() const { return patientId; }
int Appointment::getDoctorId() const { return doctorId; }
std::string Appointment::toCSV() const { std::ostringstream o; o<<id<<','<<patientId<<','<<doctorId<<','<<date<<','<<reason; return o.str(); }
Appointment Appointment::fromCSV(const std::string& line) {
    std::string clean=line;if(!clean.empty()&&clean.back()=='\r')clean.pop_back();std::stringstream s(clean); std::string x[5],extra; for(auto& v:x) if(!std::getline(s,v,',')) return {}; if(std::getline(s,extra,','))return {};
    try { std::size_t used0=0,used1=0,used2=0;for(char c:x[0])if(!std::isdigit(static_cast<unsigned char>(c)))return {};for(char c:x[1])if(!std::isdigit(static_cast<unsigned char>(c)))return {};for(char c:x[2])if(!std::isdigit(static_cast<unsigned char>(c)))return {};int id=std::stoi(x[0],&used0),patient=std::stoi(x[1],&used1),doctor=std::stoi(x[2],&used2);if(used0!=x[0].size()||used1!=x[1].size()||used2!=x[2].size()||id<=0||patient<=0||doctor<=0||x[3].size()!=10||x[3][4]!='-'||x[3][7]!='-'||x[4].empty()||x[4].size()>120)return {};for(std::size_t i=0;i<x[3].size();++i)if(i!=4&&i!=7&&!std::isdigit(static_cast<unsigned char>(x[3][i])))return {};int y=std::stoi(x[3].substr(0,4)),m=std::stoi(x[3].substr(5,2)),d=std::stoi(x[3].substr(8,2));if(y<1900||m<1||m>12)return {};const int days[]={31,28,31,30,31,30,31,31,30,31,30,31};int max=days[m-1];if(m==2&&((y%4==0&&y%100!=0)||y%400==0))max=29;if(d<1||d>max)return {};if(x[4].find_first_of("\r\n")!=std::string::npos)return {};return Appointment(id,patient,doctor,x[3],x[4]); } catch(...) { return {}; }
}
