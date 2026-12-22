cmake_minimum_required(VERSION 3.16)
project(HospitalManagementSystemCPP LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_executable(hospital
    src/main.cpp src/Person.cpp src/Patient.cpp src/Doctor.cpp
    src/Appointment.cpp src/Hospital.cpp)
target_include_directories(hospital PRIVATE include)
