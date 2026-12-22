# Codex instructions

You are maintaining a beginner-friendly CSC211 Hospital Management System in C++17. Preserve the simple console workflow, CSV persistence, and existing OOP design.

The dashboard includes a `DSA Lab Demonstrations` option. `src/DataStructures.cpp` demonstrates the full set of major topics listed in the CSC211 lab manual: static array list; singly, doubly and circular linked lists; stack; queue; BST; AVL; max heap/priority queue; graph adjacency matrix; BFS; DFS; Dijkstra; Prim MST; linear search; binary search; hashing with separate chaining; Bubble, Selection, Insertion and Merge Sort. Do not remove these.

Keep each algorithm readable and commented for a student viva. Use manual implementations rather than replacing the algorithms with STL sort/search/tree/graph helpers. Keep CSV files for patients, doctors and appointments. Compile with: `g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/main.cpp src/Person.cpp src/Patient.cpp src/Doctor.cpp src/Appointment.cpp src/Hospital.cpp src/DataStructures.cpp -o hospital`. Run tests after changes and fix all compiler warnings.
