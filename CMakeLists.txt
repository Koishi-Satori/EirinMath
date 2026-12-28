cmake_minimum_required(VERSION 3.24)

project(EirinMath VERSION 1.5.2 LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ---------------------------------------------------------------------------
# Build options
# ---------------------------------------------------------------------------
option(eirin_build_tests "Build unit tests" ON)
option(eirin_build_module "(Experimental) Build C++20 module" ON)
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
# Optional C++20 module interface
#
# The module is only built, exported and installed when eirin_build_module is
# enabled.  It re-exports the public names of the header library from the
# eirin module; the headers remain the single source of truth.
# ---------------------------------------------------------------------------
set(EIRIN_MODULE_TARGET "")

if(eirin_build_module)
    set(_eirin_module_supported OFF)
    set(_eirin_module_reason "")

    if(CMAKE_VERSION VERSION_LESS 3.28)
        set(_eirin_module_reason "CMake 3.28 or newer is required for CXX_MODULES file sets")
    elseif(MSVC)
        if(MSVC_VERSION GREATER_EQUAL 1934)
            set(_eirin_module_supported ON)
        else()
            set(_eirin_module_reason "MSVC 19.34 (VS 17.4) or newer is required")
        endif()
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang|AppleClang")
        if(NOT EMSCRIPTEN AND CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 16)
            set(_eirin_module_supported ON)
        else()
            set(_eirin_module_reason "Clang 16 or newer is required (Emscripten is not supported)")
        endif()
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        # GCC 14 still fails to load a module that exports the literal
        # operators through using-declarations ("Bad file data" in the BMI).
        if(CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 16)
            set(_eirin_module_supported ON)
        else()
            set(_eirin_module_reason "GCC 16 or newer is required")
        endif()
    else()
        set(_eirin_module_reason "the compiler '${CMAKE_CXX_COMPILER_ID}' is not supported")
    endif()

    if(_eirin_module_supported)
        set(EIRIN_MODULE_TARGET eirin_math_module)
        add_library(eirin_math_module STATIC)
        add_library(EirinMath::module ALIAS eirin_math_module)
        set_target_properties(eirin_math_module PROPERTIES EXPORT_NAME module)
        target_link_libraries(eirin_math_module PUBLIC eirin_math)
        target_compile_features(eirin_math_module PUBLIC cxx_std_20)
        target_include_directories(
            eirin_math_module
            PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
                   $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
        )
        target_sources(
            eirin_math_module
            PUBLIC FILE_SET CXX_MODULES FILES "${CMAKE_CURRENT_SOURCE_DIR}/module/eirin.cppm"
        )
    else()
        message(
            WARNING
            "eirin_build_module is enabled, but the C++20 module target is skipped: ${_eirin_module_reason}."
        )
    endif()
endif()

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
if(EIRIN_MODULE_TARGET)
    install(
        TARGETS ${EIRIN_MODULE_TARGET}
        EXPORT EirinMathTargets
        ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
        FILE_SET CXX_MODULES DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/eirin"
    )
endif()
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
