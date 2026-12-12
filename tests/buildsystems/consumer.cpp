/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * The CMake, qmake and MSBuild tests compile and link this program against the installed tree.
 * The MSBuild test also verifies the compiler definitions inherited through the property sheet.
 */

/*
 * qyieldcpu.h of Qt 6.9 uses __yield() without including its declaration. Recent Apple Clang
 * reports the call if qmake includes the Qt headers as non-system headers. The ARM intrinsics are
 * therefore included before the Qt headers, and only for ARM64, so that Intel and universal macOS
 * builds remain valid.
 */
#if defined(__APPLE__) && defined(__aarch64__) && defined(__clang__)
#  include <arm_acle.h>
#endif

#include <QWKCore/qwkconfig.h>
#include <QWKCore/qwkglobal.h>
#include <QWKCore/windowchrome.h>

#ifdef CONSUMER_USE_WIDGETS
#  include <QWKWidgets/titlebar.h>
#  include <QWKWidgets/widgetchrome.h>
#endif
#ifdef CONSUMER_USE_QUICK
#  include <QWKQuick/quickchrome.h>
#  include <QWKQuick/qwkquickglobal.h>
#endif

/*
 * The private headers are not installed. A consumer that finds one includes a stale or foreign
 * installation.
 */
#if __has_include(<QWKCore/private/windowchrome_p.h>)
#  error A private header of QWindowKit is installed.
#endif

#ifdef CONSUMER_MSBUILD
#  ifndef CONSUMER_INHERITED_DEFINITION
#    error The property sheet discarded inherited compiler definitions.
#  endif

#  ifdef CONSUMER_EXPECT_STATIC
#    ifndef QWK_CORE_STATIC
#      error The static property sheet did not define QWK_CORE_STATIC.
#    endif
#    if defined(CONSUMER_USE_WIDGETS) && !defined(QWK_WIDGETS_STATIC)
#      error The static property sheet did not define QWK_WIDGETS_STATIC.
#    endif
#    if defined(CONSUMER_USE_QUICK) && !defined(QWK_QUICK_STATIC)
#      error The static property sheet did not define QWK_QUICK_STATIC.
#    endif
#  else
#    if defined(QWK_CORE_STATIC) || defined(QWK_WIDGETS_STATIC) || defined(QWK_QUICK_STATIC)
#      error The shared property sheet must not define static import macros.
#    endif
#  endif

#endif

int main() {
    /*
     * Reading the metaobjects and calling exported functions keep the linker references in
     * optimized builds as well. A comparison of their addresses alone can be optimized away.
     */
    int result = QWK::WindowChrome::staticMetaObject.className()[0];
    result += QWK::WindowChrome::isEffectSupported(QWK::WindowChrome::NoEffect);
#ifdef CONSUMER_USE_WIDGETS
    result += QWK::WidgetChrome::staticMetaObject.className()[0];
    result += QWK::TitleBar::staticMetaObject.className()[0];
    result += QWK::WidgetChrome::role(nullptr);
#endif
#ifdef CONSUMER_USE_QUICK
    result += QWK::QuickChrome::staticMetaObject.className()[0];
    result += QWK::QuickChrome::role(nullptr);
    void (*volatile registration)() = &QWK::registerQmlTypes;
    result += registration != nullptr;
#endif
    return result;
}
