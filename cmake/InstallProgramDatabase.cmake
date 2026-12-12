# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

#[[
# Installs the program database next to the corresponding binary, archive or resource object.
#
# qwk_install_program_database(<target> <destination>)
#
# Call after install(TARGETS). The destination is relative to the install prefix. The rule has
# no effect outside the MSVC ABI. A build with embedded debug information has no compiler PDB.
# Requires the compile PDB settings of cmake/ConfigureBuildFlags.cmake.
#]]
function(qwk_install_program_database _target _destination)
    if(NOT MSVC)
        return()
    endif()

    get_target_property(_type ${_target} TYPE)
    if(_type MATCHES "^(SHARED|MODULE)_LIBRARY$")
        set(_file "$<TARGET_PDB_FILE:${_target}>")
    elseif(NOT CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
        return()
    elseif(_type STREQUAL "STATIC_LIBRARY")
        set(_file "$<TARGET_FILE_DIR:${_target}>/$<TARGET_FILE_BASE_NAME:${_target}>.pdb")
    else()
        # CMake preserves the source subdirectory of an installed object. Derive its directory
        # from the installation manifest because Qt's generated source paths can change.
        set(_dir "$<TARGET_PROPERTY:${_target},COMPILE_PDB_OUTPUT_DIRECTORY>")
        get_property(_multi GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
        if(_multi)
            string(APPEND _dir "/$<CONFIG>")
        endif()
        string(CONFIGURE [[
            foreach(_object IN LISTS CMAKE_INSTALL_MANIFEST_FILES)
                if("$<CONFIG>" MATCHES "^(Debug|RelWithDebInfo)$" AND
                        _object MATCHES "/objects-$<CONFIG>/@_target@/.*\\.obj$")
                    get_filename_component(_object_dir "${_object}" DIRECTORY)
                    file(INSTALL DESTINATION "${_object_dir}" TYPE FILE OPTIONAL
                        FILES "@_dir@/@_target@.pdb")
                endif()
            endforeach()
        ]] _install @ONLY)
        install(CODE "${_install}")
        return()
    endif()

    install(FILES "${_file}" DESTINATION "${_destination}" CONFIGURATIONS Debug RelWithDebInfo OPTIONAL)
endfunction()
