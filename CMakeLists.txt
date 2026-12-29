cmake_minimum_required(VERSION 4.1)
project(FIFA_game)

set(CMAKE_CXX_STANDARD 20)

add_executable(FIFA_game main.cpp
        player.h
        team.h
        match.h
        game.h
        data.h)
