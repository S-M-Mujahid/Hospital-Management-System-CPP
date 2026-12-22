# Hospital Management System (C++17)

A console-based Hospital Management System developed as a Software Engineering semester project. It manages patients, doctors, appointments, medical history, emergency triage, and hospital department routes. Records are stored persistently using CSV files in the `data/` directory.

Default local login: `admin` / `admin123`.

## Features

- Login and dashboard with exit options
- Patient and doctor record creation, listing, searching, updating, and deletion; patient records can be inserted at the beginning, end, or around a selected patient
- Appointment booking, browsing, previous/next navigation, deletion, and a first-in-first-out waiting queue
- Patient medical history with forward and reverse viewing and first, last, or date-based deletion
- Emergency triage ordered by severity
- Hospital department traversal and route calculations
- CSV persistence for patients, doctors, appointments, and medical history
- Input validation, bounded record lists, recent-change viewing, and an array stack for undoing recent additions

## Data structures and algorithms

| Concept | Hospital use |
|---|---|
| Fixed arrays | Bounded patient, doctor, and appointment records |
| Singly linked list | Patient medical history entries |
| Doubly linked list | Previous/next appointment navigation |
| Circular linked list | Rotating doctor duty assignments; the last node points back to the first |
| Array stack | Undo the latest add operation |
| Circular array queue | Normal appointment waiting list |
| Binary search tree and AVL tree | Patient ID lookup |
| Array max heap | Emergency triage by severity, with priority display and extraction |
| Open-addressed hash table | Patient ID index with linear probing |
| Linear search | Patient name and doctor text searches |
| Binary search | Patient ID lookup over a manually sorted ID array |
| Bubble, selection, insertion, and merge sort | Sorting patient records by name |
| Adjacency matrix, array queue BFS, and array stack DFS | Hospital department connections and traversal |
| Dijkstra's algorithm | Shortest weighted department route |
| Prim's algorithm | Minimum spanning connections between departments |

## Object-oriented design

`Person` is an abstract base class. `Patient` and `Doctor` inherit its shared identity fields and implement virtual role and CSV methods. `Hospital` encapsulates fixed-capacity record arrays and coordinates relationships between records. Manual hash, queue, heap, and circular-list implementations are in `include/ManualDataStructures.h` and `src/ManualDataStructures.cpp`.

## Build and run

### Direct C++17 build

```sh
g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/main.cpp src/Person.cpp src/Patient.cpp src/Doctor.cpp src/Appointment.cpp src/ManualDataStructures.cpp src/Hospital.cpp -o hospital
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

CTest runs manual structure tests for hash collisions and table capacity, queue capacity and FIFO order, equal-priority and full heap operations, and circular-list traversal/deletion. On Windows it also runs hospital integration tests for all four AVL insertion rotations, input validation, record relationships and capacities, list insertion/deletion, CSV preservation, graph traversal, triage, login/EOF behavior, and undo-stack overflow. To run that suite directly, use `powershell -NoProfile -ExecutionPolicy Bypass -File tests/reliability_tests.ps1 -Executable build/hospital.exe -ProjectRoot .`.

## Project structure

```text
include/       C++ class and application headers
src/           Application implementation and entry point
tests/         Manual data structure and hospital integration tests
data/          CSV records used by the application
.vscode/       Build task and launch configuration
CMakeLists.txt CMake build definition
README.md      Project documentation
```
