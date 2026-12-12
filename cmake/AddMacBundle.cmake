# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

#[[
# Builds a macOS executable as an application bundle and fills in its Info.plist.
#
# qwk_add_mac_bundle(<target>
#     [NAME <name>]
#     [VERSION <version>]
#     [DESCRIPTION <description>]
#     [COPYRIGHT <copyright>]
#     [ICON <icns>]
# )
#
# NAME defaults to the target name, VERSION to PROJECT_VERSION and then to 0.0.0.0, DESCRIPTION to
# PROJECT_DESCRIPTION and then to NAME, and COPYRIGHT to NAME. NAME is also the output name, the
# bundle name and the bundle identifier. The short version string consists of the first two
# components of VERSION. ICON is copied into Contents/Resources of the bundle. The function has no
# effect on other platforms and on other target types.
#
# Requires cmake/ParseApplicationInfo.cmake.
#]]
function(qwk_add_mac_bundle _target)
    if(NOT APPLE)
        return()
    endif()

    qwk_parse_application_info(qwk_add_mac_bundle ${_target} "NAME;VERSION;DESCRIPTION;COPYRIGHT;ICON" ${ARGN})

    get_target_property(_type ${_target} TYPE)

    if(NOT _type STREQUAL "EXECUTABLE")
        return()
    endif()

    # A missing second component is 0.
    string(REPLACE "." ";" _parts "${FUNC_VERSION}")
    list(APPEND _parts 0)
    list(GET _parts 0 _major)
    list(GET _parts 1 _minor)

    set_target_properties(${_target} PROPERTIES
        MACOSX_BUNDLE TRUE
        OUTPUT_NAME "${FUNC_NAME}"
        MACOSX_BUNDLE_BUNDLE_NAME "${FUNC_NAME}"
        MACOSX_BUNDLE_EXECUTABLE_NAME "${FUNC_NAME}"
        MACOSX_BUNDLE_INFO_STRING "${FUNC_DESCRIPTION}"
        MACOSX_BUNDLE_GUI_IDENTIFIER "${FUNC_NAME}"
        MACOSX_BUNDLE_BUNDLE_VERSION "${FUNC_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${_major}.${_minor}"
        MACOSX_BUNDLE_COPYRIGHT "${FUNC_COPYRIGHT}"
    )

    if(FUNC_ICON)
        # The icon is a source of the executable, which is the only way to have it copied into the
        # bundle. Info.plist names it without a path.
        set_source_files_properties("${FUNC_ICON}" PROPERTIES MACOSX_PACKAGE_LOCATION "Resources")
        get_filename_component(_icon_name "${FUNC_ICON}" NAME)
        set_target_properties(${_target} PROPERTIES MACOSX_BUNDLE_ICON_FILE "${_icon_name}")
        target_sources(${_target} PRIVATE "${FUNC_ICON}")
    endif()
endfunction()
