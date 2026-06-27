cmake_minimum_required(VERSION 3.16)
project(proyecto2)

set(CMAKE_CXX_STANDARD 17)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

set(CMAKE_AUTOMOC ON)

set(SOURCES
    src/main.cpp
    src/MovieParser.cpp
    ui/MainWindow.cpp
    ui/RBTreeWidget.cpp
)

add_executable(proyecto2 ${SOURCES})

target_include_directories(proyecto2 PRIVATE src ui)

target_link_libraries(proyecto2 Qt6::Widgets)