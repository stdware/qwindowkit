/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include <QtCore/QPointer>
#include <QtCore/QRegularExpression>
#include <QtGui/QGuiApplication>
#include <QtGui/QWindow>
#include <QtTest/QTest>
#include <QtWidgets/QApplication>
#include <QtWidgets/QWidget>

#include <QWKCore/qwkconfig.h>
#include <QWKCore/windowchrome.h>
#include <QWKCore/private/backendregistry_p.h>
#include <QWKCore/private/qwkwindowsextra_p.h>
#include <QWKCore/private/win32backend_p.h>
#include <QWKWidgets/widgetchrome.h>

#include <algorithm>
#include <memory>

using namespace Qt::StringLiterals;

using QWK::WindowChrome;

namespace {

    class FakeDwmApi;
    FakeDwmApi *dwm = nullptr;
    QPointer<QWK::Win32Backend> lastBackend;

    /**
     * @brief DWM interface whose calls are recorded instead of executed.
     *
     * The capabilities and the failures of the calls are configurable, so that every path of the
     * effects runs on every version of Windows.
     */
    class FakeDwmApi final : public QWK::Win32DwmApi {
    public:
        FakeDwmApi() {
            dwm = this;
        }
        ~FakeDwmApi() override;

        /** @brief DWM calls retained across the destruction of the backend at disabling. */
        const std::shared_ptr<QStringList> calls = std::make_shared<QStringList>();

        /** @brief Kinds of calls that fail, such as @c "backdrop" and @c "attribute". */
        QStringList failing;

        /** @brief Whether DWMWA_SYSTEMBACKDROP_TYPE is available, as on Windows 11 22H2. */
        bool modern = true;

        /** @brief Whether the undocumented Mica attribute of Windows 11 21H2 is available. */
        bool legacyMica = true;

        /** @brief Whether the accent policy provides acrylic on Windows 11 before 22H2. */
        bool legacyAcrylic = true;

        /** @brief Whether DWMWA_BORDER_COLOR is available. */
        bool borderColor = true;

        /** @brief Whether DWMWA_WINDOW_CORNER_PREFERENCE is available. */
        bool windowCorners = true;

    protected:
        bool extendFrameMargins(const QMargins &margins) override {
            *calls << u"margins %1 %2 %3 %4"_s.arg(margins.left())
                          .arg(margins.top())
                          .arg(margins.right())
                          .arg(margins.bottom());
            return !failing.contains(u"margins"_s);
        }
        [[nodiscard]] QWK::Win32EffectCapabilities effectCapabilities() const override {
            return {modern, legacyMica, legacyAcrylic, true};
        }
        HRESULT setSystemBackdrop(int type) override {
            *calls << u"backdrop %1"_s.arg(type);
            return failing.contains(u"backdrop"_s) ? E_FAIL : S_OK;
        }
        HRESULT setWindowDwmAttribute(DWORD attribute, const void *value, DWORD size) override {
            quint32 data = 0;
            std::memcpy(&data, value, std::min<DWORD>(size, sizeof(data)));
            *calls << u"attribute %1 %2"_s.arg(attribute).arg(data);
            return failing.contains(u"attribute"_s) ? E_FAIL : S_OK;
        }
        bool setBlurBehind(bool enable) override {
            *calls << u"blur %1"_s.arg(int(enable));
            return !failing.contains(u"blur"_s);
        }
        bool setAccentPolicy(const QWK::ACCENT_POLICY &policy) override {
            *calls << u"accent %1"_s.arg(int(policy.dwAccentState));
            return !failing.contains(u"accent"_s);
        }
        [[nodiscard]] bool supportsBorderColor() const override {
            return borderColor;
        }
        [[nodiscard]] bool supportsWindowCornerPreference() const override {
            return windowCorners;
        }

    private:
        Q_DISABLE_COPY_MOVE(FakeDwmApi)
    };

    FakeDwmApi::~FakeDwmApi() {
        if (dwm == this)
            dwm = nullptr;
    }

    /** @brief Descriptor for the backend with recorded DWM calls. */
    const QWK::BackendDescriptor fakeDescriptor = {
        "win32",
        [](const QString &) { return true; },
        [](QWK::BackendContext context) -> QWK::PlatformBackend * {
            auto backend = new QWK::Win32Backend(context, std::make_unique<FakeDwmApi>());
            lastBackend = backend;
            return backend;
        },
        [](WindowChrome::Effect) { return true; },
        [](WindowChrome::Feature) { return true; },
    };

