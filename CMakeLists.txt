# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.21)

include(cmake/LinkPolicy.cmake NO_POLICY_SCOPE)
include(cmake/ReadModule.cmake)
string(JSON QWINDOWKIT_VERSION GET "${QWK_MANIFEST}" version)
project(QWindowKit
    VERSION "${QWINDOWKIT_VERSION}"
    LANGUAGES CXX
    HOMEPAGE_URL "https://github.com/stdware/qwindowkit"
    DESCRIPTION "Cross-platform window customization framework"
)

# ----------------------------------
# Build Options
# ----------------------------------
option(QWINDOWKIT_BUILD_STATIC "Build static libraries" OFF)
# Keep the dependency order and default selections identical to native qmake.
set(QWK_ENABLED_MODULES Core)
qwk_read_array(QWK_UI_MODULES uiModules)
foreach(_module IN LISTS QWK_UI_MODULES)
    string(TOUPPER "${_module}" _name)
    string(JSON _default GET "${QWK_MANIFEST}" "${_module}" default)
    option(QWINDOWKIT_BUILD_${_name} "Build ${_module} module" ${_default})
    if(QWINDOWKIT_BUILD_${_name})
        list(APPEND QWK_ENABLED_MODULES "${_module}")
    endif()
endforeach()
option(QWINDOWKIT_BUILD_EXAMPLES "Build examples" OFF)
option(QWINDOWKIT_BUILD_TESTS "Build test cases" OFF)
option(QWINDOWKIT_BUILD_DOCUMENTATIONS "Build the Doxygen reference documentation" OFF)
option(QWINDOWKIT_INSTALL "Install library" ON)
option(QWINDOWKIT_ENABLE_CPACK "Enable standalone CPack archives" ${PROJECT_IS_TOP_LEVEL})

option(QWINDOWKIT_BUILD_DESIGNER_PLUGIN "Build Qt Designer plugin" OFF)

# The user manual describes the platform behavior of the build options.
include(cmake/ConfigureFeatures.cmake)
qwk_configure_features(QWK_FEATURES)

# Qt version that the libraries require. Qt 6.9 provides Qt::ExpandedClientAreaHint and
# Qt::NoTitleBarBackgroundHint, on which the macOS backend depends.
string(JSON QWINDOWKIT_QT_MINIMUM_VERSION GET "${QWK_MANIFEST}" qtMinimum)

# Value of QT_DISABLE_DEPRECATED_UP_TO for every target of the project, which removes the Qt API
# deprecated up to Qt 6.12, the newest Qt version that CI builds with. The value is raised together
# with the newest Qt version of CI. The headers of an older Qt version declare no deprecation after
# their own version, therefore the value has no further effect with the minimum version.
string(JSON QWINDOWKIT_QT_DISABLE_DEPRECATED_UP_TO GET "${QWK_MANIFEST}" deprecated)

# ----------------------------------
# CMake Settings
# ----------------------------------
# The .mm sources are Objective-C++. Without the language, CMake compiles them with the C++ rules,
# and an enable_language(OBJCXX) of a parent project would change their compilation. The language
# is enabled here, in the directory common to every target that compiles or links them.
if(APPLE)
    enable_language(OBJCXX)
endif()

if(MSVC)
    if(NOT DEFINED CMAKE_DEBUG_POSTFIX)
        set(CMAKE_DEBUG_POSTFIX "d")
    endif()
elseif(MINGW)
    if(NOT DEFINED CMAKE_STATIC_LIBRARY_PREFIX)
        set(CMAKE_STATIC_LIBRARY_PREFIX "")
    endif()

    if(NOT DEFINED CMAKE_SHARED_LIBRARY_PREFIX)
        set(CMAKE_SHARED_LIBRARY_PREFIX "")
    endif()

    if(NOT DEFINED CMAKE_IMPORT_LIBRARY_PREFIX)
        set(CMAKE_IMPORT_LIBRARY_PREFIX "")
    endif()
endif()

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE "Release")
endif()

if(QWINDOWKIT_INSTALL)
    include(GNUInstallDirs)
    include(CMakePackageConfigHelpers)
endif()

# ----------------------------------
# Project Variables
# ----------------------------------
set(QWINDOWKIT_INSTALL_NAME ${PROJECT_NAME})

