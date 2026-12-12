# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

#[[
# Applies the compiler, linker and install RPATH settings of the project to every target defined in
# a directory and its subdirectories.
#
# qwk_configure_build_flags(<dir>)
#
# Every executable, library and object library is compiled as position-independent code with hidden
# symbols and hidden inline functions, for C, C++, Objective-C and Objective-C++ alike. Symbols are
# exported only through the export macros.
#
# Every executable, library and object library is compiled with QT_NO_CAST_FROM_ASCII,
# QT_NO_CAST_TO_ASCII and QT_NO_KEYWORDS, and with QT_DISABLE_DEPRECATED_UP_TO set to the value
# of the variable QWINDOWKIT_QT_DISABLE_DEPRECATED_UP_TO, which removes the declarations of the
# Qt API deprecated up to that version. On Windows, the targets also receive WIN32_LEAN_AND_MEAN,
# NOMINMAX, _USE_MATH_DEFINES, UNICODE and _UNICODE, and WINVER and _WIN32_WINNT with the value
# of Windows 10. The definitions apply to C, C++, Objective-C and Objective-C++ sources only, for
# the reason given for the compile options below.
#
# Every executable, library and object library receives the highest regular warning level of its
# compiler, and warnings are errors. Compilers with the command line of MSVC, which include
# clang-cl, receive /W4 /WX together with /permissive- and /utf-8. The other compilers receive
# -Wall -Wextra -Wpedantic -Werror, the same set for GCC and Clang. -Weverything of Clang is not
# used, because it enables warnings that contradict each other, such as -Wc++98-compat. The compile
# options apply to C, C++, Objective-C and Objective-C++ sources only, because CMake passes the
# compile options of a target to every language of the target, including the resource compiler.
#
# Executables, shared libraries and module libraries linked with the command line of MSVC receive
# /manifest:no, ahead of their own link options, so that a manifest that qwk_add_win_manifest adds
# later on the command line takes precedence. They receive link-time optimization if the compiler
# supports it, and dead code elimination, both only in the Release and MinSizeRel configurations.
# Static libraries and object libraries receive neither, because an installed archive or object
# file that contains the intermediate code of the optimizer can only be linked by the same compiler
# version.
#
# On Unix and MinGW, executables, shared libraries and module libraries are stripped by the linker
# in the Release and MinSizeRel configurations: ELF linkers receive --strip-all, which keeps the
# dynamic symbol table, and the Mach-O linker receives -x and -S, which remove the local symbols
# and the debug map. MinGW linkers receive --strip-debug to discard DWARF from the runtime.
# The linker strips them instead of cmake --install --strip, so that the build
# tree and every installation contain the same binaries. Static libraries keep their symbols,
# because a consumer links against them. The Debug and RelWithDebInfo configurations keep their
# debug information.
#
# Static libraries compiled by MSVC receive a compiler program database named
# after the library file, in the output directory of the library. Object libraries receive one
# named after the target, in the same directory. The default name and directory of the compiler
# program database are unspecified in CMake, therefore the debug information of a static library
# or an object library cannot be located in the build tree without the setting.
#
# On Unix platforms, executables, shared libraries and module libraries receive an install RPATH
# relative to their own location, which finds the libraries in CMAKE_INSTALL_LIBDIR: $ORIGIN on
# ELF platforms and @loader_path on macOS. An executable in a macOS application bundle resolves the
# path from Contents/MacOS. A CMAKE_INSTALL_RPATH defined by the caller or in the cache takes
# precedence, and the targets then keep the value that CMake initializes from it.
#
# All settings are private and do not reach the consumers of exported targets. The flags depend on
# the command line syntax, therefore the checks test MSVC, which CMake sets for every compiler with
# the command line of MSVC, instead of the compiler identification.
#
# Targets created after the call receive none of the settings, therefore the call is deferred to
# the end of the top directory of the project.
#]]
function(qwk_configure_build_flags _dir)
    _qwk_configure_build_flags_collect("${_dir}" _targets)

    set(_linked_types EXECUTABLE SHARED_LIBRARY MODULE_LIBRARY)
    set(_compiled_types ${_linked_types} STATIC_LIBRARY OBJECT_LIBRARY)
    set(_compiled)
    set(_linked)
    set(_archives)

    foreach(_target IN LISTS _targets)
        get_target_property(_type ${_target} TYPE)

        if(_type IN_LIST _compiled_types)
            list(APPEND _compiled ${_target})
        endif()

        if(_type IN_LIST _linked_types)
            list(APPEND _linked ${_target})
        endif()

        if(_type STREQUAL "STATIC_LIBRARY" OR _type STREQUAL "OBJECT_LIBRARY")
            list(APPEND _archives ${_target})
        endif()
    endforeach()

    _qwk_configure_build_flags_visibility(${_compiled})
    _qwk_configure_build_flags_definitions(${_compiled})
    _qwk_configure_build_flags_warnings(${_compiled})
    _qwk_configure_build_flags_manifest(${_linked})
    _qwk_configure_build_flags_ipo(${_linked})
    _qwk_configure_build_flags_dce(${_linked})
    _qwk_configure_build_flags_strip(${_linked})
    _qwk_configure_build_flags_compile_pdb(${_archives})
    _qwk_configure_build_flags_rpath(${_linked})
