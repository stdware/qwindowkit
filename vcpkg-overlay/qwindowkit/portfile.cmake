# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

# This overlay builds the checkout that contains it, including unreleased changes.
get_filename_component(SOURCE_PATH "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)

vcpkg_check_features(OUT_FEATURE_OPTIONS feature_options
    FEATURES
        widgets  QWINDOWKIT_BUILD_WIDGETS
        quick    QWINDOWKIT_BUILD_QUICK
        designer QWINDOWKIT_BUILD_DESIGNER_PLUGIN
)
string(COMPARE EQUAL "${VCPKG_LIBRARY_LINKAGE}" "static" build_static)
vcpkg_cmake_configure(
    SOURCE_PATH "${SOURCE_PATH}"
    OPTIONS
        ${feature_options}
        -DQWINDOWKIT_BUILD_STATIC=${build_static}
        -DQWINDOWKIT_ENABLE_CPACK=OFF
        -DQWINDOWKIT_INSTALL=ON
)
vcpkg_cmake_install()
vcpkg_cmake_config_fixup(CONFIG_PATH lib/cmake/QWindowKit)

# Debug imports refer to debug/lib and debug/bin. Both configurations use the same headers,
# QML metadata and initialization sources. The single-prefix integrations cannot describe
# vcpkg's split debug and release library directories.
file(REMOVE_RECURSE
    "${CURRENT_PACKAGES_DIR}/debug/include"
    "${CURRENT_PACKAGES_DIR}/debug/share"
    "${CURRENT_PACKAGES_DIR}/debug/qml"
    "${CURRENT_PACKAGES_DIR}/share/QWindowKit/integration"
    "${CURRENT_PACKAGES_DIR}/share/QWindowKit/msbuild"
)
file(INSTALL "${CMAKE_CURRENT_LIST_DIR}/usage" DESTINATION "${CURRENT_PACKAGES_DIR}/share/${PORT}")
vcpkg_install_copyright(FILE_LIST
    "${SOURCE_PATH}/LICENSE"
    "${SOURCE_PATH}/LICENSES/FramelessHelper-MIT.txt"
)