set(QWINDOWKIT_COPYRIGHT "Copyright 2023-present Stdware Collections")
set(QWINDOWKIT_DESCRIPTION ${PROJECT_DESCRIPTION})

# ----------------------------------
# Build Functions
# ----------------------------------
include(cmake/WriteIfDifferent.cmake)
include(cmake/ParseApplicationInfo.cmake)
include(cmake/GetFourPartVersion.cmake)
include(cmake/GetImportedLocation.cmake)
include(cmake/ConfigureBuildFlags.cmake)
include(cmake/AddWinRC.cmake)
include(cmake/AddWinManifest.cmake)
include(cmake/AddMacBundle.cmake)
include(cmake/InstallProgramDatabase.cmake)
include(cmake/InstallLibraries.cmake)
include(cmake/AddLibrary.cmake)
include(cmake/AddInitialization.cmake)
include(cmake/AddInstallPackageRule.cmake)
include(cmake/GetIntegrationPaths.cmake)
include(cmake/AddConsumerMetadata.cmake)
include(cmake/AddMSBuildIntegration.cmake)
include(cmake/GenerateConfigHeader.cmake)
include(cmake/SyncHeaders.cmake)
include(cmake/AddDoxygenDocs.cmake)

# ----------------------------------
# Build Output Directories
# ----------------------------------
# Root of the build outputs: binaries, forwarding headers, the configuration header and the
# generated qmake and MSBuild files. Per-directory QWINDOWKIT_BUILD_*_DIR settings take
# precedence over this root. Accept the former root variables for existing parent projects.
if(NOT DEFINED QWINDOWKIT_BUILD_DIR)
    if(DEFINED QWINDOWKIT_BUILD_BASE_DIR)
        set(QWINDOWKIT_BUILD_DIR "${QWINDOWKIT_BUILD_BASE_DIR}")
    elseif(DEFINED QMSETUP_BUILD_DIR)
        set(QWINDOWKIT_BUILD_DIR "${QMSETUP_BUILD_DIR}")
    else()
        set(QWINDOWKIT_BUILD_DIR "${CMAKE_CURRENT_BINARY_DIR}/out")
    endif()
endif()

# Files are written under it at configure time, where a generator expression is not evaluated and
# would become part of a directory name.
string(GENEX_STRIP "${QWINDOWKIT_BUILD_DIR}" _stripped_build_dir)

if(NOT _stripped_build_dir STREQUAL "${QWINDOWKIT_BUILD_DIR}")
    message(FATAL_ERROR "QWINDOWKIT_BUILD_DIR must not contain generator expressions: "
        "${QWINDOWKIT_BUILD_DIR}")
endif()

# Defaults for the examples. Preserve the parent's CMake output directories; the library
# targets use the QWINDOWKIT_BUILD_*_DIR settings in src/conf.cmake.
if(NOT DEFINED CMAKE_RUNTIME_OUTPUT_DIRECTORY)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${QWINDOWKIT_BUILD_DIR}/bin")
endif()

if(NOT DEFINED CMAKE_LIBRARY_OUTPUT_DIRECTORY)
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${QWINDOWKIT_BUILD_DIR}/lib")
endif()

if(NOT DEFINED CMAKE_ARCHIVE_OUTPUT_DIRECTORY)
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${QWINDOWKIT_BUILD_DIR}/lib")
endif()

# ----------------------------------
# Qt
# ----------------------------------
include(cmake/ConfigureQt.cmake)

# ----------------------------------
# Add source modules
# ----------------------------------
# Installation fixtures use the same relative paths as the libraries.
include(src/conf.cmake)
add_subdirectory(src)

if(QWINDOWKIT_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

if(QWINDOWKIT_BUILD_TESTS)
    enable_testing()

    add_subdirectory(tests)
endif()

# ----------------------------------
# Build Flags
# ----------------------------------
# Deferred to the end of this directory, so that the call reaches every target that this directory
# and its subdirectories define.
cmake_language(DEFER CALL qwk_configure_build_flags "${CMAKE_CURRENT_SOURCE_DIR}")

# A parent project owns its packaging targets and CPack configuration.
if(PROJECT_IS_TOP_LEVEL AND QWINDOWKIT_INSTALL AND QWINDOWKIT_ENABLE_CPACK)
    include(cmake/ConfigurePackaging.cmake)
endif()
