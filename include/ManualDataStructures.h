#ifndef MANUAL_DATA_STRUCTURES_H
#define MANUAL_DATA_STRUCTURES_H

#include <string>

struct PatientHashEntry {
    int id;
    int recordIndex;
    int state; // 0 empty, 1 occupied, 2 deleted
};

class PatientHashTable {
    PatientHashEntry entries[1009];
public:
    PatientHashTable();
    void clear();
    bool insert(int id, int index);
    int find(int id) const;
    bool erase(int id);
};

class ManualIntQueue {
    int values[1000];
    int frontIndex;
    int rearIndex;
    int itemCount;
public:
    ManualIntQueue();
    bool enqueue(int value);
    bool dequeue(int& value);
    bool front(int& value) const;
    bool at(int position, int& value) const;
    bool empty() const;
    bool full() const;
    int size() const;
};

struct EmergencyRecord {
    int patientId;
    int severity;
    std::string reason;
};

class ManualEmergencyHeap {
    EmergencyRecord values[1000];
    int itemCount;
public:
    ManualEmergencyHeap();
    bool insert(const EmergencyRecord& value);
    bool top(EmergencyRecord& value) const;
    bool remove(EmergencyRecord& value);
    void display() const;
    bool empty() const;
    bool full() const;
    int size() const;
};

struct DutyDoctorNode {
    int doctorId;
    DutyDoctorNode* next;
};

class CircularDutyList {
    DutyDoctorNode* head;
    DutyDoctorNode* current;
    int itemCount;
public:
    CircularDutyList();
    ~CircularDutyList();
    bool insert(int id);
    bool erase(int id);
    bool next(int& id);
    bool contains(int id) const;
    bool empty() const;
    int size() const;
};

struct UndoRecord {
    char type;
    int id;
};

#endif
