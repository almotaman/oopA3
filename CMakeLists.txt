cmake_minimum_required(VERSION 3.20)
project(oopA3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(oopA3
        main.cpp
        BoardGame_Framework.h
        XO_Game.h
        XO_Game.cpp
        Infinity_UI.h
        Infinity_UI.cpp
        NumericalUI.h
        NumericalUI.cpp
        InfinityBoard.h
        NumericalBoard.h

)