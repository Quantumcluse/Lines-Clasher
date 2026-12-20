set(DOCTEST_WITH_TESTS OFF)
set(DOCTEST_NO_INSTALL ON)
FetchContent_Declare(doctest
  GIT_REPOSITORY https://github.com/doctest/doctest.git
  GIT_TAG v2.5.3
  GIT_SHALLOW ON
  SYSTEM)
FetchContent_MakeAvailable(doctest)

add_executable(clasher_tests main.cpp game_tests.cpp ui_tests.cpp)
target_link_libraries(clasher_tests PRIVATE clasher_ui doctest::doctest)
target_compile_definitions(clasher_tests PRIVATE CLASHER_ASSETS="${PROJECT_SOURCE_DIR}/assets")

foreach(suite rules bot ui)
  add_test(NAME ${suite} COMMAND clasher_tests --test-suite=${suite})
endforeach()
