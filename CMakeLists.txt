cmake_minimum_required(VERSION 3.23)
project(smart_engine CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Threads REQUIRED)

add_library(engine STATIC
        engine/ecs/world.cpp
        engine/map/entity_description.cpp
        engine/map/map.cpp
        engine/systems/movement.cpp
        engine/simulation/simulation.cpp
        engine/geometry/collision.cpp
        engine/runtime/runtime.cpp
        engine/systems/differential_drive.cpp
)

target_link_libraries(engine PUBLIC Threads::Threads)

target_include_directories(engine PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/engine"
)

add_executable(world_tests tests/world_tests.cpp)
target_link_libraries(world_tests PRIVATE engine)

add_executable(map_tests tests/map_tests.cpp)
target_link_libraries(map_tests PRIVATE engine)

add_executable(collision_tests tests/collision_tests.cpp)
target_link_libraries(collision_tests PRIVATE engine)

add_executable(finish_tests
        tests/finish_tests.cpp game/finish.cpp game/level.cpp game/map.cpp engine/renderer/snapshots.cpp
)
target_link_libraries(finish_tests PRIVATE engine)

add_executable(robot_tests
        tests/robot_tests.cpp
        game/control.cpp
        game/finish.cpp
        game/level.cpp
        game/map.cpp
        game/lidar.cpp
        game/robot_visuals.cpp
        game/observation.cpp
        engine/renderer/snapshots.cpp
)
target_link_libraries(robot_tests PRIVATE engine)

add_library(robot_environment STATIC
        game/environment.cpp
        game/control.cpp
        game/finish.cpp
        game/level.cpp
        game/map.cpp
        game/lidar.cpp
        game/robot_visuals.cpp
        game/observation.cpp
)
target_link_libraries(robot_environment PUBLIC engine)

add_executable(robot_headless game/headless.cpp)
target_link_libraries(robot_headless PRIVATE robot_environment)

add_executable(environment_tests tests/environment_tests.cpp engine/renderer/snapshots.cpp)
target_link_libraries(environment_tests PRIVATE robot_environment)

foreach(target engine world_tests map_tests collision_tests finish_tests robot_tests
        robot_environment robot_headless environment_tests)
    target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic
    )
endforeach()

enable_testing()
foreach(target world_tests map_tests collision_tests finish_tests robot_tests environment_tests)
    add_test(NAME ${target} COMMAND ${target})
endforeach()

option(SMART_ENGINE_BUILD_GAME "Build the SDL application" ON)

if(SMART_ENGINE_BUILD_GAME)
    if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/external/SDL/CMakeLists.txt")
        message(FATAL_ERROR
                "SDL submodule is missing. Run: git submodule update --init --recursive")
    endif()

    add_subdirectory(external/SDL EXCLUDE_FROM_ALL)

    add_library(engine_graphics STATIC
            engine/assets/assets.cpp
            engine/assets/textures.cpp
            engine/platform/platform.cpp
            engine/renderer/renderer.cpp
            engine/renderer/snapshots.cpp
    )
    target_link_libraries(engine_graphics PUBLIC engine PRIVATE SDL3::SDL3)
    target_compile_options(engine_graphics PRIVATE -Wall -Wextra -Wpedantic)

    add_executable(robot_game game/main.cpp game/assets.cpp)
    target_link_libraries(robot_game PRIVATE robot_environment engine_graphics SDL3::SDL3 Threads::Threads)
    target_compile_options(robot_game PRIVATE -Wall -Wextra -Wpedantic)
    add_custom_target(copy_game_assets ALL
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                    "${CMAKE_CURRENT_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:robot_game>/assets"
    )
    add_dependencies(robot_game copy_game_assets)

    add_executable(assets_tests tests/assets_tests.cpp game/assets.cpp)
    target_link_libraries(assets_tests PRIVATE robot_environment engine_graphics SDL3::SDL3)
    target_compile_options(assets_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_dependencies(assets_tests copy_game_assets)
    add_test(NAME assets_tests COMMAND assets_tests)
    set_tests_properties(assets_tests PROPERTIES
            ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software"
    )
endif()
