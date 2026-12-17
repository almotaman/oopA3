cmake_minimum_required(VERSION 3.20)
project(oopA3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(GAME_SOURCES
        BoardGame_Framework.h
        XO_Game.h
        XO_Game.cpp
        SUS.h
        FourInRow.h
        FiveByFiveBoard.h
        FiveByFivePlayer.h
        FiveByFive_UI.h
        FiveByFive_UI.cpp
        WordBoard.h
        WordPlayer.h
        Word_UI.h
        Word_UI.cpp
        Misere_Game.h
        Misere_Game.cpp
        Diamond_Game.h
        Diamond_Game.cpp
        FourByFour_Game.h
        FourByFour_Game.cpp
        Pyramid_Game.h
        Pyramid_Game.cpp
        Memory_Game.h
        Memory_Game.cpp
        NumericalBoard.h
        NumericalUI.h
        NumericalUI.cpp
        InfinityBoard.h
        Infinity_UI.h
        Infinity_UI.cpp
)

add_executable(oopA3
        main.cpp
        ${GAME_SOURCES}
)

configure_file(${CMAKE_CURRENT_SOURCE_DIR}/dic.txt
               ${CMAKE_CURRENT_BINARY_DIR}/dic.txt COPYONLY)

if(WIN32)
    add_executable(oopA3_GUI WIN32
            BoardGames_Windows.cpp
            BoardGame_Framework.h
            XO_Game.h
            XO_Game.cpp
            SUS.h
            FourInRow.h
            FiveByFiveBoard.h
            FiveByFivePlayer.h
            WordBoard.h
            WordPlayer.h
            Misere_Game.h
            Misere_Game.cpp
            Diamond_Game.h
            Diamond_Game.cpp
            FourByFour_Game.h
            FourByFour_Game.cpp
            Pyramid_Game.h
            Pyramid_Game.cpp
            Memory_Game.h
            Memory_Game.cpp
            NumericalBoard.h
            InfinityBoard.h
    )
endif()