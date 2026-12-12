# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

#[[
# Generates a relocatable Visual C++ property sheet and one import per configuration.
#
# qwk_add_msbuild_integration(
#     TEMPLATE <file>
#     BUILD_DIR <dir>
#     INSTALL_DIR <dir>
#     TARGETS <targets...>
# )
#
# TEMPLATE is relative to the current source directory. INSTALL_DIR is relative to the
# installation prefix. Each configuration uses the actual linker files of its targets.
# The function has no effect outside the MSVC ABI.
# Requires cmake/GetIntegrationPaths.cmake and the target metadata of cmake/AddLibrary.cmake.
#]]
# Both the installed property sheet and the MSBuild consumer use the compiler target,
# because the host architecture can differ from the target architecture.
if(MSVC)
    if(CMAKE_CXX_COMPILER_ARCHITECTURE_ID MATCHES "^([xX]64|[aA][mM][dD]64)$")
        set(QWK_MSBUILD_PLATFORM x64)
    elseif(CMAKE_CXX_COMPILER_ARCHITECTURE_ID MATCHES "^[xX]86$")
        set(QWK_MSBUILD_PLATFORM Win32)
    elseif(CMAKE_CXX_COMPILER_ARCHITECTURE_ID MATCHES "^[aA][rR][mM]64$")
        set(QWK_MSBUILD_PLATFORM ARM64)
    else()
        set(QWK_MSBUILD_PLATFORM)
    endif()
endif()

function(qwk_add_msbuild_integration)
    if(NOT MSVC)
        return()
    endif()

    set(options)
    set(oneValueArgs TEMPLATE BUILD_DIR INSTALL_DIR)
    set(multiValueArgs TARGETS)
    cmake_parse_arguments(FUNC "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})
    if(FUNC_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "qwk_add_msbuild_integration: unknown arguments: ${FUNC_UNPARSED_ARGUMENTS}")
    endif()
    foreach(_arg TEMPLATE BUILD_DIR INSTALL_DIR TARGETS)
        if(NOT FUNC_${_arg})
            message(FATAL_ERROR "qwk_add_msbuild_integration: ${_arg} is required")
        endif()
    endforeach()

    qwk_get_integration_paths(_prefix _init "${FUNC_INSTALL_DIR}")
    set(_sheet "${FUNC_BUILD_DIR}/QWindowKit.props")
    set(_config "${FUNC_BUILD_DIR}/QWindowKit.$<CONFIG>.props")
    configure_file("${FUNC_TEMPLATE}" "${_sheet}" @ONLY)

    # A module contributes its sources, definitions and Qt dependencies only if selected.
    set(_content "<Project xmlns=\"http://schemas.microsoft.com/developer/msbuild/2003\">\n")
    foreach(_target IN LISTS FUNC_TARGETS)
        get_property(_name TARGET ${_target} PROPERTY EXPORT_NAME)
        set(_qt "${QWK_${_name}_DIRECT_QT}")
        get_property(_define TARGET ${_target} PROPERTY QWK_STATIC_DEFINITION)
        get_property(_files TARGET ${_target} PROPERTY QWK_INIT_FILES)
        if(_define)
            string(APPEND _define ";")
        endif()
        set(_condition "")
        set(_libs "$<TARGET_LINKER_FILE_NAME:${_target}>;")
        if(_name STREQUAL "Core")
            get_property(_native TARGET QWKCore PROPERTY QWK_STATIC_SYSTEM_LIBS)
            foreach(_lib IN LISTS _native)
                string(APPEND _libs "${_lib}.lib;")
            endforeach()
        else()
            string(APPEND _content "  <PropertyGroup>
    <QwkHas${_name}>true</QwkHas${_name}>
    <QwkUse${_name} Condition=\"'$(QwkUse${_name})' == ''\">true</QwkUse${_name}>
  </PropertyGroup>\n")
            set(_condition " Condition=\"'$(QwkUse${_name})' == 'true'\"")
        endif()

        set(_qt_libs "")
        set(_qt_includes "")
        foreach(_module IN LISTS _qt)
            string(APPEND _qt_libs "$<TARGET_LINKER_FILE_NAME:Qt6::${_module}>;")
            string(APPEND _qt_includes "$(QwkQtDir)/include/Qt${_module};")
        endforeach()
        string(TOLOWER "${_qt}" _qt_names)
        string(APPEND _content "  <PropertyGroup${_condition}>
    <QwkLibraries>${_libs}$(QwkLibraries)</QwkLibraries>
    <QwkDefinitions>${_define}$(QwkDefinitions)</QwkDefinitions>
    <QwkQtModules>${_qt_names};$(QwkQtModules)</QwkQtModules>
    <QwkQtIncludes>${_qt_includes}$(QwkQtIncludes)</QwkQtIncludes>
    <QwkQtLibraries>${_qt_libs}$(QwkQtLibraries)</QwkQtLibraries>
  </PropertyGroup>\n")
        if(_files)
            string(APPEND _content "  <ItemGroup${_condition}>\n")
            foreach(_file IN LISTS _files)
                string(APPEND _content "    <ClCompile Include=\"$(MSBuildThisFileDirectory)${_init}/${_file}\">
      <PrecompiledHeader>NotUsing</PrecompiledHeader>
    </ClCompile>\n")
            endforeach()
            string(APPEND _content "  </ItemGroup>\n")
        endif()
    endforeach()
    string(APPEND _content "</Project>\n")
    file(GENERATE OUTPUT "${_config}" CONTENT "${_content}")
    install(FILES "${_sheet}" "${_config}" DESTINATION "${FUNC_INSTALL_DIR}")
endfunction()
