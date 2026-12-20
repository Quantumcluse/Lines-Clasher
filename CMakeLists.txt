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

include(FetchContent)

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

if(CLASHER_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
