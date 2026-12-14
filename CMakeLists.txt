cmake_minimum_required(VERSION 3.16)

project(EscapeX
    VERSION 1.0.0
    DESCRIPTION "EscapeX - Interactive Escape Room & Data Structures Visualizer"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ESCAPEX_BUILD_TESTS "Build the console unit tests" ON)

if(MSVC)
    add_compile_options(/W4 /permissive-)
else()
    add_compile_options(-Wall -Wextra -pedantic)
endif()

# ----------------------------------------------------------------------------
#  Core library: data structures + game logic (pure C++17, no Qt)
# ----------------------------------------------------------------------------
add_library(EscapeXCore STATIC
    DataStructures/Stack.h
    DataStructures/Queue.h
    DataStructures/LinkedList.h
    DataStructures/HashTable.h
    DataStructures/BinaryTree.h
    DataStructures/Graph.h
    Game/GameConfig.h
    Game/Player.h
    Game/Puzzle.h
    Game/Room.h
    Game/GameManager.h
    Game/GameManager.cpp
    Game/PuzzleManager.h
    Game/PuzzleManager.cpp
)
target_include_directories(EscapeXCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# ----------------------------------------------------------------------------
#  Tests (plain executables, registered with CTest)
# ----------------------------------------------------------------------------
if(ESCAPEX_BUILD_TESTS)
    enable_testing()

    add_executable(DataStructureTests Tests/DataStructureTests.cpp Tests/TestFramework.h)
    target_link_libraries(DataStructureTests PRIVATE EscapeXCore)
    add_test(NAME DataStructureTests COMMAND DataStructureTests)

    add_executable(GameTests Tests/GameTests.cpp Tests/TestFramework.h)
    target_link_libraries(GameTests PRIVATE EscapeXCore)
    add_test(NAME GameTests COMMAND GameTests)
endif()
