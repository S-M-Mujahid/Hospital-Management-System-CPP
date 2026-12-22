#include "ManualDataStructures.h"
#include <iostream>

// The hash table uses linear probing. State 2 marks a removed slot so a
// search can continue through entries that were inserted after it.
PatientHashTable::PatientHashTable() {
    clear();
}

void PatientHashTable::clear() {
    for (int i = 0; i < 1009; ++i) {
        entries[i].id = 0;
        entries[i].recordIndex = -1;
        entries[i].state = 0;
    }
}

int PatientHashTable::find(int id) const {
    int start = id % 1009;
    for (int step = 0; step < 1009; ++step) {
        int slot = (start + step) % 1009;
        if (entries[slot].state == 0) return -1;
        if (entries[slot].state == 1 && entries[slot].id == id) {
            return entries[slot].recordIndex;
        }
    }
    return -1;
}

bool PatientHashTable::insert(int id, int index) {
    int start = id % 1009;
    int firstDeleted = -1;
    for (int step = 0; step < 1009; ++step) {
        int slot = (start + step) % 1009;
        if (entries[slot].state == 1 && entries[slot].id == id) {
            entries[slot].recordIndex = index;
            return true;
        }
        if (entries[slot].state == 2 && firstDeleted == -1) firstDeleted = slot;
        if (entries[slot].state == 0) {
            if (firstDeleted != -1) slot = firstDeleted;
            entries[slot].id = id;
            entries[slot].recordIndex = index;
            entries[slot].state = 1;
            return true;
        }
    }
    if (firstDeleted == -1) return false;
    entries[firstDeleted].id = id;
    entries[firstDeleted].recordIndex = index;
    entries[firstDeleted].state = 1;
    return true;
}

bool PatientHashTable::erase(int id) {
    int start = id % 1009;
    for (int step = 0; step < 1009; ++step) {
        int slot = (start + step) % 1009;
        if (entries[slot].state == 0) return false;
        if (entries[slot].state == 1 && entries[slot].id == id) {
            entries[slot].state = 2;
            entries[slot].recordIndex = -1;
            return true;
        }
    }
    return false;
}

ManualIntQueue::ManualIntQueue() : frontIndex(0), rearIndex(0), itemCount(0) {}

bool ManualIntQueue::enqueue(int value) {
    if (full()) return false;
    values[rearIndex] = value;
    rearIndex = (rearIndex + 1) % 1000;
    ++itemCount;
    return true;
}

bool ManualIntQueue::dequeue(int& value) {
    if (empty()) return false;
    value = values[frontIndex];
    frontIndex = (frontIndex + 1) % 1000;
    --itemCount;
    return true;
}

bool ManualIntQueue::front(int& value) const {
    if (empty()) return false;
    value = values[frontIndex];
    return true;
}

bool ManualIntQueue::at(int position, int& value) const {
    if (position < 0 || position >= itemCount) return false;
    value = values[(frontIndex + position) % 1000];
    return true;
}

bool ManualIntQueue::empty() const { return itemCount == 0; }
bool ManualIntQueue::full() const { return itemCount == 1000; }
int ManualIntQueue::size() const { return itemCount; }

ManualEmergencyHeap::ManualEmergencyHeap() : itemCount(0) {}

bool ManualEmergencyHeap::insert(const EmergencyRecord& value) {
    if (full()) return false;
    int index = itemCount++;
    while (index > 0) {
        int parent = (index - 1) / 2;
        if (values[parent].severity >= value.severity) break;
        values[index] = values[parent];
        index = parent;
    }
    values[index] = value;
    return true;
}

bool ManualEmergencyHeap::top(EmergencyRecord& value) const {
    if (empty()) return false;
    value = values[0];
    return true;
}

bool ManualEmergencyHeap::remove(EmergencyRecord& value) {
    if (empty()) return false;
    value = values[0];
    EmergencyRecord last = values[--itemCount];
    if (itemCount > 0) {
        int index = 0;
        while (index * 2 + 1 < itemCount) {
            int child = index * 2 + 1;
            if (child + 1 < itemCount &&
                values[child + 1].severity > values[child].severity) {
                ++child;
            }
            if (last.severity >= values[child].severity) break;
            values[index] = values[child];
            index = child;
        }
        values[index] = last;
    }
    return true;
}

void ManualEmergencyHeap::display() const {
    if (empty()) {
        std::cout << "No emergency patients.\n";
        return;
    }
    std::cout << "Emergency heap order:\n";
    for (int i = 0; i < itemCount; ++i) {
        std::cout << "Patient " << values[i].patientId << " severity "
                  << values[i].severity << " | " << values[i].reason << '\n';
    }
}

bool ManualEmergencyHeap::empty() const { return itemCount == 0; }
bool ManualEmergencyHeap::full() const { return itemCount == 1000; }
int ManualEmergencyHeap::size() const { return itemCount; }

CircularDutyList::CircularDutyList() : head(nullptr), current(nullptr), itemCount(0) {}

CircularDutyList::~CircularDutyList() {
    while (!empty()) {
        int id = 0;
        next(id);
        erase(id);
    }
}

bool CircularDutyList::insert(int id) {
    DutyDoctorNode* node = new DutyDoctorNode;
    node->doctorId = id;
    if (empty()) {
        head = current = node;
        node->next = node;
    } else {
        DutyDoctorNode* tail = head;
        while (tail->next != head) tail = tail->next;
        tail->next = node;
        node->next = head;
    }
    ++itemCount;
    return true;
}

bool CircularDutyList::erase(int id) {
    if (empty()) return false;
    DutyDoctorNode* node = head;
    DutyDoctorNode* previous = nullptr;
    do {
        if (node->doctorId == id) {
            if (itemCount == 1) {
                head = current = nullptr;
            } else {
                if (previous) {
                    previous->next = node->next;
                } else {
                    DutyDoctorNode* tail = head;
                    while (tail->next != head) tail = tail->next;
                    head = node->next;
                    tail->next = head;
                }
                if (current == node) current = node->next;
            }
            delete node;
            --itemCount;
            return true;
        }
        previous = node;
        node = node->next;
    } while (node != head);
    return false;
}

bool CircularDutyList::next(int& id) {
    if (!current) return false;
    id = current->doctorId;
    current = current->next;
    return true;
}

bool CircularDutyList::contains(int id) const {
    if (!head) return false;
    DutyDoctorNode* node = head;
    do {
        if (node->doctorId == id) return true;
        node = node->next;
    } while (node != head);
    return false;
}

bool CircularDutyList::empty() const { return head == nullptr; }
int CircularDutyList::size() const { return itemCount; }
