cmake_minimum_required(VERSION 3.15)
project(EvolutionLab CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_executable(EvolutionLab
    src/main.cpp

    src/simulation/World.cpp
    src/simulation/Environment.cpp
    src/simulation/Simulation.cpp

    src/organisms/Organism.cpp
    src/organisms/Genome.cpp
    src/organisms/Species.cpp

    src/evolution/EvolutionManager.cpp
    src/evolution/Mutation.cpp
    src/evolution/Selection.cpp
    src/evolution/Reproduction.cpp

    src/statistics/Statistics.cpp

    src/data/Experiment.cpp
    src/data/SaveSystem.cpp
)

target_include_directories(EvolutionLab PRIVATE src)

# std::filesystem needs explicit linking on some older GCC toolchains.
if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_link_libraries(EvolutionLab PRIVATE stdc++fs)
endif()
