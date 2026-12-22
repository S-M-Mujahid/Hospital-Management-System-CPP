#ifndef HOSPITAL_H
#define HOSPITAL_H
#include "Patient.h"
#include "Doctor.h"
#include "Appointment.h"
#include <vector>
#include <string>
#include <stack>
#include <queue>
#include <unordered_map>

// Fixed-capacity arrays make the record limit and array-based list visible.
template<class T, std::size_t N> class StaticList {
    T items[N]{}; std::size_t count{};
public:
    std::size_t size() const { return count; }
    T& operator[](std::size_t i) { return items[i]; }
    const T& operator[](std::size_t i) const { return items[i]; }
    bool push(const T& value) { if (count == N) return false; items[count++] = value; return true; }
    void erase(std::size_t i) { if (i >= count) return; for (auto j=i; j+1<count; ++j) items[j]=items[j+1]; --count; }
    void clear() { count=0; }
};

struct HistoryNode { std::string date, note; HistoryNode* next{}; HistoryNode(std::string d,std::string n):date(std::move(d)),note(std::move(n)){} };
struct AppointmentNode { Appointment value; AppointmentNode *prev{}, *next{}; explicit AppointmentNode(const Appointment& a):value(a){} };
struct Emergency { int patientId{}, severity{}; std::string reason; };
struct EmergencyCompare { bool operator()(const Emergency& a,const Emergency& b) const { return a.severity < b.severity; } };
// BST and AVL nodes index patient IDs independently of the display array.
struct PatientIdNode { int id{}, height{1}; PatientIdNode *left{}, *right{}; explicit PatientIdNode(int value):id(value){} };

class Hospital {
    StaticList<Patient, 500> patients;
    StaticList<Doctor, 200> doctors;
    StaticList<Appointment, 1000> appointments;
    std::unordered_map<int,std::size_t> patientHash;
    PatientIdNode* patientBst{};
    PatientIdNode* patientAvl{};
    std::unordered_map<int,HistoryNode*> history;
    AppointmentNode *appointmentHead{}, *appointmentTail{}, *currentAppointment{};
    std::vector<int> dutyDoctors; std::size_t dutyCursor{};
    std::stack<std::string> undoLog;
    std::queue<int> waitingQueue;
    std::priority_queue<Emergency,std::vector<Emergency>,EmergencyCompare> emergencies;
    const std::string dataDir = "data/";
    bool patientsWritable{true}, doctorsWritable{true}, appointmentsWritable{true}, historyWritable{true};
    bool login(); void loadData(); void rebuildIndexes(); void savePatients() const; void saveDoctors() const; void saveAppointments() const; void saveHistory() const;
    int nextPatientId() const; int nextDoctorId() const; int nextAppointmentId() const;
    void dashboard(); void patientMenu(); void doctorMenu(); void appointmentMenu(); void historyMenu(); void emergencyMenu(); void departmentMenu(); void undoLast();
    void searchPatient(); void sortPatients(); void sortDoctors(); void rebuildAppointmentList();
    void clearHistory();
    void clearPatientTrees();
    static PatientIdNode* bstInsert(PatientIdNode*,int);
    static bool bstContains(PatientIdNode*,int);
    static PatientIdNode* avlInsert(PatientIdNode*,int);
    static bool avlContains(PatientIdNode*,int);
public:
    Hospital() = default; ~Hospital(); void run();
};
#endif
