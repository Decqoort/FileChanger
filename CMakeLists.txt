cmake_minimum_required(VERSION 3.5)

project(FileChanger VERSION 0.1 LANGUAGES CXX)

set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 COMPONENTS Widgets REQUIRED Core)
find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Widgets REQUIRED Core)

if(CMAKE_BUILD_TYPE STREQUAL Debug)
    add_definitions(-include QtDebug)
endif()

find_package(Threads REQUIRED)

set(PROJECT_HEADERS
        mainwindow.h
        filechanger.h
)

set(PROJECT_SOURCES
        mainwindow.cpp
        filechanger.cpp
)

set(PROJECT_FORMS
        mainwindow.ui
)

add_executable(FileChanger
    main.cpp
    ${PROJECT_HEADERS}
    ${PROJECT_SOURCES}
    ${PROJECT_FORMS}
)

target_link_libraries(FileChanger
    Qt${QT_VERSION_MAJOR}::Core
    Qt${QT_VERSION_MAJOR}::Widgets
    Threads::Threads
    )

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(FileChanger)
endif()
