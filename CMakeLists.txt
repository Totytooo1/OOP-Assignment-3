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
    GameSession.h
    mainwindow.h mainwindow.cpp mainwindow.ui
    BoardGame_Framework.h
    numerical.h numerical.cpp
    Game13.h Game13.cpp
    SUS.h SUS.cpp
    FourInRow.h FourInRow.cpp
    Infinity_Game.h Infinity_Game.cpp
    Game3.h Game3.cpp
    Game4.h Game4.cpp
    Game8.h Game8.cpp
    Diamond.h Diamond.cpp
    Fourbyfour.h Fourbyfour.cpp
    Misere.h Misere.cpp
    dic.txt
)

target_include_directories(BoardGamesGUI PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(BoardGamesGUI PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)
set_target_properties(BoardGamesGUI PROPERTIES
    WIN32_EXECUTABLE TRUE
)

add_custom_command(TARGET BoardGamesGUI POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/dic.txt"
        "$<TARGET_FILE_DIR:BoardGamesGUI>/dic.txt"
)