cmake_minimum_required(VERSION 3.16)
project(TaskFlow VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.2 REQUIRED COMPONENTS Core Widgets)

add_library(taskflow_core
    src/models/task.cpp
    src/core/task_manager.cpp
    src/storage/task_storage.cpp
)
target_include_directories(taskflow_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(taskflow_core PUBLIC Qt6::Core)

add_executable(TaskFlow
    src/main.cpp
    src/gui/mainwindow.cpp
    src/gui/taskdialog.cpp
    src/gui/mainwindow.h
    src/gui/taskdialog.h
)
target_include_directories(TaskFlow PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(TaskFlow PRIVATE taskflow_core Qt6::Widgets)

option(TASKFLOW_BUILD_TESTS "Build TaskFlow tests" ON)
if(TASKFLOW_BUILD_TESTS)
    enable_testing()
    add_executable(taskflow_tests tests/test_taskflow.cpp)
    target_link_libraries(taskflow_tests PRIVATE taskflow_core)
    add_test(NAME TaskFlowCoreTests COMMAND taskflow_tests)
endif()
