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
)
target_include_directories(diagnostics_core PUBLIC include)
target_link_libraries(diagnostics_core PUBLIC diagnostics_compile_options)

# ---------------------------------------------------------------------------
# Executable
# ---------------------------------------------------------------------------
add_executable(diagnostic_analyzer src/main.cpp)
target_link_libraries(diagnostic_analyzer PRIVATE diagnostics_core)