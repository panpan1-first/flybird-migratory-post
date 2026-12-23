cmake_minimum_required(VERSION 3.21)

project(FlyBird VERSION 1.3.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.9 REQUIRED COMPONENTS Widgets Multimedia Test)

set(FLYBIRD_CORE_SOURCES
    src/domain/Bird.cpp
    src/domain/Letter.cpp
    src/domain/DeliveryTask.cpp
    src/domain/Mailbox.cpp
    src/domain/StaticObstacle.cpp
    src/domain/Level.cpp
    src/domain/WindField.cpp
    src/domain/WindSource.cpp
    src/control/GameClock.cpp
    src/control/LevelRepository.cpp
    src/control/ScoreCounter.cpp
    src/control/SaveData.cpp
    src/control/EasterEggCatalog.cpp
    src/control/EasterEggManager.cpp
    src/storage/JsonFileStorage.cpp
)

add_library(FlyBirdCore STATIC ${FLYBIRD_CORE_SOURCES})
target_include_directories(FlyBirdCore PUBLIC src)
target_link_libraries(FlyBirdCore PUBLIC Qt6::Core)

set(FLYBIRD_SHELL_SOURCES
    src/control/Game.h
    src/control/Game.cpp
    src/presentation/GameUi.h
    src/presentation/GameUi.cpp
    src/presentation/ResourceManager.h
    src/presentation/ResourceManager.cpp
    src/presentation/AudioManager.h
    src/presentation/AudioManager.cpp
)

add_library(FlyBirdShell STATIC ${FLYBIRD_SHELL_SOURCES})
target_include_directories(FlyBirdShell PUBLIC src)
target_link_libraries(FlyBirdShell PUBLIC FlyBirdCore Qt6::Widgets Qt6::Multimedia)

qt_add_executable(FlyBird
    src/main.cpp
    resources.qrc
    levels.qrc
)
set_target_properties(FlyBird PROPERTIES WIN32_EXECUTABLE TRUE)
target_link_libraries(FlyBird PRIVATE FlyBirdShell Qt6::Multimedia)

enable_testing()

qt_add_executable(tst_smoke
    tests/tst_smoke.cpp
    resources.qrc
)
target_include_directories(tst_smoke PRIVATE src)
target_link_libraries(tst_smoke PRIVATE Qt6::Test Qt6::Core)
add_test(NAME tst_smoke COMMAND tst_smoke)

function(add_core_test test_name test_file)
    qt_add_executable(${test_name} ${test_file})
    target_link_libraries(${test_name} PRIVATE FlyBirdCore Qt6::Test)
    add_test(NAME ${test_name} COMMAND ${test_name})
endfunction()

add_core_test(tst_bird tests/tst_bird.cpp)
add_core_test(tst_letter tests/tst_letter.cpp)
add_core_test(tst_delivery tests/tst_delivery.cpp)
add_core_test(tst_collision tests/tst_collision.cpp)
add_core_test(tst_level tests/tst_level.cpp)
target_sources(tst_level PRIVATE levels.qrc)
add_core_test(tst_score tests/tst_score.cpp)
add_core_test(tst_clock tests/tst_clock.cpp)
add_core_test(tst_wind tests/tst_wind.cpp)
add_core_test(tst_save tests/tst_save.cpp)
add_core_test(tst_easter tests/tst_easter.cpp)

qt_add_executable(tst_audio
    tests/tst_audio.cpp
    resources.qrc
)
target_link_libraries(tst_audio PRIVATE FlyBirdShell Qt6::Test)
add_test(NAME tst_audio COMMAND tst_audio)

qt_add_executable(tst_game_ui
    tests/tst_game_ui.cpp
    resources.qrc
    levels.qrc
)
target_link_libraries(tst_game_ui PRIVATE FlyBirdShell Qt6::Test)
add_test(NAME tst_game_ui COMMAND tst_game_ui)
set_tests_properties(tst_game_ui PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

qt_add_executable(tst_game_flow
    tests/tst_game_flow.cpp
    resources.qrc
    tests/levels_test.qrc
)
target_link_libraries(tst_game_flow PRIVATE FlyBirdShell Qt6::Test)
add_test(NAME tst_game_flow COMMAND tst_game_flow)
set_tests_properties(tst_game_flow PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
