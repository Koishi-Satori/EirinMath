cmake_minimum_required(VERSION 3.24)

project(EirinMath VERSION 1.5.2 LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ---------------------------------------------------------------------------
# Build options
# ---------------------------------------------------------------------------
option(eirin_build_tests "Build unit tests" ON)
option(eirin_build_benchmarks "Build fixed number and double benchmarks" ON)
option(eirin_build_advanced_benchmark "Build advanced fixed number benchmarks" OFF)
option(eirin_test_simd_scalar "Build and run scalar SIMD tests" ON)
option(eirin_test_simd_avx2 "Build and run AVX2 SIMD tests" OFF)
option(eirin_test_simd_avx512 "Build and run AVX-512 SIMD tests" OFF)
option(
    eirin_prefer_system_gtest
    "Prefer a system-installed GoogleTest; fall back to FetchContent (v1.14.0) when it is not found"
    ON
)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# Keep all runnable artifacts in one directory so that the generated .js files
# of the Emscripten builds sit next to their .wasm siblings.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

# ---------------------------------------------------------------------------
# Warning flags
# ---------------------------------------------------------------------------
if(MSVC)
    set(EIRIN_WARNINGS /W3)
    set(EIRIN_WARNINGS_AS_ERRORS /WX)
    # Sources are UTF-8; without this MSVC decodes them with the system code
    # page and reports C4819 for non-ASCII comments, which /WX turns into an error.
    add_compile_options(/utf-8)
else()
    set(EIRIN_WARNINGS -Wall)
    set(EIRIN_WARNINGS_AS_ERRORS -Werror)
endif()

function(eirin_enable_warnings_as_errors target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W3 /WX)
    else()
        target_compile_options(${target} PRIVATE -Wall -Werror)
    endif()
endfunction()

# ---------------------------------------------------------------------------
# The header-only library target
# ---------------------------------------------------------------------------
add_library(eirin_math INTERFACE)
# The installed package exports the target as EirinMath::math (see
# EXPORT_NAME below); the alias makes the same name usable from the build
# tree, e.g. when the library is vendored with add_subdirectory.
add_library(EirinMath::math ALIAS eirin_math)
set_target_properties(eirin_math PROPERTIES EXPORT_NAME math)

target_compile_features(eirin_math INTERFACE cxx_std_20)
target_include_directories(
    eirin_math
    INTERFACE $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
              $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

# ---------------------------------------------------------------------------
# Installation
#
# The library is header-only, so the headers are copied into the GNUInstallDirs
# include directory.  A CMake package configuration is installed as well so
# consumers can use find_package(EirinMath CONFIG) and link EirinMath::math.
# ---------------------------------------------------------------------------
set(EIRIN_CMAKE_INSTALL_DIR "${CMAKE_INSTALL_LIBDIR}/cmake/EirinMath")

install(
    DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/include/"
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
)
install(TARGETS eirin_math EXPORT EirinMathTargets)
install(
    EXPORT EirinMathTargets
    FILE EirinMathTargets.cmake
    NAMESPACE EirinMath::
    DESTINATION "${EIRIN_CMAKE_INSTALL_DIR}"
)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/EirinMathConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/EirinMathConfig.cmake"
    INSTALL_DESTINATION "${EIRIN_CMAKE_INSTALL_DIR}"
)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/EirinMathConfigVersion.cmake"
    VERSION "${PROJECT_VERSION}"
    COMPATIBILITY SameMajorVersion
    ARCH_INDEPENDENT
)
install(
    FILES
        "${CMAKE_CURRENT_BINARY_DIR}/EirinMathConfig.cmake"
        "${CMAKE_CURRENT_BINARY_DIR}/EirinMathConfigVersion.cmake"
    DESTINATION "${EIRIN_CMAKE_INSTALL_DIR}"
)

# Allow using the build tree directly with find_package(EirinMath CONFIG).
export(
    EXPORT EirinMathTargets
    FILE "${CMAKE_CURRENT_BINARY_DIR}/EirinMathTargets.cmake"
    NAMESPACE EirinMath::
)

# ---------------------------------------------------------------------------
# Tests and benchmarks
# ---------------------------------------------------------------------------
if(eirin_build_tests)
    enable_testing()
    add_subdirectory(test)
endif()

if(eirin_build_benchmarks)
    add_subdirectory(benchmark)
endif()
