cmake_minimum_required(VERSION 3.16)
project(BoardGamesGUI VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

qt_add_executable(BoardGamesGUI
    main.cpp
    Theme.h
    mainwindow.h mainwindow.cpp
    games/BoardGame_Framework.h
    games/numerical.h games/numerical.cpp
    games/Game13.h games/Game13.cpp
    games/SUS.h games/SUS.cpp
    games/FourInRow.h games/FourInRow.cpp
    games/Infinity_Game.h games/Infinity_Game.cpp
    games/Game3.h games/Game3.cpp
    games/Game4.h games/Game4.cpp
    games/Game8.h games/Game8.cpp
    games/Diamond.h games/Diamond.cpp
    games/Fourbyfour.h games/Fourbyfour.cpp
    games/Misere.h games/Misere.cpp
)

target_include_directories(BoardGamesGUI PRIVATE games)
target_link_libraries(BoardGamesGUI PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)
set_target_properties(BoardGamesGUI PROPERTIES
    WIN32_EXECUTABLE TRUE
)