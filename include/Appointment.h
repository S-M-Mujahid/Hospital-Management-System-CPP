#ifndef APPOINTMENT_H
#define APPOINTMENT_H
#include <string>
class Appointment {
    int id{}, patientId{}, doctorId{};
    std::string date, reason;
public:
    Appointment() = default;
    Appointment(int id,int patientId,int doctorId,std::string date,std::string reason);
    int getId() const;
    int getPatientId() const;
    int getDoctorId() const;
    std::string toCSV() const;
    static Appointment fromCSV(const std::string& line);
};
#endif
