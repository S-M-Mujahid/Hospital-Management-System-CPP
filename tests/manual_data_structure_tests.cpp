#include "ManualDataStructures.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>

int main() {
    PatientHashTable hash;
    assert(hash.insert(1, 10));
    assert(hash.insert(1010, 20)); // Same initial slot as ID 1.
    assert(hash.find(1) == 10 && hash.find(1010) == 20);
    assert(hash.erase(1) && hash.find(1) == -1 && hash.find(1010) == 20);
    assert(hash.insert(2019, 30) && hash.find(2019) == 30);
    hash.clear();
    for (int i = 0; i < 1009; ++i) assert(hash.insert(i + 1, i));
    assert(!hash.insert(1010, 1010));
    assert(hash.find(1009) == 1008);

    ManualIntQueue queue;
    int value = -1;
    assert(queue.empty() && !queue.dequeue(value));
    for (int i = 0; i < 1000; ++i) assert(queue.enqueue(i));
    assert(queue.full() && !queue.enqueue(1000));
    assert(queue.front(value) && value == 0);
    for (int i = 0; i < 1000; ++i) { assert(queue.dequeue(value)); assert(value == i); }
    assert(queue.empty() && !queue.dequeue(value));

    ManualEmergencyHeap heap;
    EmergencyRecord first = {1, 3, "first"}, second = {2, 5, "high"}, equal = {3, 5, "equal"};
    assert(!heap.remove(first) && heap.insert(first) && heap.insert(second) && heap.insert(equal));
    EmergencyRecord result{};
    assert(heap.top(result));
    assert(result.severity == 5);
    assert(heap.remove(result) && result.severity == 5);
    assert(heap.remove(result) && result.severity == 5);
    assert(heap.remove(result) && result.severity == 3 && !heap.remove(result));
    for (int i = 0; i < 1000; ++i) { EmergencyRecord item = {i + 1, i % 5 + 1, "capacity"}; assert(heap.insert(item)); }
    assert(heap.full() && !heap.insert(first));

    CircularDutyList duty;
    int doctor = 0;
    assert(duty.empty() && !duty.next(doctor));
    assert(duty.insert(7) && duty.next(doctor) && doctor == 7);
    assert(duty.insert(8) && duty.insert(9));
    assert(duty.contains(8) && !duty.contains(10));
    assert(duty.next(doctor) && doctor == 7);
    assert(duty.next(doctor) && doctor == 8);
    assert(duty.next(doctor) && doctor == 9);
    assert(duty.erase(8) && duty.size() == 2);
    assert(duty.erase(7) && duty.erase(9) && duty.empty());
    assert(!duty.erase(9));
    return 0;
}
