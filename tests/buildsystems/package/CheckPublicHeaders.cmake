# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

# The expected headers are independent of source selection. The former directory existence
# checks skipped an enabled UI module if its entire header directory was missing.
cmake_minimum_required(VERSION 3.21)
include("${CMAKE_CURRENT_LIST_DIR}/../testing/ConsumerBuildCommon.cmake")
qwk_require_variables(INCLUDE_DIR MODULES)

get_filename_component(_include_root "${INCLUDE_DIR}" DIRECTORY)
file(GLOB_RECURSE _private RELATIVE "${_include_root}" "${_include_root}/*_p.h")
file(GLOB _private_dirs LIST_DIRECTORIES true "${INCLUDE_DIR}/*/private")
if(_private OR _private_dirs)
    message(FATAL_ERROR "Installed private headers or directories: ${_private} ${_private_dirs}")
endif()

set(_Core qwkglobal.h qwkconfig.h windowchrome.h)
set(_Widgets qwkwidgetsglobal.h widgetchrome.h titlebar.h)
set(_Quick qwkquickglobal.h quickchrome.h)
foreach(_module IN LISTS MODULES)
    qwk_require_variables(_${_module})
    foreach(_header IN LISTS _${_module})
        if(NOT EXISTS "${INCLUDE_DIR}/QWK${_module}/${_header}")
            message(FATAL_ERROR "Public header QWK${_module}/${_header} is not installed")
        endif()
    endforeach()
endforeach()
