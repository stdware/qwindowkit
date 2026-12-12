# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

project(QWKCore
    VERSION ${QWINDOWKIT_VERSION}
    LANGUAGES CXX
)

set(_links_private)
if(WIN32)
    # The theme functions are resolved dynamically. Static consumers link the direct imports.
    qwk_read_module(_links_private Core system)
elseif(APPLE)
    qwk_read_module(_frameworks Core frameworks)
    list(TRANSFORM _frameworks PREPEND "-framework " OUTPUT_VARIABLE _links_private)
endif()

qwk_add_library(${PROJECT_NAME}
    LINKS_PRIVATE ${_links_private}
    INCLUDE_PRIVATE backends kernel shared
)

if(WIN32 AND QWINDOWKIT_BUILD_STATIC)
    set_property(TARGET ${PROJECT_NAME} PROPERTY QWK_STATIC_SYSTEM_LIBS "${_links_private}")
elseif(APPLE AND QWINDOWKIT_BUILD_STATIC)
    set_property(TARGET ${PROJECT_NAME} PROPERTY QWK_STATIC_FRAMEWORKS "${_frameworks}")
endif()

# The type registrar of QWKQuick needs the meta-objects of WindowChrome and its enumerations.
if(QWINDOWKIT_BUILD_QUICK)
    qt6_extract_metatypes(${PROJECT_NAME})
endif()
