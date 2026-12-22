cmake_minimum_required(VERSION 3.16)
project(HospitalManagementSystemCPP LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_executable(hospital
    src/main.cpp src/Person.cpp src/Patient.cpp src/Doctor.cpp
    src/Appointment.cpp src/ManualDataStructures.cpp src/Hospital.cpp)
target_include_directories(hospital PRIVATE include)
add_executable(manual_data_structure_tests
    tests/manual_data_structure_tests.cpp src/ManualDataStructures.cpp)
target_include_directories(manual_data_structure_tests PRIVATE include)

include(CTest)
if(BUILD_TESTING)
    add_test(NAME manual_data_structures COMMAND manual_data_structure_tests)
    if(WIN32)
        find_program(POWERSHELL_EXECUTABLE NAMES powershell.exe powershell)
        if(POWERSHELL_EXECUTABLE)
            add_test(NAME hospital_reliability
                COMMAND "${POWERSHELL_EXECUTABLE}" -NoProfile -ExecutionPolicy Bypass
                    -File "${CMAKE_CURRENT_SOURCE_DIR}/tests/reliability_tests.ps1"
                    -Executable $<TARGET_FILE:hospital>
                    -ProjectRoot "${CMAKE_CURRENT_SOURCE_DIR}")
        endif()
    endif()
endif()
