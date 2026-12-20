cmake_minimum_required(VERSION 3.16)

project(EscapeX
    VERSION 1.0.0
    DESCRIPTION "EscapeX - Interactive Escape Room & Data Structures Visualizer"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ESCAPEX_BUILD_GUI   "Build the Qt 6 desktop application" ON)
option(ESCAPEX_BUILD_TESTS "Build the console unit tests" ON)
option(ESCAPEX_BUILD_GUI_SMOKE_TEST "Build the GUI smoke test (renders every screen to PNG)" OFF)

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
    Game/CorruptedRecords.h
    Game/CorruptedRecords.cpp
    Algorithms/Sorting.h
    Localization/I18n.h
    Localization/I18n.cpp
    Localization/TranslationTable.h
    Localization/Translations.cpp
)
target_include_directories(EscapeXCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# ----------------------------------------------------------------------------
#  Qt 6 Widgets application
# ----------------------------------------------------------------------------
if(ESCAPEX_BUILD_GUI)
    find_package(Qt6 REQUIRED COMPONENTS Widgets)
    if(COMMAND qt_standard_project_setup)    # Qt >= 6.3
        qt_standard_project_setup()          # enables AUTOMOC / AUTOUIC
    else()
        set(CMAKE_AUTOMOC ON)
        set(CMAKE_AUTOUIC ON)
    endif()
    set(CMAKE_AUTORCC ON)

    set(ESCAPEX_GUI_SOURCES
        GUI/Theme.h
        GUI/Tr.h
        GUI/SortingWidget.h
        GUI/SortingWidget.cpp
        GUI/DsCanvas.h
        GUI/DsCanvas.cpp
        GUI/RoomScene.h
        GUI/RoomScene.cpp
        GUI/GameWindow.h
        GUI/GameWindow.cpp
        GUI/VisualizerWindow.h
        GUI/VisualizerWindow.cpp
        GUI/MainWindow.h
        GUI/MainWindow.cpp
        Resources/resources.qrc
    )

    qt_add_executable(EscapeX main.cpp ${ESCAPEX_GUI_SOURCES})
    target_link_libraries(EscapeX PRIVATE EscapeXCore Qt6::Widgets)
    set_target_properties(EscapeX PROPERTIES
        WIN32_EXECUTABLE ON          # no console window on Windows
        MACOSX_BUNDLE ON)

    if(ESCAPEX_BUILD_GUI_SMOKE_TEST)
        qt_add_executable(GuiSmokeTest Tests/GuiSmokeTest.cpp ${ESCAPEX_GUI_SOURCES})
        target_link_libraries(GuiSmokeTest PRIVATE EscapeXCore Qt6::Widgets)
    endif()
endif()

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

    add_executable(SortingTests Tests/SortingTests.cpp Tests/TestFramework.h)
    target_link_libraries(SortingTests PRIVATE EscapeXCore)
    add_test(NAME SortingTests COMMAND SortingTests)

    # One main that runs EVERY test (normal + edge cases) - used in the demo video.
    add_executable(AllTests
        Tests/AllTests.cpp
        Tests/DataStructureTests.cpp
        Tests/SortingTests.cpp
        Tests/GameTests.cpp
        Tests/TestFramework.h)
    target_compile_definitions(AllTests PRIVATE ESCAPEX_ALL_TESTS)
    target_link_libraries(AllTests PRIVATE EscapeXCore)
    add_test(NAME AllTests COMMAND AllTests)
endif()