endfunction()

# Sets _out to the targets defined in _dir and in all of its subdirectories.
function(_qwk_configure_build_flags_collect _dir _out)
    get_property(_targets DIRECTORY "${_dir}" PROPERTY BUILDSYSTEM_TARGETS)
    get_property(_subdirs DIRECTORY "${_dir}" PROPERTY SUBDIRECTORIES)

    foreach(_subdir IN LISTS _subdirs)
        _qwk_configure_build_flags_collect("${_subdir}" _sub_targets)
        list(APPEND _targets ${_sub_targets})
    endforeach()

    set(${_out} ${_targets} PARENT_SCOPE)
endfunction()

# Compiles the targets as position-independent code with hidden symbols and inline functions.
function(_qwk_configure_build_flags_visibility)
    foreach(_target IN LISTS ARGN)
        set_target_properties(${_target} PROPERTIES
            POSITION_INDEPENDENT_CODE ON
            C_VISIBILITY_PRESET hidden
            CXX_VISIBILITY_PRESET hidden
            OBJC_VISIBILITY_PRESET hidden
            OBJCXX_VISIBILITY_PRESET hidden
            VISIBILITY_INLINES_HIDDEN ON
        )
    endforeach()
endfunction()

# Adds the definitions that restrict the Qt API and, on Windows, the Windows API.
function(_qwk_configure_build_flags_definitions)
    if(NOT QWINDOWKIT_QT_DISABLE_DEPRECATED_UP_TO)
        message(FATAL_ERROR "qwk_configure_build_flags: "
            "QWINDOWKIT_QT_DISABLE_DEPRECATED_UP_TO is not set")
    endif()

    set(_definitions
        QT_NO_CAST_FROM_ASCII
        QT_NO_CAST_TO_ASCII
        QT_NO_KEYWORDS
        QT_DISABLE_DEPRECATED_UP_TO=${QWINDOWKIT_QT_DISABLE_DEPRECATED_UP_TO}
    )

    if(WIN32)
        # 0x0A00 is _WIN32_WINNT_WIN10 of sdkddkver.h.
        list(APPEND _definitions
            WIN32_LEAN_AND_MEAN
            NOMINMAX
            _USE_MATH_DEFINES
            UNICODE
            _UNICODE
            WINVER=0x0A00
            _WIN32_WINNT=0x0A00
        )
    endif()

    foreach(_target IN LISTS ARGN)
        target_compile_definitions(${_target} PRIVATE
            "$<$<COMPILE_LANGUAGE:C,CXX,OBJC,OBJCXX>:${_definitions}>"
        )
    endforeach()
endfunction()

# Adds the warning level, warnings as errors, and the conformance and encoding flags of MSVC.
function(_qwk_configure_build_flags_warnings)
    if(MSVC)
        set(_flags /W4 /WX /permissive- /utf-8)
        # MSVC 19.52 reports C4702 in Qt 6.12.1 templates in qnumeric.h, qvariant.h and
        # qjsengine.h even with /external:W0. The diagnostic also occurs during LTCG.
        if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC" AND MSVC_VERSION EQUAL 1952)
            list(APPEND _flags /wd4702)
        endif()
    else()
        set(_flags -Wall -Wextra -Wpedantic -Werror)
    endif()

    foreach(_target IN LISTS ARGN)
        target_compile_options(${_target} PRIVATE
            "$<$<COMPILE_LANGUAGE:C,CXX,OBJC,OBJCXX>:${_flags}>"
        )
    endforeach()
endfunction()

