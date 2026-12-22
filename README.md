# Hospital Management System (C++17)

A beginner-friendly console semester project for managing patients, doctors, appointments, medical history, emergency triage, and department routes. Records persist as CSV files in `data/`. Demo login: `admin` / `admin123`.

## Build and run

```sh
g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/main.cpp src/Person.cpp src/Patient.cpp src/Doctor.cpp src/Appointment.cpp src/Hospital.cpp src/DataStructures.cpp -o hospital
./hospital
```

Alternatively, use CMake 3.16+ (`cmake -S . -B build`, `cmake --build build`). Run from the project root so the relative `data/` directory is used.

## Features

- Login and dashboard with exit/back choices
- Patient and doctor add, view, search, update, and delete; patient ID and name lookup
- Appointment booking, browsing/navigation, and first-in-first-out waiting queue
- Patient visit history, emergency triage by severity, and department navigation
- CSV persistence in `data/patients.csv`, `data/doctors.csv`, `data/appointments.csv`, and `data/history.csv`
- Input range checks, required text checks, and bounded array-backed record lists
- Add-operation undo stack for patient, doctor, and appointment additions

## DSA in hospital workflows

| Concept | Hospital use |
|---|---|
| Static array list | Bounded patient, doctor, and appointment records |
| Singly linked list | Patient medical history entries |
| Doubly linked list | Previous/next appointment navigation |
| Circular list | Rotating doctor duty assignments |
| Stack | Undo the latest add operation |
| Queue | Normal patient waiting list |
| BST / AVL / binary search | Patient ID index and lookup |
| Heap / priority queue | Emergency triage, highest severity first |
| Hashing | Patient ID index for fast lookup |
| Linear search | Patient name and doctor text searches |
| Bubble, selection, insertion, merge sort | Patient records can be sorted by name |
| Adjacency matrix, BFS, DFS | Connected hospital department traversal |
| Dijkstra | Shortest weighted department route |
| Prim | Minimum-weight department connection plan |

## OOP

`Person` is an abstract base class. `Patient` and `Doctor` inherit its shared identity fields and implement virtual role/CSV methods. `Hospital` encapsulates records and coordinates relationships between patients, doctors, appointments, histories, and operational structures.

This project is an educational demo. Its sample login is not suitable for real patient data.
