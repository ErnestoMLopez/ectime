cmake_minimum_required(VERSION 3.29)

project(ectime C CXX)

set(LIB_NAME "ectime" CACHE STRING "Library name")
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(ENABLE_TESTS "Build Google Test suite" OFF)
option(ENABLE_SANITIZERS "Sanitize tests" OFF)

include(CMakeDependentOption)
cmake_dependent_option(ENABLE_COVERAGE "Add coverage instrumentation" ON "ENABLE_TESTS;NOT ENABLE_SANITIZERS" OFF)

if(ENABLE_SANITIZERS)
  set(SANITIZE_FLAGS -fsanitize=address,undefined -fno-omit-frame-pointer)
endif()

if(ENABLE_COVERAGE)
    set(COVERAGE_FLAGS --coverage -fcondition-coverage -fprofile-abs-path -O0)
endif()

set(LIB_CFLAGS -Wall -Wextra -Wpedantic -g)

find_program(MOLD_PROGRAM mold)
if(MOLD_PROGRAM)
    set(CMAKE_LINKER_TYPE MOLD)
    message(STATUS "Using the mold linker")
endif()

file(GLOB LIB_SOURCES CONFIGURE_DEPENDS src/*.c)

add_library(${LIB_NAME} STATIC ${LIB_SOURCES})
target_include_directories(${LIB_NAME} PUBLIC include)
target_compile_options(${LIB_NAME} PRIVATE ${LIB_CFLAGS} ${COVERAGE_FLAGS})

if(ENABLE_TESTS)
  enable_testing()
  find_package(GTest REQUIRED)

  file(GLOB TEST_SOURCES CONFIGURE_DEPENDS test/*.cpp)
  add_executable(${LIB_NAME}_tests ${TEST_SOURCES})
  target_link_libraries(${LIB_NAME}_tests PRIVATE
    ${LIB_NAME} GTest::gtest_main)
  target_compile_options(${LIB_NAME}_tests PRIVATE
      ${LIB_CFLAGS} ${SANITIZE_FLAGS} -D_FORTIFY_SOURCE=0)
  target_link_options(${LIB_NAME}_tests PRIVATE ${SANITIZE_FLAGS} ${COVERAGE_FLAGS})
  target_precompile_headers(${LIB_NAME}_tests PRIVATE <gtest/gtest.h>)
  
  include(GoogleTest)
  gtest_discover_tests(${LIB_NAME}_tests)

  if(ENABLE_COVERAGE)
    find_program(GCOVR_PROGRAM gcovr)
    if(NOT GCOVR_PROGRAM)
      message(FATAL_ERROR "gcovr not found")
    endif()

    target_compile_definitions(${LIB_NAME}_tests PRIVATE GCOV_ENABLED)
    add_custom_target(
      coverage-report
      COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/coverage
      COMMAND ${GCOVR_PROGRAM} -r ${CMAKE_SOURCE_DIR}
              --html --html-nested -o coverage/index.html
              --json-summary-pretty --json-summary coverage/summary.json
      COMMAND ${CMAKE_COMMAND}
              -DSUMMARY_FILE=coverage/summary.json
              -DOUTPUT_FILE=coverage/badge.json
              -P ${CMAKE_SOURCE_DIR}/cmake/CoverageBadge.cmake
      WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
      DEPENDS ${LIB_NAME}_tests
      COMMENT "Generating coverage report from test coverage data"
    )
  endif()
endif()