    /**
     * @brief Returns the recorded frame margins without an effect, which keep the shadow without
     *        the system border.
     */
    QString baseMargins() {
        return QWINDOWKIT_CONFIG(ENABLE_WINDOWS_SYSTEM_BORDERS) ? u"margins 0 0 0 0"_s
                                                                : u"margins 1 1 1 1"_s;
    }

    /**
     * @brief Recorded frame margins of a material, which extend the frame into the whole client
     *        area.
     */
    const QString kMaterialMargins = u"margins 65536 0 0 0"_s;
}

/*
 * Tests of the DWM effects and of the border color of the Windows backend with recorded DWM calls:
 * the calls of each effect on the modern and the legacy path, the order of a switch between
 * effects, the rollback of a failure, and the restoration when the chrome is disabled.
 */
class Win32EffectsTest final : public QObject {
    Q_OBJECT
public:
    Win32EffectsTest() = default;
    ~Win32EffectsTest() override;

private:
    const QWK::BackendOverride selection{fakeDescriptor};
    std::unique_ptr<QWindow> window;
    QPointer<WindowChrome> chrome;

    [[nodiscard]] QWK::Win32Backend *backend() const {
        return lastBackend;
    }

    /** @brief Returns the recorded calls and clears the record. */
    QStringList takeCalls() {
        return std::exchange(*dwm->calls, {});
    }

    void checkBackdropRemoved() {
        QCOMPARE(chrome->activeEffect(), WindowChrome::NoEffect);
        QCOMPARE(takeCalls(),
                 (QStringList{u"backdrop %1"_s.arg(QWK::kBackdropAuto), baseMargins()}));
    }

private Q_SLOTS:
    void init() {
        window = std::make_unique<QWindow>();
        window->resize(320, 240);
        chrome = WindowChrome::of(window.get());
        window->create();
        QVERIFY(backend());
        QVERIFY(backend()->windowId());
        // The attachment extends the frame by the base margins.
        const auto calls = takeCalls();
        QVERIFY(calls.contains(baseMargins()));
        QVERIFY(!calls.contains(u"attribute 33 0"_s));
    }

    void cleanup() {
        window.reset();
    }

    void micaUsesTheSystemBackdrop() {
        chrome->setEffect(WindowChrome::Mica);
        QCOMPARE(chrome->activeEffect(), WindowChrome::Mica);
        QCOMPARE(takeCalls(),
                 (QStringList{kMaterialMargins, u"backdrop %1"_s.arg(QWK::kBackdropMainWindow)}));
        chrome->setEffect(WindowChrome::MicaAlt);
        QCOMPARE(chrome->activeEffect(), WindowChrome::MicaAlt);
        QCOMPARE(takeCalls(),
                 (QStringList{u"backdrop %1"_s.arg(QWK::kBackdropAuto), baseMargins(),
                              kMaterialMargins, u"backdrop %1"_s.arg(QWK::kBackdropTabbedWindow)}));
    }

    void switchingDisablesTheActiveEffectFirst() {
        chrome->setEffect(WindowChrome::Blur);
        QCOMPARE(takeCalls(), QStringList{u"blur 1"_s});
        chrome->setEffect(WindowChrome::Acrylic);
        QCOMPARE(chrome->activeEffect(), WindowChrome::Acrylic);
        QCOMPARE(takeCalls(), (QStringList{u"blur 0"_s, baseMargins(), kMaterialMargins,
                                           u"backdrop %1"_s.arg(QWK::kBackdropTransientWindow)}));
        chrome->resetEffect();
        checkBackdropRemoved();
    }

