cmake_minimum_required(VERSION 3.20)

project(
    AutomotiveDiagnosticLogAnalyzer
    VERSION 0.1.0
    DESCRIPTION "Command-line automotive diagnostic log analyzer"
    LANGUAGES CXX
)

# ---------------------------------------------------------------------------
# Global settings
# ---------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

option(DIAGNOSTICS_BUILD_TESTS "Build unit and component tests" ON)
option(DIAGNOSTICS_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
option(DIAGNOSTICS_ENABLE_SANITIZERS "Build with AddressSanitizer and UBSan" OFF)

# Compiler settings shared by every project target (not by third-party code).
add_library(diagnostics_compile_options INTERFACE)
target_compile_options(diagnostics_compile_options INTERFACE -Wall -Wextra -Wpedantic -Wshadow)
if(DIAGNOSTICS_WARNINGS_AS_ERRORS)
    target_compile_options(diagnostics_compile_options INTERFACE -Werror)
endif()
if(DIAGNOSTICS_ENABLE_SANITIZERS)
    target_compile_options(diagnostics_compile_options INTERFACE
        -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(diagnostics_compile_options INTERFACE -fsanitize=address,undefined)
endif()
# ---------------------------------------------------------------------------
# Libraries: one per module, so dependencies between modules are explicit.
# ---------------------------------------------------------------------------
add_library(diagnostics_core STATIC
    src/core/log_entry.cpp
    src/core/log_parser.cpp
    src/core/log_analyzer.cpp
)
target_include_directories(diagnostics_core PUBLIC include)
target_link_libraries(diagnostics_core PUBLIC diagnostics_compile_options)

add_library(diagnostics_cli STATIC src/cli/arguments.cpp)
target_link_libraries(diagnostics_cli PUBLIC diagnostics_core)

add_library(diagnostics_reporting STATIC src/reporting/report_formatter.cpp)
target_link_libraries(diagnostics_reporting PUBLIC diagnostics_core)
# ---------------------------------------------------------------------------
# Executable
# ---------------------------------------------------------------------------
add_executable(diagnostic_analyzer src/main.cpp)
target_link_libraries(diagnostic_analyzer PRIVATE diagnostics_cli diagnostics_reporting)
target_compile_definitions(diagnostic_analyzer PRIVATE DIAGNOSTICS_VERSION="${PROJECT_VERSION}")

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
if(DIAGNOSTICS_BUILD_TESTS)
    enable_testing()

    # GoogleTest is downloaded at configure time, pinned to a release for reproducible builds.
    include(FetchContent)
    if(POLICY CMP0135)
        cmake_policy(SET CMP0135 NEW)
    endif()
        # Component tests drive the built executable from Python.
    find_package(Python3 3.8 REQUIRED COMPONENTS Interpreter)
    add_test(
        NAME component_tests
        COMMAND Python3::Interpreter -m unittest discover
                -s ${CMAKE_CURRENT_SOURCE_DIR}/tests/component -v
    )
    set_tests_properties(component_tests PROPERTIES
        ENVIRONMENT "DIAGNOSTIC_ANALYZER_BIN=$<TARGET_FILE:diagnostic_analyzer>"
    )
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz
    )
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    add_executable(unit_tests
        tests/unit/test_log_entry.cpp
        tests/unit/test_log_parser.cpp
        tests/unit/test_log_analyzer.cpp
        tests/unit/test_arguments.cpp
        tests/unit/test_report_formatter.cpp
  )
    target_link_libraries(unit_tests PRIVATE
        diagnostics_cli
        diagnostics_reporting
        GTest::gtest_main
    )
    include(GoogleTest)
    gtest_discover_tests(unit_tests)
endif()