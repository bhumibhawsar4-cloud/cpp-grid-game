cmake_minimum_required(VERSION 3.16)
project(cpp_grid_game LANGUAGES CXX)

find_package(Threads REQUIRED)
add_executable(grid-game main.cpp)
target_compile_features(grid-game PRIVATE cxx_std_17)
target_link_libraries(grid-game PRIVATE Threads::Threads)
