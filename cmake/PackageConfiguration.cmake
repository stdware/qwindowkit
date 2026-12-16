# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

#[[
# Appends the configuration selected with cpack -C to the binary archive name.
#
# Loaded through CPACK_PROJECT_CONFIG_FILE for multi-configuration generators.
# Source archives have no CMake install project.
#]]
if(CPACK_INSTALL_CMAKE_PROJECTS AND CPACK_BUILD_CONFIG)
    string(REPLACE ";" "-" _config "${CPACK_BUILD_CONFIG}")
    string(APPEND CPACK_PACKAGE_FILE_NAME "-${_config}")
endif()
