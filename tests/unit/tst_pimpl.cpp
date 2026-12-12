/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include <QtCore/QObject>
#include <QtTest/QTest>
#include <QWKCore/private/windowchrome_p.h>
#ifdef TEST_WIDGETS
#  include <QWKWidgets/private/titlebar_p.h>
#  include <QWKWidgets/private/widgetchrome_p.h>
#endif
#ifdef TEST_QUICK
#  include <QWKQuick/private/quickchrome_p.h>
#  include <QWKQuick/private/quickchromeattached_p.h>
#endif

#include <memory>
#include <type_traits>

/*
 * The checks of the PImpl form in docs/Development.md that the compiler can evaluate. A violation
 * fails the build of the test.
 */
namespace {

    // Makes the protected d_ptr of Public accessible to decltype.
    template <class Public>
    struct DPtrOf : Public {
        using Public::d_ptr;
        using Public::event;
    };

    // Q_DECLARE_PUBLIC in a derived implementation requires access to the root q_ptr.
    template <class Private>
    struct QPtrOf : Private {
        using Private::q_ptr;
    };

    // A private class: virtual destructor, no copying, not a QObject.
    template <class Private>
    constexpr bool isPrivateClass() {
        return std::has_virtual_destructor_v<Private> && !std::is_copy_constructible_v<Private> &&
               !std::is_copy_assignable_v<Private> && !std::is_move_constructible_v<Private> &&
               !std::is_move_assignable_v<Private> && !std::is_base_of_v<QObject, Private>;
    }

    // A public class that holds the private class Private in d_ptr and nothing else.
    template <class Public, class Base, class Private>
    constexpr bool isPublicClass() {
        return std::is_same_v<decltype(&DPtrOf<Public>::event), bool (Public::*)(QEvent *)> &&
               std::is_same_v<decltype(&QPtrOf<Private>::q_ptr), Public * Private::*> &&
               std::is_same_v<decltype(DPtrOf<Public>::d_ptr), const std::unique_ptr<Private>> &&
               sizeof(Public) == sizeof(Base) + sizeof(std::unique_ptr<Private>);
    }

    // A derived public class without data members, whose private class derives from BasePrivate.
    template <class Public, class Base, class Private, class BasePrivate>
    constexpr bool isDerivedPublicClass() {
        return std::is_base_of_v<Base, Public> && std::is_base_of_v<BasePrivate, Private> &&
               std::is_same_v<decltype(&DPtrOf<Public>::d_ptr), decltype(&DPtrOf<Base>::d_ptr)> &&
               std::is_same_v<decltype(&QPtrOf<Private>::q_ptr),
                              decltype(&QPtrOf<BasePrivate>::q_ptr)> &&
               std::is_same_v<decltype(&DPtrOf<Public>::event), bool (Public::*)(QEvent *)> &&
               sizeof(Public) == sizeof(Base);
    }

}

using namespace QWK;

static_assert(sizeof(ChromeSettings) == sizeof(void *));
static_assert(std::is_nothrow_move_constructible_v<ChromeSettings>);
static_assert(std::is_nothrow_move_assignable_v<ChromeSettings>);
static_assert(isPrivateClass<WindowChromePrivate>());
static_assert(isPublicClass<WindowChrome, QObject, WindowChromePrivate>());

#ifdef TEST_WIDGETS
static_assert(isPrivateClass<WidgetChromePrivate>());
static_assert(
    isDerivedPublicClass<WidgetChrome, WindowChrome, WidgetChromePrivate, WindowChromePrivate>());
static_assert(isPrivateClass<TitleBarPrivate>());
static_assert(isPublicClass<TitleBar, QWidget, TitleBarPrivate>());
#endif

#ifdef TEST_QUICK
static_assert(sizeof(QuickChromeAttached) == sizeof(QObject) + sizeof(void *));
static_assert(isPrivateClass<QuickChromePrivate>());
static_assert(
    isDerivedPublicClass<QuickChrome, WindowChrome, QuickChromePrivate, WindowChromePrivate>());
#endif

namespace {
    struct DerivedPrivate final : WindowChromePrivate {
        explicit DerivedPrivate(int &count) : destructions(count) {
        }
        ~DerivedPrivate() override;
        int &destructions;
        Q_DISABLE_COPY_MOVE(DerivedPrivate)
    };

    DerivedPrivate::~DerivedPrivate() {
        ++destructions;
    }

    class DerivedChrome final : public WindowChrome {
        Q_OBJECT
    public:
        DerivedChrome(DerivedPrivate &d, QObject *host) : WindowChrome(d, host) {
        }
        ~DerivedChrome() override;
        [[nodiscard]] WindowChromePrivate *implementation() const {
            return d_ptr.get();
        }

    private:
        Q_DISABLE_COPY_MOVE(DerivedChrome)
    };

    DerivedChrome::~DerivedChrome() = default;
}

class tst_PImpl final : public QObject {
    Q_OBJECT
public:
    tst_PImpl() = default;
    ~tst_PImpl() override;

private Q_SLOTS:
    void derivedPrivateLifetime() {
        QObject host;
        int destructions = 0;
        {
            const auto implementation = new DerivedPrivate(destructions);
            DerivedChrome chrome(*implementation, &host);
            QCOMPARE(chrome.implementation(), implementation);
            QCOMPARE(implementation->publicObject(), &chrome);
            QCOMPARE(destructions, 0);
        }
        QCOMPARE(destructions, 1);
    }

private:
    Q_DISABLE_COPY_MOVE(tst_PImpl)
};

tst_PImpl::~tst_PImpl() = default;

QTEST_APPLESS_MAIN(tst_PImpl)

#include "tst_pimpl.moc"
