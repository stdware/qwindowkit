/*
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2025-2027 Wing-summer (wingsummer)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "qwkx11_p.h"

#ifdef QWK_HAS_X11_BACKEND
#  include <QtCore/QLibrary>

using namespace Qt::StringLiterals;

namespace QWK {
    namespace Private {

        X11API::X11API() {
#  if defined(__CYGWIN__)
            const QString libName = u"libX11-6.so"_s;
#  elif defined(__OpenBSD__) || defined(__NetBSD__)
            const QString libName = u"libX11.so"_s;
#  else
            const QString libName = u"libX11.so.6"_s;
#  endif
            QLibrary x11lib(libName);
            if (x11lib.load()) {
                XInternAtom =
                    reinterpret_cast<X11API::XInternAtomFn>(x11lib.resolve("XInternAtom"));
                XSendEvent = reinterpret_cast<X11API::XSendEventFn>(x11lib.resolve("XSendEvent"));
                XFlush = reinterpret_cast<X11API::XFlushFn>(x11lib.resolve("XFlush"));
                XUngrabPointer =
                    reinterpret_cast<X11API::XUngrabPointerFn>(x11lib.resolve("XUngrabPointer"));
                XDefaultRootWindow = reinterpret_cast<X11API::XDefaultRootWindowFn>(
                    x11lib.resolve("XDefaultRootWindow"));
            }
        }

        const X11API &x11API() {
            static const X11API functions;
            return functions;
        }

    }
}
#endif // QWK_HAS_X11_BACKEND