    void legacyPathsOfWindows11Build22000() {
        dwm->modern = false;
        chrome->setEffect(WindowChrome::Mica);
        QCOMPARE(chrome->activeEffect(), WindowChrome::Mica);
        QCOMPARE(takeCalls(),
                 (QStringList{kMaterialMargins, u"attribute %1 1"_s.arg(QWK::kDwmMicaEffect)}));
        chrome->setEffect(WindowChrome::Acrylic);
        QCOMPARE(chrome->activeEffect(), WindowChrome::Acrylic);
        QCOMPARE(takeCalls(), (QStringList{u"attribute %1 0"_s.arg(QWK::kDwmMicaEffect),
                                           baseMargins(), kMaterialMargins,
                                           u"accent %1"_s.arg(QWK::kAccentAcrylicBlurBehind)}));

        // Mica Alt requires the system backdrop.
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"not available"_s));
        chrome->setEffect(WindowChrome::MicaAlt);
        QCOMPARE(chrome->effect(), WindowChrome::MicaAlt);
        QCOMPARE(chrome->activeEffect(), WindowChrome::NoEffect);
        QCOMPARE(takeCalls(),
                 (QStringList{u"accent %1"_s.arg(QWK::kAccentDisabled), baseMargins()}));
    }

    void unsupportedRequestClearsAnExistingMaterial() {
        chrome->setEffect(WindowChrome::Mica);
        QCOMPARE(chrome->activeEffect(), WindowChrome::Mica);
        takeCalls();
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"not available"_s));
        chrome->setEffect(WindowChrome::LiquidGlass);
        checkBackdropRemoved();
        chrome->setEnabled(false);
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"not available"_s));
        chrome->resetEnabled();
        QCOMPARE(chrome->effect(), WindowChrome::LiquidGlass);
        QCOMPARE(chrome->activeEffect(), WindowChrome::NoEffect);
    }

    void unavailableEffectMakesNoCall() {
        dwm->modern = false;
        dwm->legacyMica = false;
        dwm->legacyAcrylic = false;
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"not available"_s));
        chrome->setEffect(WindowChrome::Mica);
        QCOMPARE(chrome->activeEffect(), WindowChrome::NoEffect);
        QVERIFY(takeCalls().isEmpty());
    }

    void legacyFailures_data() {
        QTest::addColumn<WindowChrome::Effect>("effect");
        QTest::addColumn<QString>("operation");
        QTest::addColumn<QString>("enable");
        QTest::addColumn<QString>("disable");
        QTest::newRow("blur") << WindowChrome::Blur << u"blur"_s << u"blur 1"_s << u"blur 0"_s;
        QTest::newRow("acrylic") << WindowChrome::Acrylic << u"accent"_s
                                 << u"accent %1"_s.arg(QWK::kAccentAcrylicBlurBehind)
                                 << u"accent %1"_s.arg(QWK::kAccentDisabled);
        QTest::newRow("mica") << WindowChrome::Mica << u"attribute"_s
                              << u"attribute %1 1"_s.arg(QWK::kDwmMicaEffect)
                              << u"attribute %1 0"_s.arg(QWK::kDwmMicaEffect);
    }

    void legacyFailures() {
        QFETCH(WindowChrome::Effect, effect);
        QFETCH(QString, operation);
        QFETCH(QString, enable);
        QFETCH(QString, disable);
        dwm->modern = false;
        QStringList enabling;
        if (effect != WindowChrome::Blur)
            enabling << kMaterialMargins;
        enabling << enable;
        dwm->failing << operation;
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"Failed to enable the effect"_s));
        chrome->setEffect(effect);
        QCOMPARE(chrome->effect(), effect);
        QCOMPARE(chrome->activeEffect(), WindowChrome::NoEffect);
        QCOMPARE(takeCalls(), enabling + QStringList{baseMargins()});
        dwm->failing.clear();
        chrome->resetEffect();
        chrome->setEffect(effect);
        QCOMPARE(chrome->activeEffect(), effect);
        QCOMPARE(takeCalls(), enabling);
        dwm->failing << operation;
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"Disabling the effect"_s));
        const auto next = effect == WindowChrome::Blur ? WindowChrome::Acrylic : WindowChrome::Blur;
        chrome->setEffect(next);
        QCOMPARE(chrome->effect(), next);
        QCOMPARE(chrome->activeEffect(), effect);
        QCOMPARE(takeCalls(), QStringList{disable});
        dwm->failing.clear();
        chrome->resetEffect();
        QCOMPARE(chrome->activeEffect(), WindowChrome::NoEffect);
        QCOMPARE(takeCalls(), (QStringList{disable, baseMargins()}));
    }

    void failedReplayRetriesOnTheNextSurface() {
        chrome->setEffect(WindowChrome::Blur);
        window->destroy();
        QVERIFY(dwm);
        takeCalls();
        dwm->failing << u"blur"_s;
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"Failed to enable the effect"_s));
        window->create();
        QCOMPARE(chrome->effect(), WindowChrome::Blur);
        QCOMPARE(chrome->activeEffect(), WindowChrome::NoEffect);
        QCOMPARE(takeCalls().count(u"blur 1"_s), 1);
        dwm->failing.clear();
        window->destroy();
        window->create();
        QCOMPARE(chrome->activeEffect(), WindowChrome::Blur);
        QCOMPARE(takeCalls().count(u"blur 1"_s), 1);
    }

    void failedDisablePreservesTheLastConfirmedEffect() {
        chrome->setEffect(WindowChrome::Mica);
        takeCalls();
        dwm->failing << u"backdrop"_s;
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"Disabling the effect"_s));
        chrome->setEffect(WindowChrome::Acrylic);
        QCOMPARE(chrome->effect(), WindowChrome::Acrylic);
        QCOMPARE(chrome->activeEffect(), WindowChrome::Mica);
        QCOMPARE(takeCalls(), QStringList{u"backdrop %1"_s.arg(QWK::kBackdropAuto)});
        dwm->failing.clear();
        chrome->resetEffect();
        checkBackdropRemoved();
    }

    void retryRestoringMaterialMargins() {
        chrome->setEffect(WindowChrome::Mica);
        takeCalls();
        dwm->failing << u"margins"_s;
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"restore the frame margins"_s));
        chrome->setEffect(WindowChrome::Acrylic);
        checkBackdropRemoved();
        dwm->failing.clear();
        chrome->resetEffect();
        QCOMPARE(takeCalls(), QStringList{baseMargins()});
    }

    void failedEffectRestoresTheMargins() {
        dwm->failing = QStringList{u"backdrop"_s};
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"Failed to enable the effect"_s));
        chrome->setEffect(WindowChrome::Mica);
        QCOMPARE(chrome->activeEffect(), WindowChrome::NoEffect);
        QCOMPARE(takeCalls(),
                 (QStringList{kMaterialMargins, u"backdrop %1"_s.arg(QWK::kBackdropMainWindow),
                              baseMargins()}));
    }

    void failedMarginsSkipTheEffect() {
        dwm->failing = QStringList{u"margins"_s};
        QTest::ignoreMessage(QtWarningMsg,
                             QRegularExpression(u"Failed to extend the frame margins"_s));
        chrome->setEffect(WindowChrome::Acrylic);
        QCOMPARE(chrome->activeEffect(), WindowChrome::NoEffect);
        QCOMPARE(takeCalls(), QStringList{kMaterialMargins});
    }

    void borderColorAndItsDefault() {
        chrome->setBorderColor(QColor(0x11, 0x22, 0x33));
        if constexpr (!QWINDOWKIT_CONFIG(ENABLE_WINDOWS_SYSTEM_BORDERS)) {
            // A plain QWindow has no component that draws the border.
            QVERIFY(takeCalls().isEmpty());
            chrome->resetBorderColor();
            QVERIFY(takeCalls().isEmpty());

            QWidget widget;
            const auto drawn = QWK::WidgetChrome::of(&widget);
            drawn->setBorderColor(Qt::red);
            const auto hwnd = reinterpret_cast<HWND>(widget.winId());
            const auto hide = u"attribute 34 %1"_s.arg(0xFFFFFFFEu);
            const auto restore = u"attribute 34 %1"_s.arg(0xFFFFFFFFu);
            QVERIFY(takeCalls().contains(hide));
            drawn->setBorderColor(Qt::green);
            QVERIFY(takeCalls().isEmpty());
            drawn->setBorderWidth(0);
            QCOMPARE(takeCalls(), QStringList{restore});
            drawn->resetBorderWidth();
            QCOMPARE(takeCalls(), QStringList{hide});
            drawn->resetBorderColor();
            QCOMPARE(takeCalls(), QStringList{restore});
            drawn->setBorderColor(Qt::red);
            QCOMPARE(takeCalls(), QStringList{hide});
            backend()->detach();
            QVERIFY(takeCalls().contains(restore));
            backend()->attach(reinterpret_cast<WId>(hwnd));
            QVERIFY(takeCalls().contains(hide));
            return;
        }
        QCOMPARE(
            takeCalls(),
            QStringList{u"attribute %1 %2"_s.arg(QWK::kDwmBorderColor).arg(RGB(0x11, 0x22, 0x33))});
        // DWMWA_COLOR_DEFAULT restores the color of the system.
        chrome->resetBorderColor();
        QCOMPARE(takeCalls(),
                 QStringList{u"attribute %1 %2"_s.arg(QWK::kDwmBorderColor).arg(0xFFFFFFFFu)});
        dwm->borderColor = false;
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"border color"_s));
        chrome->setBorderColor(Qt::red);
        QVERIFY(takeCalls().isEmpty());
    }

    void windowCornerPreference() {
        const auto radius = backend()->drawnBorderRadius();
        QVERIFY(radius > 0);
        // Attribute 33 and values 0 through 3 are the public DWM constants.
        chrome->setWindowCornerPreference(WindowChrome::SquareCorners);
        chrome->setWindowCornerPreference(WindowChrome::SquareCorners);
        QCOMPARE(takeCalls(), QStringList{u"attribute 33 1"_s});
        QCOMPARE(backend()->drawnBorderRadius(), 0);
        chrome->setWindowCornerPreference(WindowChrome::RoundedCorners);
        QCOMPARE(takeCalls(), QStringList{u"attribute 33 2"_s});
        QCOMPARE(backend()->drawnBorderRadius(), radius);
        chrome->setWindowCornerPreference(WindowChrome::SmallRoundedCorners);
        QCOMPARE(takeCalls(), QStringList{u"attribute 33 3"_s});
        QCOMPARE(backend()->drawnBorderRadius(), radius / 2);
        chrome->resetWindowCornerPreference();
        QCOMPARE(takeCalls(), QStringList{u"attribute 33 0"_s});
        QCOMPARE(backend()->drawnBorderRadius(), radius);

        dwm->windowCorners = false;
        chrome->setWindowCornerPreference(WindowChrome::SquareCorners);
        QCOMPARE(chrome->windowCornerPreference(), WindowChrome::SquareCorners);
        QVERIFY(takeCalls().isEmpty());

        dwm->windowCorners = true;
        dwm->failing << u"attribute"_s;
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"window corner preference"_s));
        chrome->setWindowCornerPreference(WindowChrome::RoundedCorners);
        QCOMPARE(takeCalls(), QStringList{u"attribute 33 2"_s});
        dwm->failing.clear();
        const auto id = backend()->windowId();
        backend()->detach();
        QVERIFY(!takeCalls().contains(u"attribute 33 0"_s));
        backend()->attach(id);
        QVERIFY(takeCalls().contains(u"attribute 33 2"_s));
        backend()->detach();
        QVERIFY(takeCalls().contains(u"attribute 33 0"_s));
    }

    void recreationAppliesTheSettingsAgain() {
        chrome->setEffect(WindowChrome::Mica);
        chrome->setBorderColor(Qt::red);
        chrome->setWindowCornerPreference(WindowChrome::SmallRoundedCorners);
        takeCalls();
        window->destroy();
        window->create();
        QVERIFY(backend()->windowId());
        const auto calls = takeCalls();
        QVERIFY(calls.contains(kMaterialMargins));
        QVERIFY(calls.contains(u"attribute 33 3"_s));
        QVERIFY(calls.contains(u"backdrop %1"_s.arg(QWK::kBackdropMainWindow)));
        QCOMPARE(calls.contains(u"attribute %1 %2"_s.arg(QWK::kDwmBorderColor).arg(RGB(255, 0, 0))),
                 bool(QWINDOWKIT_CONFIG(ENABLE_WINDOWS_SYSTEM_BORDERS)));
        QCOMPARE(chrome->activeEffect(), WindowChrome::Mica);
        if constexpr (QWINDOWKIT_CONFIG(ENABLE_WINDOWS_SYSTEM_BORDERS)) {
            window->destroy();
            connect(
                chrome, &WindowChrome::activeEffectChanged, this,
                [this] { chrome->setBorderColor(Qt::blue); }, Qt::SingleShotConnection);
            takeCalls();
            window->create();
            const auto replay = takeCalls();
            QVERIFY(replay.contains(u"attribute 34 %1"_s.arg(RGB(0, 0, 255))));
            QVERIFY(!replay.contains(u"attribute 34 %1"_s.arg(RGB(255, 0, 0))));
        }
    }

    /**
     * @brief Checks that a theme change writes an enabled dark frame again with its current value
     *        and leaves a light frame unchanged.
     *
     * The attribute is set with the real DWM function, because the recording backend records its
     * own writes without executing them.
     */
    void themeChangeWritesTheDarkFrameAgain() {
        const auto hwnd = reinterpret_cast<HWND>(window->winId());
        const DWORD attribute = QWK::darkFrameAttribute();
        const auto setDarkFrame = [hwnd, attribute](BOOL dark) {
            return SUCCEEDED(QWK::DynamicApis::instance().pDwmSetWindowAttribute(
                hwnd, attribute, &dark, sizeof(dark)));
        };
        QVERIFY(setDarkFrame(TRUE));
        takeCalls();
        ::SendMessageW(hwnd, WM_THEMECHANGED, 0, 0);
        QCOMPARE(takeCalls(), QStringList{u"attribute %1 1"_s.arg(attribute)});
        QVERIFY(setDarkFrame(FALSE));
        ::SendMessageW(hwnd, WM_THEMECHANGED, 0, 0);
        QVERIFY(takeCalls().isEmpty());
    }

    void disablingRestoresTheWindow() {
        const auto hwnd = reinterpret_cast<HWND>(window->winId());
        const auto styleOf = [hwnd] { return ::GetWindowLongPtrW(hwnd, GWL_STYLE); };
        // The backend removes WS_SYSMENU, which shows the native buttons over a material.
        QVERIFY(!(styleOf() & WS_SYSMENU));
        chrome->setEffect(WindowChrome::Mica);
        chrome->setBorderColor(Qt::red);
        chrome->setWindowCornerPreference(WindowChrome::RoundedCorners);
        backend()->setDrawnBorderVisible(true);
        const auto calls = dwm->calls;
        calls->clear();
        QPointer<QWK::PlatformBackend> guard(backend());
        ::EnableWindow(hwnd, FALSE);
        QVERIFY(!::IsWindowEnabled(hwnd));
        chrome->setEnabled(false);
        QVERIFY(!::IsWindowEnabled(hwnd));
        ::EnableWindow(hwnd, TRUE);
        QVERIFY(!guard);
        QCOMPARE(*calls,
                 (QStringList{u"backdrop %1"_s.arg(QWK::kBackdropAuto), baseMargins(),
                              u"attribute 33 0"_s,
                              u"attribute %1 %2"_s.arg(QWK::kDwmBorderColor).arg(0xFFFFFFFFu),
                              u"margins 0 0 0 0"_s}));
        QVERIFY(styleOf() & WS_SYSMENU);
        QCOMPARE(chrome->activeEffect(), WindowChrome::NoEffect);
        QCOMPARE(chrome->effect(), WindowChrome::Mica);

        chrome->resetEnabled();
        QVERIFY(backend());
        QVERIFY(!(styleOf() & WS_SYSMENU));
        QCOMPARE(chrome->activeEffect(), WindowChrome::Mica);
    }

    /**
     * @brief Checks that the detachment keeps the state bits of the style that changed after the
     *        attachment, which happened before the window was shown.
     */
    void disablingKeepsTheWindowState() {
        const auto hwnd = reinterpret_cast<HWND>(window->winId());
        window->showMaximized();
        QVERIFY(QTest::qWaitForWindowExposed(window.get()));
        QVERIFY(::IsWindowVisible(hwnd));
        QVERIFY(::IsZoomed(hwnd));
        chrome->setEnabled(false);
        QVERIFY(::IsWindowVisible(hwnd));
        QVERIFY(::IsZoomed(hwnd));
        QVERIFY(::GetWindowLongPtrW(hwnd, GWL_STYLE) & WS_SYSMENU);
    }

private:
    Q_DISABLE_COPY_MOVE(Win32EffectsTest)
};

Win32EffectsTest::~Win32EffectsTest() = default;

QTEST_MAIN(Win32EffectsTest)

#include "tst_win32effects.moc"
