cmake_minimum_required(VERSION 3.16)
project(ChessEngine LANGUAGES CXX)

add_executable(chess
    src/main.cpp
    src/cli.cpp
    src/position.cpp
    src/movegen.cpp
    src/notation.cpp
    src/search.cpp
    src/perft.cpp
)
target_include_directories(chess PRIVATE include)
target_compile_features(chess PRIVATE cxx_std_17)
set_target_properties(chess PROPERTIES CXX_EXTENSIONS OFF)
