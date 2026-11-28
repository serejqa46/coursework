cmake_minimum_required(VERSION 3.20)
project(coursework CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(coursework
        main.cpp
        core/User.cpp
        core/Student.cpp
        core/Teacher.cpp
        core/Task.cpp
        core/FileManager.cpp
        core/TestEngine.cpp
        core/Exception.h
        core/Exception.cpp
        gui/MainWindow.h
        gui/MainWindow.cpp
        gui/MainWindow.ui
        gui/StudentView.h
        gui/StudentView.cpp
        gui/TeacherView.h
        gui/TeacherView.cpp
)

target_include_directories(coursework PRIVATE
        .
        core
        gui
)

target_link_libraries(coursework PRIVATE Qt6::Widgets)