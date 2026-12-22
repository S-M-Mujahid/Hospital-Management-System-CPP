#ifndef HOSPITAL_H
#define HOSPITAL_H
#include "Patient.h"
#include "Doctor.h"
#include "Appointment.h"
#include "ManualDataStructures.h"
#include <string>

struct HistoryNode { int patientId{}; std::string date, note; HistoryNode* next{}; HistoryNode(std::string d,std::string n):date(std::move(d)),note(std::move(n)){} };
struct AppointmentNode { Appointment value; AppointmentNode *prev{}, *next{}; explicit AppointmentNode(const Appointment& a):value(a){} };
// BST and AVL nodes index patient IDs independently of the display array.
struct PatientIdNode { int id{}, height{1}; PatientIdNode *left{}, *right{}; explicit PatientIdNode(int value):id(value){} };

class Hospital {
    Patient patients[500]; std::size_t patientCount{};
    Doctor doctors[200]; std::size_t doctorCount{};
    Appointment appointments[1000]; std::size_t appointmentCount{};
    PatientHashTable patientHash;
    int patientIdsSorted[500]{};
    PatientIdNode* patientBst{};
    PatientIdNode* patientAvl{};
    HistoryNode* historyHead{};
    AppointmentNode *appointmentHead{}, *appointmentTail{}, *currentAppointment{};
    CircularDutyList dutyDoctors;
    UndoRecord undoLog[1000]{}; std::size_t undoTop{};
    ManualIntQueue waitingQueue;
    ManualEmergencyHeap emergencies;
    const std::string dataDir = "data/";
    bool patientsWritable{true}, doctorsWritable{true}, appointmentsWritable{true}, historyWritable{true};
    bool login(); void loadData(); void rebuildIndexes(); void savePatients() const; void saveDoctors() const; void saveAppointments() const; void saveHistory() const;
    int nextPatientId() const; int nextDoctorId() const; int nextAppointmentId() const;
    void dashboard(); void patientMenu(); void doctorMenu(); void appointmentMenu(); void historyMenu(); void emergencyMenu(); void departmentMenu(); void undoLast(); void viewUndoHistory() const;
    void searchPatient(); void sortPatients(); void sortDoctors(); void rebuildAppointmentList();
    void sortMerge(std::size_t, std::size_t, Patient[]);
    void clearHistory();
    void clearPatientTrees();
    bool pushUndo(char, int);
    bool doctorExists(int) const;
    bool binarySearchPatientId(int) const;
    static PatientIdNode* bstInsert(PatientIdNode*,int);
    static bool bstContains(PatientIdNode*,int);
    static PatientIdNode* avlInsert(PatientIdNode*,int);
    static bool avlContains(PatientIdNode*,int);
public:
    Hospital(); ~Hospital(); void run();
};
#endif
