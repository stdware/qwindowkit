/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <QtCore/QString>
#include <QtCore/QtGlobal>
#include <QtGui/QGuiApplication>

namespace QwkTest {

    /** @brief Returns the message handler that the filter forwards to, which is that of Qt Test. */
    inline QtMessageHandler &forwardedMessageHandler() {
        static QtMessageHandler handler = nullptr;
        return handler;
    }

    /**
     * @brief Drops a warning that reports a limitation of the offscreen platform plugin and
     *        forwards every other message.
     *
     * The offscreen plugin does not implement QPlatformWindow::propagateSizeHints(), and the
     * default implementation warns at every size constraint of a window, also at the constraints
     * that a layout sets. On macOS, the font database warns about the time that it spends on the
     * default family "Sans Serif" of the plugin. Both warnings concern the test platform and not
     * QWindowKit.
     */
    inline void filterOffscreenWarning(QtMsgType type, const QMessageLogContext &context,
                                       const QString &message) {
        if (type == QtWarningMsg && QGuiApplication::platformName() == u"offscreen") {
            if (message == u"This plugin does not support propagateSizeHints()")
                return;
#if defined(Q_OS_WINDOWS)
            // The offscreen font database searches the Qt installation for fonts on Windows.
            if (message.startsWith(u"QFontDatabase: Cannot find font directory ") &&
                message.contains(u"Note that Qt no longer ships fonts."))
                return;
#endif
            if (qstrcmp(context.category, "qt.qpa.fonts") == 0 &&
                message.startsWith(u"Populating font family aliases took")) {
                return;
            }
        }
        forwardedMessageHandler()(type, context, message);
    }

    /**
     * @brief Installs filterOffscreenWarning() in front of the message handler of Qt Test.
     *
     * The function is called in initTestCase(), because Qt Test installs its handler when the test
     * run starts and restores the previous handler when the run ends. QTest::ignoreMessage() and
     * QTest::failOnWarning() keep working, because the filter forwards the remaining messages to
     * the handler of Qt Test. CI fails a test run that prints any other warning.
     */
    inline void dropOffscreenPlatformWarnings() {
        if (!forwardedMessageHandler())
            forwardedMessageHandler() = qInstallMessageHandler(filterOffscreenWarning);
    }

}
