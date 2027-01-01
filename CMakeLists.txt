cmake_minimum_required(VERSION 3.25)
project(reeot_camera LANGUAGES C CXX)

set(REEOT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../reeot-ssse" CACHE PATH "The source of the game")

add_subdirectory("${REEOT_DIR}/modding" modding)

# The mod.toml of the finished mod has no comments
set(manifest "${CMAKE_BINARY_DIR}/mod.toml")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS content/mod.toml)
file(READ content/mod.toml text)
string(REGEX REPLACE "\n[ \t]*#[^\n]*" "" text "\n${text}")
string(STRIP "${text}" text)
file(CONFIGURE OUTPUT "${manifest}" CONTENT "@text@\n" @ONLY)

# The code of the mod -> reeot_camera.pkz
add_executable(camera src/main.cpp)
target_link_libraries(camera PRIVATE pkzlib)

reeot_add_mod(
  reeot_camera
  SOURCES
    src/settings.cpp
    src/controls.cpp
    src/walls.cpp
    src/machine.cpp
    src/game_camera.cpp
    src/choice.cpp
    src/arm.cpp
    src/eyes.cpp
    src/lock.cpp
    src/attacks.cpp
    src/close_up.cpp
    src/view.cpp
    src/waiting.cpp
    src/rig.cpp
    src/scene.cpp
    src/still.cpp
    src/clip_names.cpp
    src/player.cpp
    src/tracker.cpp
    src/view_panel.cpp
    src/display.cpp
    src/screen.cpp
    src/hooks.cpp
  EXTRA "${manifest}" .
  PACK camera
)