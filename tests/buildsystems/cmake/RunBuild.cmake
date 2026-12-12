# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

# Configures and builds the CMake consumer project against a staged install tree.
#
# cmake -D SOURCE_DIR=... -D INSTALL_PREFIX=... -D QT_PREFIX=... -D WORK_DIR=...
#       -D BUILD_CONFIG=Debug -D GENERATOR=... -D CMAKE_MAKE_TOOL=... -D CXX_COMPILER=...
#       -D USE_WIDGETS=ON|OFF -P cmake/RunBuild.cmake

include("${CMAKE_CURRENT_LIST_DIR}/../testing/ConsumerBuildCommon.cmake")

qwk_require_variables(INSTALL_PREFIX QT_PREFIX USE_WIDGETS)
qwk_reset_consumer_directory()
qwk_consumer_configure_command(_configure "${INSTALL_PREFIX}"
    "-DQWK_PREFIX=${INSTALL_PREFIX}" "-DQT_PREFIX=${QT_PREFIX}" "-DQWK_USE_WIDGETS=${USE_WIDGETS}")
qwk_run_step("cmake configure" 120 ${_configure})
qwk_build_consumer(240)
