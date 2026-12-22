# Hospital Management System (C++17)

A console-based Hospital Management System developed as a Software Engineering semester project. It manages patients, doctors, appointments, medical history, emergency triage, and hospital department routes. Records are stored persistently using CSV files in the `data/` directory.

Default local login: `admin` / `admin123`.

## Features

- Login and dashboard with exit options
- Patient and doctor record creation, listing, searching, updating, and deletion
- Appointment booking, browsing, previous/next navigation, and a first-in-first-out waiting queue
- Patient medical history stored in `data/history.csv`
- Emergency triage ordered by severity
- Hospital department traversal and route calculations
- CSV persistence for patients, doctors, appointments, and medical history
- Input validation, bounded record lists, and an undo stack for recent additions

## Data structures and algorithms

| Concept | Hospital use |
|---|---|
| Static array list | Bounded patient, doctor, and appointment records |
| Singly linked list | Patient medical history entries |
| Doubly linked list | Previous/next appointment navigation |
| Circular linked list | Rotating doctor duty assignments |
| Stack | Undo the latest add operation |
| Queue | Normal appointment waiting list |
| Binary search tree and AVL tree | Patient ID lookup |
| Heap / priority queue | Emergency triage by severity |
| Hash table | Fast patient ID index |
| Linear search | Patient name and doctor text searches |
| Bubble, selection, insertion, and merge sort | Sorting patient records by name |
| Adjacency matrix, BFS, and DFS | Hospital department connections and traversal |
| Dijkstra's algorithm | Shortest weighted department route |
| Prim's algorithm | Minimum spanning connections between departments |

## Object-oriented design

`Person` is an abstract base class. `Patient` and `Doctor` inherit its shared identity fields and implement virtual role and CSV methods. `Hospital` encapsulates records and coordinates relationships between patients, doctors, appointments, histories, and operational data structures.

## Build and run

### Direct C++17 build

```sh
g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/main.cpp src/Person.cpp src/Patient.cpp src/Doctor.cpp src/Appointment.cpp src/Hospital.cpp -o hospital
./hospital
```

On Windows PowerShell, run the generated executable with `./hospital.exe`.

### CMake

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build -C Release --output-on-failure
```

Run the application from the project root so its relative `data/` paths resolve correctly.

The Windows CTest target runs the automated reliability integration suite. To run it directly, use `powershell -NoProfile -ExecutionPolicy Bypass -File tests/reliability_tests.ps1 -Executable build/hospital.exe -ProjectRoot .`.

## Project structure

```text
include/       C++ class and application headers
src/           Application implementation and entry point
data/          CSV records used by the application
.vscode/       Build task and launch configuration
CMakeLists.txt CMake build definition
README.md      Project documentation
```
