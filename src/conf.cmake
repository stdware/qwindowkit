# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

# ----------------------------------
# Project Constants
# ----------------------------------
set(QWINDOWKIT_INSTALL_NAMESPACE ${QWINDOWKIT_INSTALL_NAME})
set(QWINDOWKIT_EXPORT ${QWINDOWKIT_INSTALL_NAME}Targets)

# Use the root's defaults only where the parent project or the cache has not supplied a path.
if(NOT DEFINED QWINDOWKIT_BUILD_RUNTIME_DIR)
    set(QWINDOWKIT_BUILD_RUNTIME_DIR "${QWINDOWKIT_BUILD_DIR}/bin")
endif()

if(NOT DEFINED QWINDOWKIT_BUILD_LIBRARY_DIR)
    set(QWINDOWKIT_BUILD_LIBRARY_DIR "${QWINDOWKIT_BUILD_DIR}/lib")
endif()

if(NOT DEFINED QWINDOWKIT_BUILD_INCLUDE_DIR)
    set(QWINDOWKIT_BUILD_INCLUDE_DIR "${QWINDOWKIT_BUILD_DIR}/include")
endif()

if(NOT DEFINED QWINDOWKIT_BUILD_DATA_DIR)
    set(QWINDOWKIT_BUILD_DATA_DIR "${QWINDOWKIT_BUILD_DIR}/share/${QWINDOWKIT_INSTALL_NAME}")
endif()

if(NOT DEFINED QWINDOWKIT_BUILD_DOC_DIR)
    set(QWINDOWKIT_BUILD_DOC_DIR "${QWINDOWKIT_BUILD_DIR}/share/doc/${QWINDOWKIT_INSTALL_NAME}")
endif()

set(QWINDOWKIT_INSTALL_DATA_DIR "${CMAKE_INSTALL_DATADIR}/${QWINDOWKIT_INSTALL_NAME}")
set(QWINDOWKIT_INSTALL_INIT_DIR "${QWINDOWKIT_INSTALL_DATA_DIR}/init")

if(QWINDOWKIT_INSTALL)
    # The headers go under a directory named after the package, so that an include reads
    # `<QWKCore/qwkglobal.h>` with `include/QWindowKit` as the include directory.
    set(QWINDOWKIT_INSTALL_INCLUDE_DIR ${CMAKE_INSTALL_INCLUDEDIR}/${QWINDOWKIT_INSTALL_NAME})

    # The installed metadata and MSBuild property sheets use the library installation directory.
    # Both build system tests fail under -DCMAKE_INSTALL_LIBDIR=lib64 otherwise.
    set(QWINDOWKIT_INSTALL_RUNTIME_DIR ${CMAKE_INSTALL_BINDIR})
    set(QWINDOWKIT_INSTALL_LIBRARY_DIR ${CMAKE_INSTALL_LIBDIR})
    set(QWINDOWKIT_INSTALL_CMAKE_DIR ${CMAKE_INSTALL_LIBDIR}/cmake/${QWINDOWKIT_INSTALL_NAME})

    # Equal to the default of CMAKE_INSTALL_DOCDIR but independent of CMAKE_INSTALL_DATAROOTDIR.
    # Deriving it from that variable would change the installation layout.
    set(QWINDOWKIT_INSTALL_DOC_DIR share/doc/${QWINDOWKIT_INSTALL_NAME})
endif()
