/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file qwkglobal.h
 * @brief Export macro of QWKCore and the macros shared by the public headers.
 */

#pragma once

#include <QtCore/QtGlobal>

/**
 * @def QWK_CORE_EXPORT
 * @brief Marks a declaration of QWKCore for export from the shared library or import into a
 *        consumer.
 *
 * The macro expands to @c Q_DECL_EXPORT while QWKCore itself is compiled, which the build
 * signals with @c QWK_CORE_LIBRARY, and to @c Q_DECL_IMPORT in a consumer. It expands to nothing
 * if @c QWK_CORE_STATIC is defined, which the CMake package defines for a static build.
 */
#ifndef QWK_CORE_EXPORT
#  ifdef QWK_CORE_STATIC
#    define QWK_CORE_EXPORT
#  else
#    ifdef QWK_CORE_LIBRARY
#      define QWK_CORE_EXPORT Q_DECL_EXPORT
#    else
#      define QWK_CORE_EXPORT Q_DECL_IMPORT
#    endif
#  endif
#endif

/**
 * @def QWINDOWKIT_CONFIG(feature)
 * @brief Evaluates to whether the compile-time switch @c QWINDOWKIT_<feature> of the build is
 *        enabled.
 *
 * The switches are defined in @c <QWKCore/qwkconfig.h> with the value 1 if enabled and -1
 * otherwise. The expansion divides by the switch, therefore a misspelled or undefined switch is
 * a compile error instead of evaluating to false.
 *
 * @code
 * #include <QWKCore/qwkglobal.h>
 * #include <QWKCore/qwkconfig.h>
 *
 * #if QWINDOWKIT_CONFIG(ENABLE_WINDOWS_SYSTEM_BORDERS)
 * // QWindowKit supplies the missing top border on Windows 10.
 * #endif
 * @endcode
 */
#ifndef QWINDOWKIT_CONFIG
#  define QWINDOWKIT_CONFIG(feature) ((1 / QWINDOWKIT_##feature) == 1)
#endif

/**
 * @namespace QWK
 * @brief Namespace of all classes and functions of QWindowKit.
 */
