cmake_minimum_required(VERSION 3.21)

project(FlyBird VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.9 REQUIRED COMPONENTS Widgets Multimedia)
find_package(Qt6 QUIET COMPONENTS Test)

set(FLYBIRD_CORE_SOURCES
    src/core/types.h
    src/core/geometry.h
    src/core/Bird.h
    src/core/Bird.cpp
    src/core/Letter.h
    src/core/Letter.cpp
    src/core/Mailbox.h
    src/core/Mailbox.cpp
    src/core/StaticObstacle.h
    src/core/StaticObstacle.cpp
    src/core/Wind.h
    src/core/Wind.cpp
    src/core/Level.h
    src/core/Level.cpp
    src/core/DeliveryTask.h
    src/core/DeliveryTask.cpp
    src/core/ScoreCounter.h
    src/core/ScoreCounter.cpp
    src/core/SaveData.h
    src/core/SaveData.cpp
    src/core/LevelRepository.h
    src/core/LevelRepository.cpp
    src/core/EasterEggManager.h
    src/core/EasterEggManager.cpp
    src/core/GameClock.h
    src/core/ResourceManager.h
    src/core/ResourceManager.cpp
    src/core/AudioManager.h
    src/core/AudioManager.cpp
)

add_library(FlyBirdCore STATIC ${FLYBIRD_CORE_SOURCES})
target_include_directories(FlyBirdCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(FlyBirdCore PUBLIC Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Multimedia)

add_executable(FlyBird WIN32
    src/main.cpp
    src/Game.h
    src/Game.cpp
    src/ui/HudWidget.h
    src/ui/HudWidget.cpp
    src/ui/Pages.h
    src/ui/Pages.cpp
    src/ui/BubbleWidget.h
    src/ui/BubbleWidget.cpp
    resources.qrc
    game.qrc
)
target_include_directories(FlyBird PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(FlyBird PRIVATE FlyBirdCore)
set_target_properties(FlyBird PROPERTIES WIN32_EXECUTABLE TRUE)

if(Qt6_VERSION VERSION_LESS 6.9)
    message(FATAL_ERROR "FlyBird 需要 Qt 6.9 或更新版本")
endif()

include(GNUInstallDirs)
install(TARGETS FlyBird RUNTIME DESTINATION .)

if(Qt6Test_FOUND)
    option(FLYBIRD_BUILD_TESTS "构建核心逻辑单元测试" ON)
    if(FLYBIRD_BUILD_TESTS)
        enable_testing()
        add_executable(FlyBirdTests
            tests/tst_core.cpp
            resources.qrc
            game.qrc
        )
        target_link_libraries(FlyBirdTests PRIVATE FlyBirdCore Qt6::Test)
        add_test(NAME FlyBirdTests COMMAND FlyBirdTests)
        # 构建目录若已由 windeployqt 部署过，本地 platforms/ 只含 qwindows；
        # 测试使用 offscreen，需显式指向 Qt 安装目录的插件。
        get_filename_component(_flybird_qt_root_for_tests "${Qt6_DIR}/../../.." ABSOLUTE)
        set_tests_properties(FlyBirdTests PROPERTIES ENVIRONMENT
            "QT_QPA_PLATFORM=offscreen;QT_QPA_PLATFORM_PLUGIN_PATH=${_flybird_qt_root_for_tests}/plugins/platforms")

        # 上游 M0 的资源冒烟测试：确认核心资源可从 Qt 资源系统读取。
        add_executable(FlyBirdSmokeTests
            tests/tst_smoke.cpp
            resources.qrc
        )
        target_link_libraries(FlyBirdSmokeTests PRIVATE Qt6::Test Qt6::Core)
        add_test(NAME FlyBirdSmokeTests COMMAND FlyBirdSmokeTests)
    endif()
endif()

# 可选的便携版打包：cmake --build . --target deploy
# 注意：部分 Windows 环境下 CMake 的 find_program(windeployqt) 会崩溃，
# 因此直接根据 Qt6_DIR 推导 windeployqt 路径。
if(WIN32)
    get_filename_component(_flybird_qt_prefix "${Qt6_DIR}/../../.." ABSOLUTE)
    set(WINDEPLOYQT_EXECUTABLE "${_flybird_qt_prefix}/bin/windeployqt.exe")
    if(EXISTS "${WINDEPLOYQT_EXECUTABLE}")
        add_custom_target(deploy
            COMMAND "${WINDEPLOYQT_EXECUTABLE}" --release --no-translations
                    "$<TARGET_FILE:FlyBird>"
            DEPENDS FlyBird
            COMMENT "使用 windeployqt 生成可独立运行的 FlyBird 目录"
        )
    endif()
endif()
