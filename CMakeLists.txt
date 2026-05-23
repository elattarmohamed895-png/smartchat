cmake_minimum_required(VERSION 3.16)

project(SmartPDFChat VERSION 0.1 LANGUAGES CXX)

# Automatic handling of Qt-specific files
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 1. Find Qt6 components (Added Sql for user authentication)
find_package(Qt6 REQUIRED COMPONENTS Widgets Network Sql)

# 2. List of project source files

set(PROJECT_SOURCES
    main.cpp
    mainwindow.cpp
    mainwindow.h
    logindialog.cpp
    logindialog.h
    welcomewidget.cpp
    welcomewidget.h
    chatwidget.cpp
    chatwidget.h
    databasemanager.cpp
    databasemanager.h
    authwindow.cpp
    authwindow.h
    signupwidget.cpp
    signupwidget.h
    resources.qrc
)
# ...

# 3. Create the executable
qt_add_executable(SmartPDFChat
    ${PROJECT_SOURCES}
)

# 4. Link required Qt libraries
target_link_libraries(SmartPDFChat PRIVATE
    Qt6::Widgets
    Qt6::Network
    Qt6::Sql
)

# Window configuration for Windows and macOS
set_target_properties(SmartPDFChat PROPERTIES
    WIN32_EXECUTABLE ON
    MACOSX_BUNDLE ON
)
