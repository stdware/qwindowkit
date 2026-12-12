/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file qwkquickglobal.h
 * @brief Export macro and QML type registration of QWKQuick.
 */

#pragma once

#include <QtCore/QtGlobal>

/**
 * @def QWK_QUICK_EXPORT
 * @brief Marks a declaration of QWKQuick for export from the shared library or import into a
 *        consumer.
 *
 * The macro expands to @c Q_DECL_EXPORT while QWKQuick itself is compiled, which the build
 * signals with @c QWK_QUICK_LIBRARY, and to @c Q_DECL_IMPORT in a consumer. It expands to nothing
 * if @c QWK_QUICK_STATIC is defined, which the CMake package defines for a static build.
 */
#ifndef QWK_QUICK_EXPORT
#  ifdef QWK_QUICK_STATIC
#    define QWK_QUICK_EXPORT
#  else
#    ifdef QWK_QUICK_LIBRARY
#      define QWK_QUICK_EXPORT Q_DECL_EXPORT
#    else
#      define QWK_QUICK_EXPORT Q_DECL_IMPORT
#    endif
#  endif
#endif

namespace QWK {

    /**
     * @brief Registers the QML module @c QWindowKit with the types @c WindowChrome, @c TitleBar
     *        and @c WindowButton.
     *
     * The supplied build integrations retain registration in shared and static builds.
     * For manual linking, call this function before the first import and retain the QML
     * resource initializers in static builds. Repeated calls have no additional effect.
     * QWindowKit installs no standalone QML plugin.
     *
     * @code
     * QWK::registerQmlTypes();
     * QQmlApplicationEngine engine;
     * engine.loadFromModule("MyApp", "Main");
     * @endcode
     */
    QWK_QUICK_EXPORT void registerQmlTypes();

}
