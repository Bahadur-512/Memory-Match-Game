cmake_minimum_required(VERSION 3.16)
project(memory_match LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(SFML 3 REQUIRED COMPONENTS Graphics Audio)

add_executable(memory_match
    src/main.cpp
    src/Button.hpp
    src/Button.cpp
    src/RoundedRect.hpp
    src/Card.hpp
    src/Game.hpp
    src/Game.cpp
    src/Scoreboard.hpp
    src/Scoreboard.cpp
    src/AudioPack.hpp
    src/AudioPack.cpp
    src/UI.hpp
    src/UI.cpp
)

target_include_directories(memory_match PRIVATE src)
target_link_libraries(memory_match PRIVATE SFML::Graphics SFML::Audio)
