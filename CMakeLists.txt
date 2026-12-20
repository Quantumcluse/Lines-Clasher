cmake_minimum_required(VERSION 3.24)
project(LinesClasher VERSION 1.0.0 LANGUAGES CXX)

option(CLASHER_BUILD_TESTS "Build the test suite" ON)
option(CLASHER_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# Uses an installed SFML 3 if there is one; otherwise downloads and builds it.
include(FetchContent)
set(BUILD_SHARED_LIBS OFF)
set(SFML_BUILD_NETWORK OFF)
FetchContent_Declare(SFML
  GIT_REPOSITORY https://github.com/SFML/SFML.git
  GIT_TAG 3.1.0
  GIT_SHALLOW ON
  EXCLUDE_FROM_ALL
  SYSTEM
  FIND_PACKAGE_ARGS 3 COMPONENTS Graphics Audio)
FetchContent_MakeAvailable(SFML)

add_library(clasher_options INTERFACE)
target_include_directories(clasher_options INTERFACE src)
if(MSVC)
  target_compile_options(clasher_options INTERFACE /W4 /utf-8 $<$<BOOL:${CLASHER_WARNINGS_AS_ERRORS}>:/WX>)
else()
  target_compile_options(clasher_options INTERFACE -Wall -Wextra -Wpedantic -Wshadow
    $<$<BOOL:${CLASHER_WARNINGS_AS_ERRORS}>:-Werror>)
endif()

# Rules and computer player: plain C++, no SFML.
add_library(clasher_game STATIC src/game/Bot.cpp src/game/Grid.cpp src/game/Round.cpp)
target_link_libraries(clasher_game PUBLIC clasher_options)

add_library(clasher_ui STATIC src/ui/Assets.cpp src/ui/Game.cpp)
target_link_libraries(clasher_ui PUBLIC clasher_game SFML::Graphics SFML::Audio)

add_executable(lines_clasher src/main.cpp)
target_link_libraries(lines_clasher PRIVATE clasher_ui)
if(WIN32)
  enable_language(RC)
  target_sources(lines_clasher PRIVATE assets/icon.rc)
endif()
add_custom_command(TARGET lines_clasher POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:lines_clasher>/assets
  COMMENT "Copying assets next to the game")

add_executable(lines_clasher_capture tools/capture.cpp)
target_link_libraries(lines_clasher_capture PRIVATE clasher_ui)

if(CLASHER_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
