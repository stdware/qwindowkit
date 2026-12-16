# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

#[[
# Configures the binary and source archives of a standalone build.
#
# include(cmake/ConfigurePackaging.cmake)
#
# Requires the top-level project, GNUInstallDirs and the QWindowKit installation rules.
# The binary package contains the selected installation and the redistribution licenses.
# The source package uses explicit roots so that local SDKs and build trees stay excluded.
#]]

set(CPACK_VERBATIM_VARIABLES ON)
set(CPACK_PACKAGE_VENDOR "Stdware Collections")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "${PROJECT_DESCRIPTION}")
set(CPACK_PACKAGE_HOMEPAGE_URL "${PROJECT_HOMEPAGE_URL}")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_RESOURCE_FILE_LICENSE "${PROJECT_SOURCE_DIR}/LICENSE")

if(NOT DEFINED CPACK_GENERATOR)
    if(WIN32)
        set(CPACK_GENERATOR ZIP)
    else()
        set(CPACK_GENERATOR TGZ)
    endif()
endif()
if(NOT DEFINED CPACK_SOURCE_GENERATOR)
    set(CPACK_SOURCE_GENERATOR TGZ)
endif()

# The archive name also identifies the selected linkage and configuration on multi-config builds.
if(NOT DEFINED CPACK_PACKAGE_FILE_NAME)
    set(_linkage shared)
    if(QWINDOWKIT_BUILD_STATIC)
        set(_linkage static)
    endif()
    string(CONCAT CPACK_PACKAGE_FILE_NAME
        "${PROJECT_NAME}-${PROJECT_VERSION}-${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}"
        "-${CMAKE_CXX_COMPILER_ID}-Qt${QWINDOWKIT_QT_MINOR}-${_linkage}"
    )
    if(NOT CMAKE_CONFIGURATION_TYPES)
        string(APPEND CPACK_PACKAGE_FILE_NAME "-${CMAKE_BUILD_TYPE}")
    elseif(NOT DEFINED CPACK_PROJECT_CONFIG_FILE)
        set(CPACK_PROJECT_CONFIG_FILE "${CMAKE_CURRENT_LIST_DIR}/PackageConfiguration.cmake")
    endif()
endif()

# Redistribution files belong in the archive even if the development installation omits them.
set(_stage "${PROJECT_BINARY_DIR}/CMakeFiles/qwk-package")
configure_file(LICENSE "${_stage}/licenses/LICENSE" COPYONLY)
set(CPACK_INSTALLED_DIRECTORIES
    "${_stage}/licenses" "/${CMAKE_INSTALL_DATADIR}/${PROJECT_NAME}/licenses"
    "${PROJECT_SOURCE_DIR}/LICENSES" "/${CMAKE_INSTALL_DATADIR}/${PROJECT_NAME}/licenses"
)

foreach(_file CMakeLists.txt LICENSE README.md CHANGELOG.md QWindowKit.pro QWindowKit.proj
        meson.build meson.options xmake.lua)
    configure_file("${_file}" "${_stage}/source/${_file}" COPYONLY)
endforeach()
set(CPACK_SOURCE_INSTALLED_DIRECTORIES "${_stage}/source" "/")
foreach(_dir cmake docs examples LICENSES qmake share src tests vcpkg-overlay)
    list(APPEND CPACK_SOURCE_INSTALLED_DIRECTORIES "${PROJECT_SOURCE_DIR}/${_dir}" "/${_dir}")
endforeach()

include(CPack)
