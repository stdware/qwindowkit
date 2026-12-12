/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file qwkwidgetsglobal.h
 * @brief Export macro of QWKWidgets.
 */

#pragma once

#include <QtCore/QtGlobal>

/**
 * @def QWK_WIDGETS_EXPORT
 * @brief Marks a declaration of QWKWidgets for export from the shared library or import into a
 *        consumer.
 *
 * The macro expands to @c Q_DECL_EXPORT while QWKWidgets itself is compiled, which the build
 * signals with @c QWK_WIDGETS_LIBRARY, and to @c Q_DECL_IMPORT in a consumer. It expands to
 * nothing if @c QWK_WIDGETS_STATIC is defined, which the CMake package defines for a static
 * build.
 */
#ifndef QWK_WIDGETS_EXPORT
#  ifdef QWK_WIDGETS_STATIC
#    define QWK_WIDGETS_EXPORT
#  else
#    ifdef QWK_WIDGETS_LIBRARY
#      define QWK_WIDGETS_EXPORT Q_DECL_EXPORT
#    else
#      define QWK_WIDGETS_EXPORT Q_DECL_IMPORT
#    endif
#  endif
#endif