# Disables the manifest of the MSVC linker ahead of the link options of the targets.
function(_qwk_configure_build_flags_manifest)
    if(NOT MSVC)
        return()
    endif()

    foreach(_target IN LISTS ARGN)
        # The Visual Studio flag table matches the uppercase spelling. The lowercase switch
        # previously left GenerateManifest enabled and produced conflicting /MANIFESTUAC flags.
        target_link_options(${_target} BEFORE PRIVATE /MANIFEST:NO)
    endforeach()
endfunction()

# Enables link-time optimization in the Release and MinSizeRel configurations if supported.
function(_qwk_configure_build_flags_ipo)
    # The sources of the project are C++ and Objective-C++, which uses the compiler of C++. The check
    # covers C++ alone, because check_ipo_supported rejects OBJCXX and then reports no support at
    # all.
    include(CheckIPOSupported)
    check_ipo_supported(RESULT _supported OUTPUT _output LANGUAGES CXX)

    if(NOT _supported)
        message(STATUS "QWindowKit: link-time optimization is not supported: ${_output}")
        return()
    endif()

    # INTERPROCEDURAL_OPTIMIZATION does not add the compile flags to Objective-C and Objective-C++
    # sources, therefore the flags that CMake defines for these languages are added explicitly.
    set(_objc_flags)

    foreach(_language IN ITEMS OBJC OBJCXX)
        if(CMAKE_${_language}_COMPILE_OPTIONS_IPO)
            set(_flags "${CMAKE_${_language}_COMPILE_OPTIONS_IPO}")
            set(_condition "$<AND:$<CONFIG:Release,MinSizeRel>,$<COMPILE_LANGUAGE:${_language}>>")
            list(APPEND _objc_flags "$<${_condition}:${_flags}>")
        endif()
    endforeach()

    foreach(_target IN LISTS ARGN)
        set_target_properties(${_target} PROPERTIES
            INTERPROCEDURAL_OPTIMIZATION_RELEASE ON
            INTERPROCEDURAL_OPTIMIZATION_MINSIZEREL ON
        )
        target_compile_options(${_target} PRIVATE ${_objc_flags})

        if(MINGW AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
            # MinGW GCC 15.1 ran multiple LTRANS jobs serially and warned at each link.
            target_link_options(${_target} PRIVATE
                "$<$<CONFIG:Release,MinSizeRel>:-flto-partition=one>"
            )

            # Qt selects big objects for QML type registration to accommodate debug builds.
            # The MinGW GCC LTO plugin cannot read big COFF objects. Use standard COFF for IPO.
            get_target_property(_sources ${_target} SOURCES)
            foreach(_source IN LISTS _sources)
                get_source_file_property(_options "${_source}" TARGET_DIRECTORY ${_target}
                    COMPILE_OPTIONS
                )
                if("-Wa,-mbig-obj" IN_LIST _options)
                    list(TRANSFORM _options REPLACE "^-Wa,-mbig-obj$"
                        "$<$<NOT:$<CONFIG:Release,MinSizeRel>>:-Wa,-mbig-obj>"
                    )
                    set_property(SOURCE "${_source}" TARGET_DIRECTORY ${_target}
                        PROPERTY COMPILE_OPTIONS "${_options}"
                    )
                endif()
            endforeach()
        endif()
    endforeach()
endfunction()

# Enables dead code elimination in the Release and MinSizeRel configurations.
function(_qwk_configure_build_flags_dce)
    # Mach-O linkers remove unreferenced symbols without separate sections. A Clang with the GNU
    # command line that targets the MSVC ABI links with lld-link, which accepts the options of
    # link.exe.
    set(_compile_flags)

    if(MSVC)
        set(_compile_flags /Gy /Gw /Zc:inline)
        set(_link_flags /OPT:REF /OPT:ICF /OPT:LBR)
    elseif(APPLE)
        set(_link_flags -Wl,-dead_strip)
    elseif(WIN32 AND NOT MINGW)
        set(_compile_flags -ffunction-sections -fdata-sections)
        set(_link_flags -Wl,/OPT:REF)
    else()
        set(_compile_flags -ffunction-sections -fdata-sections)
        set(_link_flags -Wl,--gc-sections)
    endif()

    set(_configs "$<CONFIG:Release,MinSizeRel>")
    set(_languages "$<COMPILE_LANGUAGE:C,CXX,OBJC,OBJCXX>")

    foreach(_target IN LISTS ARGN)
        if(_compile_flags)
            target_compile_options(${_target} PRIVATE
                "$<$<AND:${_configs},${_languages}>:${_compile_flags}>"
            )
        endif()

        target_link_options(${_target} PRIVATE "$<${_configs}:${_link_flags}>")
    endforeach()
endfunction()

# Strips linked binaries in the Release and MinSizeRel configurations.
function(_qwk_configure_build_flags_strip)
    if(MINGW)
        # The MinGW startup objects previously contributed DWARF even without -g.
        set(_link_flags -Wl,--strip-debug)
    elseif(APPLE)
        set(_link_flags -Wl,-x -Wl,-S)
    elseif(UNIX)
        set(_link_flags -Wl,--strip-all)
    else()
        return()
    endif()

    foreach(_target IN LISTS ARGN)
        target_link_options(${_target} PRIVATE "$<$<CONFIG:Release,MinSizeRel>:${_link_flags}>")
    endforeach()
endfunction()

# Names the compiler program database of each static library after the library file and that of
# each object library after the target, and places it in the archive output directory.
function(_qwk_configure_build_flags_compile_pdb)
    # clang-cl embeds CodeView in the object files even with /Zi.
    if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
        return()
    endif()

    get_property(_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)

    if(_multi_config)
        set(_configs ${CMAKE_CONFIGURATION_TYPES})
    else()
        set(_configs ${CMAKE_BUILD_TYPE})
    endif()

    foreach(_target IN LISTS ARGN)
        get_target_property(_dir ${_target} ARCHIVE_OUTPUT_DIRECTORY)

        if(NOT _dir)
            get_target_property(_dir ${_target} BINARY_DIR)
        endif()

        get_target_property(_type ${_target} TYPE)
        get_target_property(_name ${_target} OUTPUT_NAME)

        if(NOT _name OR _type STREQUAL "OBJECT_LIBRARY")
            set(_name ${_target})
        endif()

        # A multi-config generator appends the configuration to both output directories alike.
        set_target_properties(${_target} PROPERTIES
            COMPILE_PDB_OUTPUT_DIRECTORY "${_dir}"
            COMPILE_PDB_NAME "${_name}"
        )

        # An object library produces no file of its own, therefore no postfix applies.
        if(_type STREQUAL "OBJECT_LIBRARY")
            continue()
        endif()

        # COMPILE_PDB_NAME accepts generator expressions only since CMake 4.1, therefore the
        # postfix of each configuration is set through COMPILE_PDB_NAME_<CONFIG>.
        foreach(_config IN LISTS _configs)
            string(TOUPPER "${_config}" _config)
            get_target_property(_postfix ${_target} ${_config}_POSTFIX)

            if(_postfix)
                set_target_properties(${_target} PROPERTIES
                    COMPILE_PDB_NAME_${_config} "${_name}${_postfix}"
                )
            endif()
        endforeach()
    endforeach()
endfunction()

# Sets an install RPATH relative to each target that finds the libraries in CMAKE_INSTALL_LIBDIR.
function(_qwk_configure_build_flags_rpath)
    if(NOT UNIX OR DEFINED CMAKE_INSTALL_RPATH)
        return()
    endif()

    include(GNUInstallDirs)

    if(APPLE)
        set(_origin "@loader_path")
    else()
        set(_origin "\$ORIGIN")
    endif()

    file(RELATIVE_PATH _bin_to_lib "${CMAKE_INSTALL_FULL_BINDIR}" "${CMAKE_INSTALL_FULL_LIBDIR}")

    foreach(_target IN LISTS ARGN)
        get_target_property(_type ${_target} TYPE)

        if(NOT _type STREQUAL "EXECUTABLE")
            set_target_properties(${_target} PROPERTIES INSTALL_RPATH "${_origin}")
            continue()
        endif()

        set(_path "${_bin_to_lib}")

        # The binary of a bundle is <bundle>.app/Contents/MacOS/<name> in the executable directory.
        if(APPLE)
            get_target_property(_bundle ${_target} MACOSX_BUNDLE)

            if(_bundle)
                set(_path "../../../${_path}")
            endif()
        endif()

        string(REGEX REPLACE "/$" "" _path "${_path}")

        if(_path)
            set(_path "${_origin}/${_path}")
        else()
            set(_path "${_origin}")
        endif()

        set_target_properties(${_target} PROPERTIES INSTALL_RPATH "${_path}")
    endforeach()
endfunction()
